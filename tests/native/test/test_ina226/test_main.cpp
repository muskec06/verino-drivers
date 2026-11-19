// INA226 driver against an independent model (tests/models/ina226.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <ina226.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};

static void check(float r, const char* s, const float* e) {
  Ina226 ina{bus, 0x40, r};
  native::script_load(cat(kBegin, s).c_str());
  TEST_ASSERT_TRUE(ina.begin());
  auto m = ina.read();
  TEST_ASSERT_TRUE(m.has_value());
  const float got[4] = {m->bus_v, m->shunt_mv, m->current_ma, m->power_mw};
  for (int i = 0; i < 4; ++i) TEST_ASSERT_FLOAT_WITHIN(1e-4f * (e[i] < 0 ? -e[i] : e[i]) + 1e-3f, e[i], got[i]);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_load() { check(0.1f, kLoad, kLoad_expect); }
static void test_reverse_full_scale_small_shunt() { check(0.002f, kReverse, kReverse_expect); }
static void test_ina219_at_same_address_is_refused() {
  Ina226 ina{bus};
  native::script_load("R 40 FE > 00 00\n");   // an INA219 has no ID register there
  TEST_ASSERT_FALSE(vr::begin(ina));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST INA226 FAIL\n[E] INA226 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_load); RUN_TEST(test_reverse_full_scale_small_shunt); RUN_TEST(test_ina219_at_same_address_is_refused);
  return UNITY_END();
}
