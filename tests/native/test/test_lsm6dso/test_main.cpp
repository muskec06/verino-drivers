// LSM6DSO wrapper + ST driver against an independent register model (tests/models/lsm6dso.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <lsm6dso.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
using A = Lsm6dso::AccelRange;
using G = Lsm6dso::GyroRange;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void check(Lsm6dso& imu, const char* init, const char* sample, const float* e) {
  std::string addr(init + 2, 2);
  native::script_load((std::string(init) + "R " + addr + " 1E > 03\n" + sample).c_str());
  TEST_ASSERT_TRUE(imu.begin());
  TEST_ASSERT_TRUE(imu.ready());
  auto m = imu.read();
  TEST_ASSERT_TRUE(m.has_value());
  const float got[6] = {m->ax_mg, m->ay_mg, m->az_mg, m->gx_mdps, m->gy_mdps, m->gz_mdps};
  for (int i = 0; i < 6; ++i) TEST_ASSERT_FLOAT_WITHIN(0.01f + e[i] * 1e-5f * (e[i] < 0 ? -1 : 1), e[i], got[i]);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_default() { Lsm6dso imu{bus}; check(imu, kDefault_init, kDefault_sample, kDefault_expect); }
static void test_wide_ranges_fast_high_address() {
  Lsm6dso imu{bus, 0x6B, A::g16, G::dps2000, 833};
  check(imu, kWide_init, kWide_sample, kWide_expect);
}
static void test_125dps() {
  Lsm6dso imu{bus, 0x6A, A::g8, G::dps125, 100};
  check(imu, kSlow_init, kSlow_sample, kSlow_expect);
}

static void test_not_ready() {
  Lsm6dso imu{bus};
  native::script_load((std::string(kDefault_init) + "R 6A 1E > 02\n").c_str());
  TEST_ASSERT_TRUE(imu.begin());
  TEST_ASSERT_FALSE(imu.ready());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_wrong_chip_id_fails_by_name() {
  Lsm6dso imu{bus};
  native::script_load("R 6A 0F > 69\n");   // LSM6DS3 answers 69h
  TEST_ASSERT_FALSE(vr::begin(imu));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST LSM6DSO FAIL\n[E] LSM6DSO failed to start\n", native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_default);
  RUN_TEST(test_wide_ranges_fast_high_address);
  RUN_TEST(test_125dps);
  RUN_TEST(test_not_ready);
  RUN_TEST(test_wrong_chip_id_fails_by_name);
  return UNITY_END();
}
