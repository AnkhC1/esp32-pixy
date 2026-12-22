#pragma once
#include <cstdio>
#include <functional>
#include <vector>

struct TestCase { const char* name; std::function<void()> run; };
inline std::vector<TestCase>& testCases() { static std::vector<TestCase> t; return t; }
inline int& failures() { static int n = 0; return n; }
struct AddTest { AddTest(const char* n, std::function<void()> f) { testCases().push_back({n, f}); } };

#define TEST(name) static void name(); static AddTest add_##name(#name, name); static void name()
#define CHECK_EQ(got, want) do { long long g_ = (long long)(got), w_ = (long long)(want); \
  if (g_ != w_) { ++failures(); std::printf("    %s:%d  %s = %lld, expected %lld\n", __FILE__, __LINE__, #got, g_, w_); } } while (0)
#define CHECK(cond) CHECK_EQ(!!(cond), 1)

inline int runTests() {
  for (auto& t : testCases()) {
    int before = failures();
    t.run();
    std::printf("%s %s\n", failures() == before ? "ok  " : "FAIL", t.name);
  }
  std::printf("%zu tests, %d failed checks\n", testCases().size(), failures());
  return failures() ? 1 : 0;
}
