// INA219 driver against an independent model (tests/models/ina219.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <ina219.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void check(Ina219& ina, const char* begin, const char* sample, const float* e) {
  native::script_load((std::string(begin) + sample).c_str());
  TEST_ASSERT_TRUE(ina.begin());
  auto m = ina.read();
  TEST_ASSERT_TRUE(m.has_value());
  const float got[4] = {m->bus_v, m->shunt_mv, m->current_ma, m->power_mw};
  for (int i = 0; i < 4; ++i) TEST_ASSERT_FLOAT_WITHIN(1e-4f * (e[i] < 0 ? -e[i] : e[i]) + 1e-3f, e[i], got[i]);
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_load() { Ina219 ina{bus}; check(ina, kBegin40, kLoad, kLoad_expect); }
static void test_reverse_current_small_shunt() { Ina219 ina{bus, 0x45, 0.01f}; check(ina, kBegin45, kReverse, kReverse_expect); }
static void test_full_scale() { Ina219 ina{bus}; check(ina, kBegin40, kFullScale, kFullScale_expect); }

static void test_config_readback_mismatch_fails() {
  Ina219 ina{bus};
  native::script_load("W 40 00 39 9F\nR 40 00 > 00 00\n");   // another chip at 0x40
  TEST_ASSERT_FALSE(vr::begin(ina));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST INA219 FAIL\n[E] INA219 failed to start\n", native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_load);
  RUN_TEST(test_reverse_current_small_shunt);
  RUN_TEST(test_full_scale);
  RUN_TEST(test_config_readback_mismatch_fails);
  return UNITY_END();
}
