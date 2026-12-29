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

static void test_mpu6500() {
  Mpu6050 imu{bus, 0x69, Mpu6050::AccelRange::g4, Mpu6050::GyroRange::dps500};
  check(imu, kTilted6500, kTilted6500_expect);
}
static void test_mpu9250() {
  Mpu6050 imu{bus, 0x68, Mpu6050::AccelRange::g16, Mpu6050::GyroRange::dps2000};
  check(imu, kSpin9250, kSpin9250_expect);
}

static void test_mpu6500_that_lost_its_power_gives_no_wrong_value() {
  Mpu6050 imu{bus, 0x69, Mpu6050::AccelRange::g4, Mpu6050::GyroRange::dps500};
  native::script_load("R 69 75 > 70\nW 69 6B 01\nW 69 1B 08 08\nR 69 1B > 08 08\n"
                      "R 69 3B > 00 00 00 00 40 00 05 37 00 00 00 00 00 00\nR 69 1B > 00 00\n"   // awake, but at 2 g and 250 dps again
                      "R 69 75 > 70\nW 69 6B 01\nW 69 1B 08 08\nR 69 1B > 08 08\n"
                      "R 69 3B > 00 00 00 00 20 00 05 37 00 00 00 00 00 00\nR 69 1B > 08 08\n");
  TEST_ASSERT_TRUE(imu.begin());
  TEST_ASSERT_FALSE(imu.read().has_value());
  auto m = imu.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 1000.0f, m->az_mg);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_other_chip_fails() {
  Mpu6050 imu{bus};
  native::script_load("R 68 75 > 19\n");   // an MPU-6886 answers 19h
  TEST_ASSERT_FALSE(vr::begin(imu));
  TEST_ASSERT_EQUAL_STRING("[W] MPU6050: WHO_AM_I 19, expected 68, 70 or 71\n[I] VR_SELFTEST MPU6050 FAIL\n[E] MPU6050 failed to start\n",
                           native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_flat);
  RUN_TEST(test_tilted_ad0_high);
  RUN_TEST(test_full_scale_spin);
  RUN_TEST(test_mpu6500);
  RUN_TEST(test_mpu9250);
  RUN_TEST(test_mpu6500_that_lost_its_power_gives_no_wrong_value);
  RUN_TEST(test_other_chip_fails);
  return UNITY_END();
}
