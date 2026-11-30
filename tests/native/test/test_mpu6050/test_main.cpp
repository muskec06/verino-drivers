// MPU-6050 driver against an independent model (tests/models/mpu6050.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <mpu6050.h>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void check(Mpu6050& imu, const char* script, const float* e) {
  native::script_load(script);
  TEST_ASSERT_TRUE(imu.begin());
  auto m = imu.read();
  TEST_ASSERT_TRUE(m.has_value());
  const float got[7] = {m->ax_mg, m->ay_mg, m->az_mg, m->gx_mdps, m->gy_mdps, m->gz_mdps, m->temperature_c};
  for (int i = 0; i < 7; ++i) TEST_ASSERT_FLOAT_WITHIN(1e-4f * (e[i] < 0 ? -e[i] : e[i]) + 1e-2f, e[i], got[i]);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_flat() { Mpu6050 imu{bus}; check(imu, kFlat, kFlat_expect); }
static void test_tilted_ad0_high() {
  Mpu6050 imu{bus, 0x69, Mpu6050::AccelRange::g4, Mpu6050::GyroRange::dps500};
  check(imu, kTilted, kTilted_expect);
}
static void test_full_scale_spin() {
  Mpu6050 imu{bus, 0x68, Mpu6050::AccelRange::g16, Mpu6050::GyroRange::dps2000};
  check(imu, kSpin, kSpin_expect);
}

static void test_other_chip_fails() {
  Mpu6050 imu{bus};
  native::script_load("R 68 75 > 70\n");   // an MPU-6500 answers 70h
  TEST_ASSERT_FALSE(vr::begin(imu));
  TEST_ASSERT_EQUAL_STRING("[W] MPU6050: WHO_AM_I 70, expected 68\n[I] VR_SELFTEST MPU6050 FAIL\n[E] MPU6050 failed to start\n",
                           native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_flat);
  RUN_TEST(test_tilted_ad0_high);
  RUN_TEST(test_full_scale_spin);
  RUN_TEST(test_other_chip_fails);
  return UNITY_END();
}
