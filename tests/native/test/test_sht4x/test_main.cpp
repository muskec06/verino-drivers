// SHT4x wrapper + Sensirion driver against an independent model (tests/models/sht4x.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <sht4x.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void measure(const char* script, const float* e) {
  Sht4x sht{bus};
  native::script_load((std::string(kBegin) + script).c_str());
  TEST_ASSERT_TRUE(sht.begin());
  TEST_ASSERT_EQUAL_HEX32(kSerial, sht.serial());
  uint32_t t0 = vr::millis();
  auto m = sht.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(9, vr::millis() - t0);   // waited for the conversion (8.3 ms max)
  TEST_ASSERT_FLOAT_WITHIN(0.005f, e[0], m->temperature_c);
  TEST_ASSERT_FLOAT_WITHIN(0.005f, e[1], m->humidity_pct);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_room() { measure(kRoom, kRoom_expect); }
static void test_cold_dry() { measure(kCold, kCold_expect); }
static void test_humidity_is_cropped_at_100() { measure(kWet, kWet_expect); }

static void test_crc_error_is_a_failed_read() {
  Sht4x sht{bus};
  native::script_load((std::string(kBegin) + kBadCrc).c_str());
  TEST_ASSERT_TRUE(sht.begin());
  TEST_ASSERT_FALSE(sht.read().has_value());
}

static void test_missing_sensor_fails_by_name() {
  Sht4x sht{bus};
  native::script_load("W 44 89 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(sht));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST SHT4x FAIL\n[E] SHT4x failed to start\n", native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_room);
  RUN_TEST(test_cold_dry);
  RUN_TEST(test_humidity_is_cropped_at_100);
  RUN_TEST(test_crc_error_is_a_failed_read);
  RUN_TEST(test_missing_sensor_fails_by_name);
  return UNITY_END();
}
