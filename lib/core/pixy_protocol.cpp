#include "pixy_protocol.h"
#include <string.h>
#include <initializer_list>

namespace {
constexpr uint8_t kSyncPlain = 0xAE, kSyncSummed = 0xAF, kSync1 = 0xC1;
constexpr uint32_t kGapMs = 20;     // a pause this long means a new request
constexpr int32_t kStaleMs = 500;   // no image for this long is an error
constexpr int8_t kError = -1, kBusy = -2, kChanging = -6;
constexpr uint8_t kWhiteLineFlag = 0x80;

bool isPrefix(const char* name, const char* full) {
  return name[0] && strncmp(full, name, strlen(name)) == 0;
}
}  // namespace

PixyProtocol::PixyProtocol(Device& device) : device_(device) {}

size_t PixyProtocol::feed(uint8_t b, uint8_t* reply, size_t cap) {
  uint32_t now = device_.nowMs();
  if (now - lastByteMs_ > kGapMs) state_ = State::Sync0;
  lastByteMs_ = now;

  bool complete = false;
  switch (state_) {
    case State::Sync0:
      if (b == kSyncPlain || b == kSyncSummed) { hasSum_ = b == kSyncSummed; state_ = State::Sync1; }
      break;
    case State::Sync1:
      if (b == kSync1) state_ = State::Type;
      else if (b == kSyncPlain || b == kSyncSummed) hasSum_ = b == kSyncSummed;
      else state_ = State::Sync0;
      break;
    case State::Type:
      type_ = b;
      state_ = State::Length;
      break;
    case State::Length:
      len_ = b;
      got_ = 0;
      if (len_ > kMaxRequest) state_ = State::Sync0;
      else if (hasSum_) state_ = State::SumLo;
      else if (len_) state_ = State::Payload;
      else complete = true;
      break;
    case State::SumLo:
      sum_ = b;
      state_ = State::SumHi;
      break;
    case State::SumHi:
      sum_ |= b << 8;
      if (len_) state_ = State::Payload;
      else complete = true;
      break;
    case State::Payload:
      in_[got_++] = b;
      complete = got_ == len_;
      break;
  }
  if (!complete) return 0;
  state_ = State::Sync0;

  if (hasSum_) {
    uint16_t sum = 0;
    for (int i = 0; i < len_; ++i) sum += in_[i];
    if (sum != sum_) return 0;
  }

  answered_ = false;
  handle();
  size_t total = 6 + (size_t)outLen_;
  if (!answered_ || total > cap) return 0;
  uint16_t sum = 0;
  for (int i = 0; i < outLen_; ++i) sum += out_[i];
  const uint8_t header[6] = {kSyncSummed, kSync1, outType_, outLen_, (uint8_t)(sum & 0xff), (uint8_t)(sum >> 8)};
  memcpy(reply, header, 6);
  memcpy(reply + 6, out_, outLen_);
  return total;
}

void PixyProtocol::sendResult(int32_t value) {
  begin(0x01);
  put16((uint32_t)value & 0xffff);
  put16((uint32_t)value >> 16);
}

void PixyProtocol::sendError(int8_t code) {
  begin(0x03);
  put8((uint8_t)code);
}

// 0 if `r` can be reported now, otherwise the error code to send.
// The library retries "busy" forever, so a dead camera must end in kError.
int8_t PixyProtocol::frameStatus(Mode wanted, const Results& r) {
  uint32_t now = device_.nowMs();
  if (wanted != mode_) return kError;
  if (r.mode != mode_ || r.frameId == 0) return (int32_t)(now - modeSinceMs_) > kStaleMs ? kError : kChanging;
  // Signed, because the image can be stamped just after `now` was read.
  if ((int32_t)(now - r.capturedMs) > kStaleMs) return kError;
  if (r.frameId == reportedFrame_) return kBusy;
  return 0;
}

void PixyProtocol::handle() {
  switch (type_) {
    case 0x0E: {  // version
      begin(0x0F);
      put16(0x2200);
      put8(3);
      put8(0);
      put16(0);
      const char name[10] = "esp32";
      for (char c : name) put8((uint8_t)c);
      return;
    }
    case 0x0C:  // resolution
      begin(0x0D);
      put16(mode_ == Mode::Color ? kColorWidth : kLineWidth);
      put16(mode_ == Mode::Color ? kColorHeight : kLineHeight);
      return;
    case 0x02: {  // change program
      char name[kMaxRequest + 1] = {};
      memcpy(name, in_, len_);
      Mode next;
      if (isPrefix(name, "color_connected_components")) next = Mode::Color;
      else if (isPrefix(name, "line_tracking")) next = Mode::Line;
      else return;  // Stay silent: the library retries any other answer forever.
      bool same = next == mode_;
      if (!same) {
        mode_ = next;
        modeSinceMs_ = device_.nowMs();
        device_.setMode(next);
      }
      sendResult(same ? 1 : 0);
      return;
    }
    case 0x20: {  // colour blocks
      if (len_ < 2) return sendError(kError);
      const Results& r = device_.results();
      if (int8_t e = frameStatus(Mode::Color, r)) return sendError(e);
      reportedFrame_ = r.frameId;
      begin(0x21);
      int sent = 0;
      for (int i = 0; i < r.blockCount && sent < in_[1] && sent < kMaxBlocks; ++i) {
        const Block& b = r.blocks[i];
        if (b.signature < 1 || b.signature > 7 || !(in_[0] & (1 << (b.signature - 1)))) continue;
        put16(b.signature);
        put16(b.x);
        put16(b.y);
        put16(b.width);
        put16(b.height);
        put16((uint16_t)b.angle);
        put8(b.index);
        put8(b.age);
        ++sent;
      }
      return;
    }
    case 0x30: {  // line features
      if (len_ < 2) return sendError(kError);
      const Results& r = device_.results();
      if (int8_t e = frameStatus(Mode::Line, r)) return sendError(e);
      reportedFrame_ = r.frameId;
      begin(0x31);
      if (r.hasLine && (in_[1] & 1)) {
        const LineVector& v = r.line;
        for (uint8_t f : {(uint8_t)1, (uint8_t)6, v.x0, v.y0, v.x1, v.y1, v.index, v.flags}) put8(f);
      }
      return;
    }
    case 0x36:  // line mode
      if (len_ < 1) return sendError(kError);
      if (in_[0] & ~kWhiteLineFlag) return sendResult(kError);
      device_.setWhiteLine(in_[0] & kWhiteLineFlag);
      return sendResult(0);
    case 0x16:  // lamp
      if (len_ < 2) return sendError(kError);
      device_.setLamp(in_[0] || in_[1]);
      return sendResult(0);
    case 0x10:  // brightness
    case 0x14:  // LED
      return sendResult(0);
    case 0x18:
      return sendResult(device_.results().fps);
    default:
      return sendError(kError);
  }
}
