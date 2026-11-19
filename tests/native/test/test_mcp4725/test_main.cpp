// MCP4725 driver against an independent model (tests/models/mcp4725.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
[[maybe_unused]] static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <mcp4725.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};

static void test_begin_reads_eeprom() {
  Mcp4725 dac{bus};
  native::script_load(kBegin);
  TEST_ASSERT_TRUE(dac.begin());
  TEST_ASSERT_EQUAL_HEX16(kEeprom, dac.eeprom());
}
static void test_fast_writes() {
  Mcp4725 dac{bus};
  native::script_load((std::string(kWrite0) + kWriteMax + kWrite1234).c_str());
  TEST_ASSERT_TRUE(dac.write(0)); TEST_ASSERT_TRUE(dac.write(4095)); TEST_ASSERT_TRUE(dac.write(1234));
  TEST_ASSERT_FALSE(dac.write(4096));
  DONE();
}
static void test_millivolts() {
  Mcp4725 dac{bus};
  native::script_load((std::string(kMv1650) + kMv5000 + kMv500).c_str());
  TEST_ASSERT_TRUE(dac.write_mv(1650)); TEST_ASSERT_TRUE(dac.write_mv(5000));
  TEST_ASSERT_TRUE(dac.write_mv(500));   // 620.6 -> 621: rounded, not cut
  DONE();
  Mcp4725 dac5{bus, 0x60, 5000};
  native::script_load(kMv1000at5v);
  TEST_ASSERT_TRUE(dac5.write_mv(1000));
  DONE();
}
static void test_store_waits_for_eeprom() {
  Mcp4725 dac{bus};
  native::script_load(kStore);
  TEST_ASSERT_TRUE(dac.store(3000));
  TEST_ASSERT_EQUAL(3000, dac.eeprom());
  DONE();
}
static void test_missing_dac_fails_by_name() {
  Mcp4725 dac{bus};
  native::script_load("R 60 > ?5 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(dac));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MCP4725 FAIL\n[E] MCP4725 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin_reads_eeprom); RUN_TEST(test_fast_writes); RUN_TEST(test_millivolts);
  RUN_TEST(test_store_waits_for_eeprom); RUN_TEST(test_missing_dac_fails_by_name);
  return UNITY_END();
}
