// MAX31865 driver against an independent model (tests/models/max31865.py), SPI replay.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#include <max31865.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};
using F = Max31865::Fault;
using W = Max31865::Wires;
using M = Max31865::Mains;

static void check(Max31865& rtd, const char* s, const float* e) {
  native::script_load(s);
  TEST_ASSERT_TRUE(rtd.begin());
  auto m = rtd.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_TRUE(m->fault == F::None);
  TEST_ASSERT_FLOAT_WITHIN(0.002f, e[0], m->temperature_c);
  TEST_ASSERT_FLOAT_WITHIN(e[1] * 1e-5f, e[1], m->resistance_ohm);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_room() { Max31865 r{spi, 5}; check(r, kRoom, kRoom_expect); }
static void test_liquid_nitrogen() { Max31865 r{spi, 5, 100, 400}; check(r, kCryo, kCryo_expect); }
static void test_frost() { Max31865 r{spi, 5}; check(r, kFrost, kFrost_expect); }
static void test_three_wires_60_hz() { Max31865 r{spi, 5, 100, 400, W::Three, M::Hz60}; check(r, kHot, kHot_expect); }
static void test_pt1000() { Max31865 r{spi, 5, 1000, 4300, W::Four, M::Hz60}; check(r, kPt1000, kPt1000_expect); }
static void test_curve() {
  for (auto& c : kCurve) TEST_ASSERT_FLOAT_WITHIN(0.002f, c[1], Max31865::temperature_c(c[0]));
}
static void test_open_and_back() {
  Max31865 r{spi, 5};
  native::script_load(kOpen);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_TRUE(r.read()->fault == F::Open);
  TEST_ASSERT_TRUE(r.read()->fault == F::Open);   // cleared, but no new result yet
  TEST_ASSERT_TRUE(r.read()->fault == F::None);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void one_fault(const char* s, F want) {
  Max31865 r{spi, 5};
  native::script_load(s);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_TRUE(r.read()->fault == want);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_short() { one_fault(kShort, F::Short); }
static void test_voltage() { one_fault(kVoltage, F::Voltage); }
static void test_first_result_takes_its_time() {
  Max31865 r{spi, 5};
  native::script_load(kRoom);
  TEST_ASSERT_TRUE(r.begin());
  const uint32_t t0 = vr::millis();
  native::advance_ms(66);
  TEST_ASSERT_FALSE(r.ready());
  TEST_ASSERT_TRUE(r.read().has_value());
  TEST_ASSERT_UINT32_WITHIN(1, 68, vr::millis() - t0);
}
static void test_sets_itself_up_after_power_loss() {
  Max31865 r{spi, 5};
  native::script_load(kPowerLost);
  TEST_ASSERT_TRUE(r.begin());
  TEST_ASSERT_TRUE(r.read().has_value());
  TEST_ASSERT_FALSE(r.read().has_value());
  TEST_ASSERT_FALSE(r.read().has_value());   // sets it up
  TEST_ASSERT_TRUE(r.read().has_value());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_floating_miso_fails_by_name() {
  Max31865 r{spi, 5};
  native::script_load(kFloating);
  TEST_ASSERT_FALSE(vr::begin(r));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MAX31865 FAIL\n[E] MAX31865 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_room); RUN_TEST(test_liquid_nitrogen); RUN_TEST(test_frost); RUN_TEST(test_three_wires_60_hz); RUN_TEST(test_pt1000);
  RUN_TEST(test_curve); RUN_TEST(test_open_and_back); RUN_TEST(test_short); RUN_TEST(test_voltage);
  RUN_TEST(test_first_result_takes_its_time); RUN_TEST(test_sets_itself_up_after_power_loss); RUN_TEST(test_floating_miso_fails_by_name);
  return UNITY_END();
}
