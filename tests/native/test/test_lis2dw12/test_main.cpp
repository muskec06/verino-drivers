// LIS2DW12 wrapper + ST driver against an independent register model (tests/models/lis2dw12.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <lis2dw12.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void check(Lis2dw12& a, const char* init, const char* sample, const float* mg) {
  native::script_load((std::string(init) + "R " + std::string(init + 2, 2) + " 27 > 01\n" + sample).c_str());
  TEST_ASSERT_TRUE(a.begin());
  TEST_ASSERT_TRUE(a.ready());
  auto m = a.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.02f, mg[0], m->x_mg);
  TEST_ASSERT_FLOAT_WITHIN(0.02f, mg[1], m->y_mg);
  TEST_ASSERT_FLOAT_WITHIN(0.02f, mg[2], m->z_mg);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_2g_100hz() {
  Lis2dw12 a{bus, 0x19, Lis2dw12::Range::g2, 100};
  check(a, k2g_init, k2g_sample, k2g_mg);
}

static void test_16g_1600hz_low_address() {
  Lis2dw12 a{bus, 0x18, Lis2dw12::Range::g16, 1600};
  check(a, k16g_init, k16g_sample, k16g_mg);
}

static void test_not_ready() {
  Lis2dw12 a{bus};
  native::script_load((std::string(k2g_init) + "R 19 27 > 00\n").c_str());
  TEST_ASSERT_TRUE(a.begin());
  TEST_ASSERT_FALSE(a.ready());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_wrong_chip_id_fails_by_name() {
  Lis2dw12 a{bus};
  native::script_load("R 19 0F > 33\n");   // a LIS3DH at the same address answers 33h
  TEST_ASSERT_FALSE(vr::begin(a));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST LIS2DW12 FAIL\n[E] LIS2DW12 failed to start\n", native::log_text());
}

static void test_missing_device() {
  Lis2dw12 a{bus};
  native::script_load("R 19 0F > 44 = nack\n");
  TEST_ASSERT_FALSE(a.begin());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_2g_100hz);
  RUN_TEST(test_16g_1600hz_low_address);
  RUN_TEST(test_not_ready);
  RUN_TEST(test_wrong_chip_id_fails_by_name);
  RUN_TEST(test_missing_device);
  return UNITY_END();
}
