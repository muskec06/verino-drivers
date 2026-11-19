// MAX6675 driver against an independent model (tests/models/max6675.py), SPI replay.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
[[maybe_unused]] static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <max6675.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};

static void temp(const char* s, float c) {
  Max6675 tc{spi, 5};
  native::script_load(cat(s, s).c_str());
  TEST_ASSERT_TRUE(tc.begin());
  auto v = tc.read();
  TEST_ASSERT_TRUE(v.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, c, *v);
  DONE();
}
static void test_room() { temp(kRoom, kRoom_c); }
static void test_top_of_range() { temp(kTop, kTop_c); }
static void test_lowest_step() { temp(kZero, kZero_c); }
static void test_open_thermocouple() {
  Max6675 tc{spi, 5};
  native::script_load(cat(kOpen, kOpen).c_str());
  TEST_ASSERT_TRUE(tc.begin());
  TEST_ASSERT_FALSE(tc.read().has_value());
}
static void test_floating_bus_fails_by_name() {
  Max6675 tc{spi, 5};
  native::script_load("S 05 > FF FF\n");
  TEST_ASSERT_FALSE(vr::begin(tc));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MAX6675 FAIL\n[E] MAX6675 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_room); RUN_TEST(test_top_of_range); RUN_TEST(test_lowest_step); RUN_TEST(test_open_thermocouple);
  RUN_TEST(test_floating_bus_fails_by_name);
  return UNITY_END();
}
