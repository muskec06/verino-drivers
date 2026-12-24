// BH1750 driver against an independent model (tests/models/bh1750.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <bh1750.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void lux(const char* sample, float expect) {
  Bh1750 light{bus};
  native::script_load((std::string(kBegin) + sample).c_str());
  TEST_ASSERT_TRUE(light.begin());
  TEST_ASSERT_FALSE(light.ready());
  native::advance_ms(180)   /* the start may lie up to 1 ms after its tick */;
  TEST_ASSERT_FALSE(light.ready());
  native::advance_ms(1);
  TEST_ASSERT_TRUE(light.ready());
  auto v = light.read();
  TEST_ASSERT_TRUE(v.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, expect, *v);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_datasheet_example() { lux(kExample, kExample_lux); }
static void test_dark() { lux(kDark, kDark_lux); }
static void test_full_scale() { lux(kFull, kFull_lux); }

// Unplugged: an error. Back (powered down, its register 0): the driver starts it again and waits for the first sample.
static void test_starts_again_after_an_error() {
  Bh1750 light{bus};
  native::script_load((std::string(kBegin) + "R 23 > 00 00 = nack\n" + kBegin + kExample).c_str());
  TEST_ASSERT_TRUE(light.begin());
  TEST_ASSERT_FALSE(light.read().has_value());
  const uint32_t t0 = vr::millis();
  TEST_ASSERT_FLOAT_WITHIN(0.01f, kExample_lux, *light.read());
  TEST_ASSERT_TRUE(vr::millis() - t0 > 180);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_missing_sensor_fails_by_name() {
  Bh1750 light{bus};
  native::script_load("W 23 01 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(light));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST BH1750 FAIL\n[E] BH1750 failed to start\n", native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_datasheet_example);
  RUN_TEST(test_dark);
  RUN_TEST(test_full_scale);
  RUN_TEST(test_starts_again_after_an_error);
  RUN_TEST(test_missing_sensor_fails_by_name);
  return UNITY_END();
}
