// PCA9685 driver against an independent model (tests/models/pca9685.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
[[maybe_unused]] static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <pca9685.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};

static void test_frequencies() {
  struct { uint16_t hz; const char* s; unsigned p; } c[] = {{50, kBegin50, kPrescale50}, {200, kBegin200, kPrescale200},
                                                           {1526, kBegin1526, kPrescale1526}};
  for (auto& x : c) {
    Pca9685 pwm{bus, 0x40, x.hz};
    native::script_load(x.s);
    TEST_ASSERT_TRUE(pwm.begin());
    TEST_ASSERT_EQUAL(x.p, pwm.prescale());
    DONE();
  }
}
static void test_duty_full_on_full_off() {
  Pca9685 pwm{bus};
  native::script_load(cat(kBegin50, kDuty).c_str());
  TEST_ASSERT_TRUE(pwm.begin());
  TEST_ASSERT_TRUE(pwm.set_duty_permille(15, 250));
  TEST_ASSERT_TRUE(pwm.set_duty_permille(3, 1000));
  TEST_ASSERT_TRUE(pwm.set_duty_permille(0, 0));
  TEST_ASSERT_TRUE(pwm.set_duty_permille(7, 500));
  TEST_ASSERT_FALSE(pwm.set_duty_permille(16, 500));
  DONE();
}
static void test_servo_pulses() {
  Pca9685 pwm{bus};
  native::script_load(cat(kBegin50, kServo).c_str());
  TEST_ASSERT_TRUE(pwm.begin());
  TEST_ASSERT_TRUE(pwm.set_pulse_us(1, 500)); TEST_ASSERT_TRUE(pwm.set_pulse_us(1, 1500)); TEST_ASSERT_TRUE(pwm.set_pulse_us(1, 2500));
  DONE();
}
static void test_missing_chip_fails_by_name() {
  Pca9685 pwm{bus};
  native::script_load("R 40 00 > ?1 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(pwm));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST PCA9685 FAIL\n[E] PCA9685 failed to start\n", native::log_text());
}
static void test_channels_again_after_a_loss() {   // begin() finds nobody; the first call that finds the chip sets it up
  Pca9685 pwm{bus};
  native::script_load((std::string("R 40 00 > ?1 = nack\nR 40 00 > ?1 = nack\n") + kBegin50 +
                       "W 40 12 00 10 00 00\nW 40 22 00 00 00 08\n").c_str());   // channel 3 full on, channel 7 half: 2048 of 4096
  TEST_ASSERT_FALSE(pwm.begin());
  TEST_ASSERT_FALSE(pwm.set_duty_permille(3, 1000));
  TEST_ASSERT_TRUE(pwm.set_duty_permille(7, 500));
  DONE();
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_channels_again_after_a_loss);
  RUN_TEST(test_frequencies); RUN_TEST(test_duty_full_on_full_off); RUN_TEST(test_servo_pulses); RUN_TEST(test_missing_chip_fails_by_name);
  return UNITY_END();
}
