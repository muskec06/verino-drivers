// DRV8830 driver against an independent model (tests/models/drv8830.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <drv8830.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};
Drv8830 motor{bus, 0x60};

static void test_begin() {
  native::script_load(kBegin);
  TEST_ASSERT_TRUE(motor.begin());
  DONE();
  native::script_load(kNotOurs);
  TEST_ASSERT_FALSE(motor.begin());
  DONE();
}
static void test_no_chip() {
  native::script_load("");
  TEST_ASSERT_FALSE(motor.begin());
}
static void test_voltages_of_the_table() {
  for (const Step& s : kSteps) {
    native::script_load(s.script);
    TEST_ASSERT_TRUE(motor.drive_mv(s.mv));
    DONE();
  }
}
static void test_limits() {
  native::script_load(kLimits);
  TEST_ASSERT_TRUE(motor.drive_mv(12000));
  TEST_ASSERT_TRUE(motor.drive_mv(-2147483647 - 1));
  DONE();
  native::script_load("");
  TEST_ASSERT_FALSE(motor.drive_mv(400));
  TEST_ASSERT_FALSE(motor.drive_mv(-400));
  DONE();
}
static void test_stop() {
  native::script_load(kStop);
  TEST_ASSERT_TRUE(motor.coast());
  TEST_ASSERT_TRUE(motor.brake());
  TEST_ASSERT_TRUE(motor.drive_mv(0));
  DONE();
}
static void check(const char* script, bool current, bool shorted, bool hot, bool low) {
  native::script_load(script);
  const auto f = motor.faults();
  DONE();
  TEST_ASSERT_TRUE(f.has_value());
  TEST_ASSERT_EQUAL(current, f->current);
  TEST_ASSERT_EQUAL(shorted, f->short_circuit);
  TEST_ASSERT_EQUAL(hot, f->hot);
  TEST_ASSERT_EQUAL(low, f->undervoltage);
  TEST_ASSERT_EQUAL(current || shorted || hot || low, f->any());
}
static void test_faults() {
  check(kStall, true, false, false, false);
  check(kShort, false, true, false, false);
  check(kHotLow, false, false, true, true);
  check(kNone, false, false, false, false);
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin); RUN_TEST(test_no_chip); RUN_TEST(test_voltages_of_the_table); RUN_TEST(test_limits);
  RUN_TEST(test_stop); RUN_TEST(test_faults);
  return UNITY_END();
}
