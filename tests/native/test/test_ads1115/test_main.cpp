// ADS1115 driver against an independent model (tests/models/ads1115.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <ads1115.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};
using R = Ads1115::Range;

static void conv(R r, const char* begin, const char* script, bool diff, uint8_t n, float mv) {
  Ads1115 adc{bus, 0x48, r};
  native::script_load(cat(begin, script).c_str());
  TEST_ASSERT_TRUE(adc.begin());
  auto v = diff ? adc.read_diff_mv(n) : adc.read_mv(n);
  TEST_ASSERT_TRUE(v.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, mv, *v);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_single_ended() { conv(R::mv2048, kBegin2048, kAin2, false, 2, kAin2_mv); }
static void test_negative_single_ended() { conv(R::mv2048, kBegin2048, kAin0Neg, false, 0, kAin0Neg_mv); }
static void test_differential_4v() { conv(R::mv4096, kBegin4096, kDiff23, true, 3, kDiff23_mv); }
static void test_clipped_at_full_scale() { conv(R::mv2048, kBegin2048, kClip, false, 3, kClip_mv); }
static void test_bad_channel() { Ads1115 adc{bus}; TEST_ASSERT_FALSE(adc.read_mv(4).has_value()); }
static void test_stuck_conversion_gives_up() {
  Ads1115 adc{bus};
  std::string s = kBegin2048;
  s += "W 48 01 C5 83\n";
  for (int i = 0; i < 5; ++i) s += "R 48 01 > 45 83\n";   // OS stays 0
  native::script_load(s.c_str());
  TEST_ASSERT_TRUE(adc.begin());
  TEST_ASSERT_FALSE(adc.read_mv(0).has_value());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_wrong_device_fails_by_name() {
  Ads1115 adc{bus};
  native::script_load("W 48 01 05 83\nR 48 01 > 00 00\n");
  TEST_ASSERT_FALSE(vr::begin(adc));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST ADS1115 FAIL\n[E] ADS1115 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_single_ended); RUN_TEST(test_negative_single_ended); RUN_TEST(test_differential_4v);
  RUN_TEST(test_clipped_at_full_scale); RUN_TEST(test_bad_channel); RUN_TEST(test_stuck_conversion_gives_up);
  RUN_TEST(test_wrong_device_fails_by_name);
  return UNITY_END();
}
