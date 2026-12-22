#pragma once
#include <stddef.h>
#include <stdint.h>
#include "results.h"

// What the protocol needs from the rest of the camera.
struct Device {
  virtual ~Device() = default;
  virtual const Results& results() = 0;
  virtual void setMode(Mode) = 0;
  virtual void setWhiteLine(bool) = 0;
  virtual void setLamp(bool) = 0;
  virtual uint32_t nowMs() = 0;
};

// Answers Pixy2 serial requests. Feed it one byte at a time.
class PixyProtocol {
 public:
  static constexpr size_t kMaxReply = 6 + 255;

  explicit PixyProtocol(Device& device);

  // Returns the number of reply bytes written, or 0 if there is nothing to send.
  // `cap` should be at least kMaxReply; a reply that does not fit is dropped.
  size_t feed(uint8_t byte, uint8_t* reply, size_t cap);

 private:
  enum class State : uint8_t { Sync0, Sync1, Type, Length, SumLo, SumHi, Payload };
  static constexpr uint8_t kMaxRequest = 40;  // the longest real request is 33

  void handle();
  int8_t frameStatus(Mode wanted, const Results& r);
  void sendResult(int32_t value);
  void sendError(int8_t code);
  void begin(uint8_t type) { outType_ = type; outLen_ = 0; answered_ = true; }
  void put8(uint8_t v) { out_[outLen_++] = v; }
  void put16(uint16_t v) { put8(v & 0xff); put8(v >> 8); }

  Device& device_;
  State state_ = State::Sync0;
  bool hasSum_ = false;
  uint8_t type_ = 0, len_ = 0, got_ = 0;
  uint16_t sum_ = 0;
  uint32_t lastByteMs_ = 0;
  uint8_t in_[kMaxRequest] = {};

  uint8_t out_[255] = {};
  uint8_t outType_ = 0, outLen_ = 0;
  bool answered_ = false;

  Mode mode_ = Mode::Color;
  uint32_t modeSinceMs_ = 0;
  uint32_t reportedFrame_ = 0;
};
