// SHT3x driver against an independent model (tests/models/sht3x.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
[[maybe_unused]] static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <sht3x.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};

static void measure(const char* s, const float* e) {
  Sht3x sht{bus};
  native::script_load(cat(kBegin, s).c_str());
  TEST_ASSERT_TRUE(sht.begin());
  uint32_t t0 = vr::millis();
  auto m = sht.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(16, vr::millis() - t0);   // 15.5 ms max
  TEST_ASSERT_FLOAT_WITHIN(0.001f, e[0], m->temperature_c);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, e[1], m->humidity_pct);
  DONE();
}
static void test_room() { measure(kRoom, kRoom_expect); }
static void test_hot_dry() { measure(kHotDry, kHotDry_expect); }
static void test_crc_error() {
  Sht3x sht{bus};
  native::script_load(cat(kBegin, kBadCrc).c_str());
  TEST_ASSERT_TRUE(sht.begin());
  TEST_ASSERT_FALSE(sht.read().has_value());
}
static void test_missing_sensor_fails_by_name() {
  Sht3x sht{bus};
  native::script_load("W 44 F3 2D = nack\n");
  TEST_ASSERT_FALSE(vr::begin(sht));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST SHT3x FAIL\n[E] SHT3x failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_room); RUN_TEST(test_hot_dry); RUN_TEST(test_crc_error); RUN_TEST(test_missing_sensor_fails_by_name);
  return UNITY_END();
}
