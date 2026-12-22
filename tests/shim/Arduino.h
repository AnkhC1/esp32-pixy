#pragma once
// Just enough Arduino for the official Pixy2 library to run on a computer,
// with Serial1 wired to our protocol code and a simulated clock.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include "../fake_device.h"

struct Sim {
  FakeDevice device;
  PixyProtocol protocol{device};
  uint64_t us = 1000000;
  std::deque<uint8_t> toRobot;
  bool unplugged = false;
  void advance(uint64_t d) { us += d; device.now = (uint32_t)(us / 1000); }
};
inline Sim*& sim() { static Sim* s = nullptr; return s; }

inline uint32_t millis() { return (uint32_t)(sim()->us / 1000); }
inline void delayMicroseconds(unsigned d) { sim()->advance(d); }

struct FakeSerial1 {
  void begin(uint32_t) {}
  int read() {
    if (sim()->toRobot.empty()) return -1;
    int c = sim()->toRobot.front(); sim()->toRobot.pop_front(); return c;
  }
  void write(const uint8_t* b, int n) {
    uint8_t out[PixyProtocol::kMaxReply];
    for (int i = 0; i < n; ++i) {
      sim()->advance(520);  // one byte at 19200 baud
      if (sim()->unplugged) continue;
      size_t k = sim()->protocol.feed(b[i], out, sizeof out);
      sim()->toRobot.insert(sim()->toRobot.end(), out, out + k);
    }
  }
};
inline FakeSerial1 Serial1;
struct FakeSerial { template <class T> void println(T) {} template <class T> void print(T) {} };
inline FakeSerial Serial;
