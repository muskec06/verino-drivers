// DS3231 driver against an independent model (tests/models/ds3231.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <ds3231.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};

static void same(const Ds3231::DateTime& a, uint16_t y, uint8_t mo, uint8_t d, uint8_t h, uint8_t mi, uint8_t s) {
  TEST_ASSERT_EQUAL(y, a.year); TEST_ASSERT_EQUAL(mo, a.month); TEST_ASSERT_EQUAL(d, a.day);
  TEST_ASSERT_EQUAL(h, a.hour); TEST_ASSERT_EQUAL(mi, a.minute); TEST_ASSERT_EQUAL(s, a.second);
}
static void test_now() {
  Ds3231 rtc{bus};
  native::script_load(cat(kBeginOk, kNow).c_str());
  TEST_ASSERT_TRUE(rtc.begin());
  TEST_ASSERT_FALSE(rtc.lost_power());
  auto t = rtc.now();
  TEST_ASSERT_TRUE(t.has_value());
  same(*t, 2026, 11, 19, 13, 44, 59);
  TEST_ASSERT_EQUAL(4, t->weekday);
}
static void test_12_hour_mode_is_converted() {
  Ds3231 rtc{bus};
  native::script_load((std::string(kBeginOk) + kNow12h + kNow12hPm).c_str());
  TEST_ASSERT_TRUE(rtc.begin());
  same(*rtc.now(), 2026, 11, 19, 0, 5, 0);    // 12:05 AM
  same(*rtc.now(), 2026, 11, 19, 23, 5, 0);   // 11:05 PM
}
static void test_set_writes_bcd_with_century_and_clears_osf() {
  Ds3231 rtc{bus};
  native::script_load(cat(kBeginLost, kSet).c_str());
  TEST_ASSERT_TRUE(rtc.begin());
  TEST_ASSERT_TRUE(rtc.lost_power());
  TEST_ASSERT_TRUE(rtc.set({2105, 2, 28, 7, 8, 9, 3}));
  TEST_ASSERT_FALSE(rtc.lost_power());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_set_rejects_bad_dates() {
  Ds3231 rtc{bus};
  TEST_ASSERT_FALSE(rtc.set({2026, 13, 1, 0, 0, 0, 1}));
  TEST_ASSERT_FALSE(rtc.set({1999, 1, 1, 0, 0, 0, 1}));
  TEST_ASSERT_FALSE(rtc.set({2026, 1, 1, 24, 0, 0, 1}));
}
static void test_temperature() {
  Ds3231 rtc{bus};
  native::script_load(cat(kTempPos, kTempNeg).c_str());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, kTempPos_c, *rtc.temperature_c());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, kTempNeg_c, *rtc.temperature_c());
}
static void test_missing_clock_fails_by_name() {
  Ds3231 rtc{bus};
  native::script_load("R 68 0F > ?1 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(rtc));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST DS3231 FAIL\n[E] DS3231 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_now); RUN_TEST(test_12_hour_mode_is_converted); RUN_TEST(test_set_writes_bcd_with_century_and_clears_osf);
  RUN_TEST(test_set_rejects_bad_dates); RUN_TEST(test_temperature); RUN_TEST(test_missing_clock_fails_by_name);
  return UNITY_END();
}
