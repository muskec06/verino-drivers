// AHT20 driver against an independent model (tests/models/aht20.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <aht20.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};

static void measure(const char* begin, const char* s, const float* e) {
  Aht20 aht{bus};
  native::script_load(cat(begin, s).c_str());
  TEST_ASSERT_TRUE(aht.begin());
  uint32_t t0 = vr::millis();
  auto m = aht.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(80, vr::millis() - t0);
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, e[0], m->temperature_c);   // 1 LSB = 0.00019 C
  TEST_ASSERT_FLOAT_WITHIN(0.00005f, e[1], m->humidity_pct);  // 1 LSB = 0.000095 %
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_room() { measure(kBeginCalibrated, kRoom, kRoom_expect); }
static void test_frost_after_initialisation() { measure(kBeginInit, kFrost, kFrost_expect); }
static void test_crc_and_busy_are_failed_reads() {
  Aht20 aht{bus};
  native::script_load((std::string(kBeginCalibrated) + kBadCrc + kBusy).c_str());
  TEST_ASSERT_TRUE(aht.begin());
  TEST_ASSERT_FALSE(aht.read().has_value());
  TEST_ASSERT_FALSE(aht.read().has_value());
}
static void test_missing_sensor_fails_by_name() {
  Aht20 aht{bus};
  native::script_load("R 38 > ?1 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(aht));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST AHT20 FAIL\n[E] AHT20 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_room); RUN_TEST(test_frost_after_initialisation); RUN_TEST(test_crc_and_busy_are_failed_reads);
  RUN_TEST(test_missing_sensor_fails_by_name);
  return UNITY_END();
}
