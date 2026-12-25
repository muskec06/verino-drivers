// MAX17048 driver against an independent model (tests/models/max17048.py), I2C replay.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#include <max17048.h>
#include "expected.h"
vr::I2c i2c{{0, 21, 22}};

static void done() { TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error()); }
static void check(const char* s, uint8_t cells, float v, float soc, float rate, bool wait) {
  Max17048 g{i2c, cells};
  native::script_load(s);
  TEST_ASSERT_TRUE(g.begin());
  if (wait) {
    TEST_ASSERT_FALSE(g.ready());
    native::advance_ms(1000);
    TEST_ASSERT_FALSE(g.read().has_value());
    native::advance_ms(200);
  }
  auto m = g.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, v, m->voltage_v);
  TEST_ASSERT_FLOAT_WITHIN(0.004f, soc, m->charge_pct);
  TEST_ASSERT_FLOAT_WITHIN(0.105f, rate, m->rate_pct_h);
  done();
}
static void test_after_power_up() { check(kStarted, 1, 3.912f, 87.5f, -12.48f, true); }
static void test_gauge_that_ran_on() { check(kRunning, 1, 3.6f, 20.25f, 41.6f, false); }
static void test_two_cells() { check(kTwoCells, 2, 8.2f, 99.0f, 0.0f, false); }
static void test_alert_level_comes_back_after_power_loss() {
  Max17048 g{i2c};
  native::script_load(kPowerLost);
  TEST_ASSERT_TRUE(g.begin());
  TEST_ASSERT_FALSE(g.set_low_alert(0));
  TEST_ASSERT_FALSE(g.set_low_alert(33));
  TEST_ASSERT_TRUE(g.set_low_alert(15));
  TEST_ASSERT_FALSE(g.read().has_value());
  done();
}
static void test_alert_and_clear() {
  Max17048 g{i2c};
  native::script_load(kAlert);
  TEST_ASSERT_TRUE(g.begin());
  TEST_ASSERT_TRUE(*g.low_battery());
  TEST_ASSERT_TRUE(g.clear_alert());
  TEST_ASSERT_FALSE(*g.low_battery());
  done();
}
static void test_wrong_part_and_none() {
  Max17048 g{i2c};
  native::script_load(kWrongPart);
  TEST_ASSERT_FALSE(g.begin());
  native::script_load("R 36 08 > = nack\n");
  TEST_ASSERT_FALSE(vr::begin(g));
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_after_power_up); RUN_TEST(test_gauge_that_ran_on); RUN_TEST(test_two_cells);
  RUN_TEST(test_alert_level_comes_back_after_power_loss); RUN_TEST(test_alert_and_clear); RUN_TEST(test_wrong_part_and_none);
  return UNITY_END();
}
