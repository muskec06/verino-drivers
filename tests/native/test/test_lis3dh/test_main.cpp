// LIS3DH wrapper + ST driver against an independent register model (tests/models/lis3dh.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <lis3dh.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void check(Lis3dh& a, const char* init, const char* sample, const float* mg) {
  native::script_load((std::string(init) + "R " + std::string(init + 2, 2) + " 27 > 08\n" + sample).c_str());
  TEST_ASSERT_TRUE(a.begin());
  TEST_ASSERT_TRUE(a.ready());
  auto m = a.read();
  TEST_ASSERT_TRUE(m.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, mg[0], m->x_mg);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, mg[1], m->y_mg);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, mg[2], m->z_mg);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_2g_100hz() {
  Lis3dh a{bus, 0x18, Lis3dh::Range::g2, 100};
  check(a, k2g_init, k2g_sample, k2g_mg);
}

static void test_16g_400hz_high_address() {
  Lis3dh a{bus, 0x19, Lis3dh::Range::g16, 400};
  check(a, k16g_init, k16g_sample, k16g_mg);
}

static void test_not_ready() {
  Lis3dh a{bus, 0x18};
  native::script_load((std::string(k2g_init) + "R 18 27 > 00\n").c_str());
  TEST_ASSERT_TRUE(a.begin());
  TEST_ASSERT_FALSE(a.ready());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_wrong_chip_id_fails_by_name() {
  Lis3dh a{bus, 0x18};
  native::script_load("R 18 0F > 32\n");   // LIS331DLH and others answer differently
  TEST_ASSERT_FALSE(vr::begin(a));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST LIS3DH FAIL\n[E] LIS3DH failed to start\n", native::log_text());
}

static void test_missing_device() {
  Lis3dh a{bus, 0x18};
  native::script_load("R 18 0F > 33 = nack\n");
  TEST_ASSERT_FALSE(a.begin());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_2g_100hz);
  RUN_TEST(test_16g_400hz_high_address);
  RUN_TEST(test_not_ready);
  RUN_TEST(test_wrong_chip_id_fails_by_name);
  RUN_TEST(test_missing_device);
  return UNITY_END();
}
