#include "check.h"
#include "fake_device.h"
#include <cstdlib>
#include <string>
#include <vector>
using Bytes = std::vector<uint8_t>;

static Bytes request(uint8_t type, Bytes payload = {}) {
  Bytes b{0xAE, 0xC1, type, (uint8_t)payload.size()};
  b.insert(b.end(), payload.begin(), payload.end());
  return b;
}
static Bytes send(PixyProtocol& p, const Bytes& in) {
  uint8_t buf[PixyProtocol::kMaxReply];
  Bytes out;
  for (uint8_t c : in) { size_t n = p.feed(c, buf, sizeof buf); out.insert(out.end(), buf, buf + n); }
  return out;
}
static Bytes prog(const char* name) { Bytes b(33, 0); for (int i = 0; name[i]; ++i) b[i] = name[i]; return request(0x02, b); }
static int errorCode(const Bytes& r) { return r.size() > 6 && r[2] == 3 ? (int8_t)r[6] : 99; }
static int result(const Bytes& r) { return r.size() == 10 && r[2] == 1 ? (int32_t)(r[6] | r[7] << 8 | r[8] << 16 | (uint32_t)r[9] << 24) : 99; }

TEST(version_reply_is_exact) {
  FakeDevice d; PixyProtocol p(d);
  Bytes r = send(p, request(0x0E));
  CHECK_EQ(r.size(), 22);
  CHECK(r[0] == 0xAF && r[1] == 0xC1 && r[2] == 0x0F && r[3] == 0x10);
  CHECK(r[6] == 0x00 && r[7] == 0x22 && r[8] == 3 && r[9] == 0);
  CHECK(std::string((char*)&r[12]) == "esp32");
}
TEST(checksum_is_payload_sum) {
  FakeDevice d; PixyProtocol p(d);
  Bytes r = send(p, request(0x20, {0xff, 0xff}));
  unsigned sum = 0; for (size_t i = 6; i < r.size(); ++i) sum += r[i];
  CHECK_EQ(r[4] | r[5] << 8, sum);
}
TEST(checksummed_request_accepted_and_bad_sum_ignored) {
  FakeDevice d; PixyProtocol p(d);
  CHECK_EQ(send(p, {0xAF, 0xC1, 0x0C, 1, 0, 0, 0}).size(), 10);
  CHECK_EQ(send(p, {0xAF, 0xC1, 0x0C, 1, 9, 0, 0}).size(), 0);
}
TEST(sigmap_filters_and_max_limits) {
  FakeDevice d; PixyProtocol p(d);
  d.r.blockCount = 3; d.r.blocks[2] = d.r.blocks[0];
  Bytes r = send(p, request(0x20, {0x01, 1}));
  CHECK_EQ(r[3], 14); CHECK_EQ(r[6], 1);
}
TEST(eighteen_blocks_fit) {
  FakeDevice d; PixyProtocol p(d);
  d.r.blockCount = 18; for (auto& b : d.r.blocks) b = d.r.blocks[0];
  Bytes r = send(p, request(0x20, {0xff, 0xff}));
  CHECK_EQ(r[3], 252); CHECK_EQ(r.size(), 258);
}
TEST(same_frame_twice_is_busy) {
  FakeDevice d; d.autoFrames = false; PixyProtocol p(d);
  CHECK_EQ(send(p, request(0x20, {0xff, 0xff}))[2], 0x21);
  CHECK_EQ(errorCode(send(p, request(0x20, {0xff, 0xff}))), -2);
  d.frame();
  CHECK_EQ(send(p, request(0x20, {0xff, 0xff}))[2], 0x21);
}
TEST(stale_frame_is_error) {
  FakeDevice d; d.stalled = true; PixyProtocol p(d);
  d.now += 501;
  CHECK_EQ(errorCode(send(p, request(0x20, {0xff, 0xff}))), -1);
}
TEST(frame_newer_than_clock_is_not_stale) {
  FakeDevice d; d.autoFrames = false; PixyProtocol p(d);
  d.r.capturedMs = d.now + 1;
  CHECK_EQ(send(p, request(0x20, {0xff, 0xff}))[2], 0x21);
}
TEST(mode_change_waits_then_errors) {
  FakeDevice d; d.stalled = true; d.autoFrames = false; PixyProtocol p(d);
  CHECK_EQ(result(send(p, prog("line"))), 0);
  d.r.mode = Mode::Color;  // the camera has not caught up
  CHECK_EQ(errorCode(send(p, request(0x30, {0, 7}))), -6);
  d.now += 501;
  CHECK_EQ(errorCode(send(p, request(0x30, {0, 7}))), -1);
}
TEST(program_names) {
  FakeDevice d; PixyProtocol p(d);
  CHECK_EQ(result(send(p, prog("color_connected_components"))), 1);
  CHECK_EQ(result(send(p, prog("line"))), 0);
  CHECK_EQ(result(send(p, prog("line_tracking"))), 1);
  CHECK_EQ(send(p, prog("video")).size(), 0);
  CHECK_EQ(send(p, prog("")).size(), 0);
}
TEST(wrong_mode_is_error) {
  FakeDevice d; PixyProtocol p(d);
  CHECK_EQ(errorCode(send(p, request(0x30, {0, 7}))), -1);
}
TEST(line_reply_layout) {
  FakeDevice d; PixyProtocol p(d); send(p, prog("line"));
  Bytes r = send(p, request(0x30, {0, 7}));
  CHECK(r[2] == 0x31 && r[3] == 8 && r[6] == 1 && r[7] == 6 && r[8] == 39 && r[11] == 3);
  d.now += 60;
  CHECK_EQ(send(p, request(0x30, {0, 2}))[3], 0);  // only junctions wanted
  d.r.hasLine = false; d.now += 60;
  CHECK_EQ(send(p, request(0x30, {0, 7}))[3], 0);
}
TEST(small_commands) {
  FakeDevice d; PixyProtocol p(d);
  CHECK_EQ(result(send(p, request(0x36, {0x80}))), 0); CHECK(d.white);
  CHECK_EQ(result(send(p, request(0x36, {0x00}))), 0); CHECK(!d.white);
  CHECK_EQ(result(send(p, request(0x36, {0x02}))), -1);
  CHECK_EQ(result(send(p, request(0x16, {1, 0}))), 0); CHECK(d.lamp);
  CHECK_EQ(result(send(p, request(0x18))), 20);
  CHECK_EQ(result(send(p, request(0x10, {80}))), 0);
  CHECK_EQ(errorCode(send(p, request(0x12, {0, 0, 0, 0}))), -1);
  CHECK_EQ(errorCode(send(p, request(0x77))), -1);
  CHECK_EQ(errorCode(send(p, request(0x20))), -1);  // payload missing
}
TEST(junk_then_request_recovers) {
  for (unsigned seed = 0; seed < 500; ++seed) {
    std::srand(seed);
    FakeDevice d; PixyProtocol p(d);
    Bytes junk(200); for (auto& b : junk) b = std::rand() & 0xff;
    junk.push_back(0xAE); junk.push_back(0xC1);  // worst case: looks like a start
    send(p, junk);
    bool ok = send(p, request(0x0E)).size() == 22;
    d.now += 50;  // the library waits about this long before retrying
    if (!ok) ok = send(p, request(0x0E)).size() == 22;
    CHECK(ok);
  }
}
TEST(truncated_request_recovers) {
  FakeDevice d; PixyProtocol p(d);
  Bytes half = prog("line"); half.resize(10);
  send(p, half); d.now += 50;
  CHECK_EQ(send(p, request(0x0E)).size(), 22);
}
TEST(repeated_sync_byte) {
  FakeDevice d; PixyProtocol p(d);
  CHECK_EQ(send(p, {0xAE, 0xAE, 0xC1, 0x0E, 0}).size(), 22);
}
int main() { return runTests(); }
