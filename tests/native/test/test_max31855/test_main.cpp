// MAX31855 driver against an independent model (tests/models/max31855.py), SPI replay.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <max31855.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};
using F = Max31855::Fault;

static void check(const char* s, const float* e) {
  Max31855 tc{spi, 5};
  native::script_load(cat(s, s).c_str());   // begin() reads once, read() once
  TEST_ASSERT_TRUE(tc.begin());
  auto m = tc.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_EQUAL(int(e[2]), int(m->fault));
  if (m->fault == F::None) TEST_ASSERT_FLOAT_WITHIN(0.001f, e[0], m->thermocouple_c);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, e[1], m->internal_c);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_datasheet_hot() { check(kHot, kHot_expect); }
static void test_datasheet_cryogenic() { check(kCryo, kCryo_expect); }
static void test_top_of_range() { check(kOdd, kOdd_expect); }
static void test_open_thermocouple() { check(kOpen, kOpen_expect); }
static void test_short_to_vcc() { check(kShortVcc, kShortVcc_expect); }
static void test_floating_miso_fails_by_name() {
  Max31855 tc{spi, 5};
  native::script_load("S 05 > FF FF FF FF\n");
  TEST_ASSERT_FALSE(vr::begin(tc));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MAX31855 FAIL\n[E] MAX31855 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_datasheet_hot); RUN_TEST(test_datasheet_cryogenic); RUN_TEST(test_top_of_range);
  RUN_TEST(test_open_thermocouple); RUN_TEST(test_short_to_vcc); RUN_TEST(test_floating_miso_fails_by_name);
  return UNITY_END();
}
