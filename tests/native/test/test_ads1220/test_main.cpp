// ADS1220 driver against an independent model (tests/models/ads1220.py), SPI replay.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#include <ads1220.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};
using G = Ads1220::Gain;
using R = Ads1220::Rate;
using V = Ads1220::Reference;
using P = Ads1220::Pair;

static void done() { TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error()); }
static void test_input_against_ground() {
  Ads1220 adc{spi, 5};
  native::script_load(kSingle);
  TEST_ASSERT_TRUE(adc.begin());
  const uint32_t t0 = vr::micros();
  TEST_ASSERT_FLOAT_WITHIN(0.0005f, 1234.5f, *adc.read_mv(1));
  TEST_ASSERT_UINT32_WITHIN(1000, 52000, vr::micros() - t0);   // table 8-4: 50.01 ms, 51.08 ms with a slow oscillator
  done();
}
static void test_negative_pair() {
  Ads1220 adc{spi, 5};
  native::script_load(kNegative);
  TEST_ASSERT_TRUE(adc.begin());
  TEST_ASSERT_FLOAT_WITHIN(0.0003f, -10.0f, *adc.read_diff_mv(P::a1a0));
  done();
}
static void test_chip_temperature() {
  for (auto c : {std::pair<const char*, float>{kChip75, 75.0f}, {kChipMinus25, -25.0f}}) {
    Ads1220 adc{spi, 5};
    native::script_load(c.first);
    TEST_ASSERT_TRUE(adc.begin());
    TEST_ASSERT_EQUAL_FLOAT(c.second, *adc.temperature_c());
    done();
  }
}
static void test_bridge_with_its_own_reference() {
  Ads1220 adc{spi, 5, G::x128, R::sps1000, V::Pins, 3000};
  native::script_load(kBridge);
  TEST_ASSERT_TRUE(adc.begin());
  const uint32_t t0 = vr::micros();
  TEST_ASSERT_EQUAL_INT32(kBridgeCode, *adc.read_raw(P::a1a2));
  TEST_ASSERT_UINT32_WITHIN(500, 2000, vr::micros() - t0);     // 1.11 ms with a slow oscillator
  done();
  TEST_ASSERT_FALSE(adc.read_mv(0).has_value());               // no gain above 4 against ground
}
static void test_power_lost_during_a_conversion() {
  Ads1220 adc{spi, 5};
  native::script_load(kPowerLost);
  TEST_ASSERT_TRUE(adc.begin());
  TEST_ASSERT_FALSE(adc.read_mv(0).has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.0003f, 1.0f, *adc.read_mv(0));
  TEST_ASSERT_FALSE(adc.read_mv(4).has_value());
  done();
}
static void test_floating_miso_fails_by_name() {
  Ads1220 adc{spi, 5};
  native::script_load(kFloating);
  TEST_ASSERT_FALSE(vr::begin(adc));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST ADS1220 FAIL\n[E] ADS1220 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_input_against_ground); RUN_TEST(test_negative_pair); RUN_TEST(test_chip_temperature);
  RUN_TEST(test_bridge_with_its_own_reference); RUN_TEST(test_power_lost_during_a_conversion); RUN_TEST(test_floating_miso_fails_by_name);
  return UNITY_END();
}
