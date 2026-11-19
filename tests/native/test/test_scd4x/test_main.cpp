// SCD4x wrapper + Sensirion driver against an independent model (tests/models/scd4x.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <scd4x.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void test_begin_stops_checks_and_starts() {
  Scd4x co2{bus};
  native::script_load(kBegin);
  uint32_t t0 = vr::millis();
  TEST_ASSERT_TRUE(co2.begin());
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(500, vr::millis() - t0);   // stop needs 500 ms
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_ready_then_read() {
  Scd4x co2{bus};
  native::script_load((std::string(kBegin) + kNotReady + kReady + kSample).c_str());
  TEST_ASSERT_TRUE(co2.begin());
  TEST_ASSERT_FALSE(co2.ready());   // 0x8000: low 11 bits are 0
  TEST_ASSERT_TRUE(co2.ready());
  auto m = co2.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_EQUAL_UINT16(uint16_t(kSample_expect[0]), m->co2_ppm);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, kSample_expect[1], m->temperature_c);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, kSample_expect[2], m->humidity_pct);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_missing_sensor_fails_by_name() {
  Scd4x co2{bus};
  native::script_load("W 62 3F 86 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(co2));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST SCD4x FAIL\n[E] SCD4x failed to start\n", native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin_stops_checks_and_starts);
  RUN_TEST(test_ready_then_read);
  RUN_TEST(test_missing_sensor_fails_by_name);
  return UNITY_END();
}
