// 24LC256 and MB85RC256V driver against an independent model (tests/models/eeprom24.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
#include <string.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <eeprom24.h>
#include "expected.h"
vr::I2c bus{{0, 21, 22}};

static void test_write_stops_at_the_page_and_polls() {
  Eeprom24 m{bus};
  native::script_load(kCross);
  TEST_ASSERT_TRUE(m.write(0x7C, kData, 10));
  DONE();
}
static void test_long_write_and_read() {
  Eeprom24 m{bus};
  native::script_load((std::string(kLong) + kReadLong).c_str());
  TEST_ASSERT_TRUE(m.write(0x1020, kData, sizeof kData));
  uint8_t got[sizeof kData] = {};
  TEST_ASSERT_TRUE(m.read(0x1020, got, sizeof got));
  TEST_ASSERT_EQUAL_MEMORY(kData, got, sizeof got);
  DONE();
}
static void test_fram_has_no_pages_and_no_wait() {
  Eeprom24 m{bus, 0x51, Eeprom24::kMb85rc256v};
  native::script_load(kFram);
  TEST_ASSERT_TRUE(m.write(0x7C, kData, 70));
  TEST_ASSERT_EQUAL_UINT32(0, vr::millis());
  DONE();
}
static void test_value_at_the_last_bytes() {
  Eeprom24 m{bus};
  native::script_load(kValue);
  uint32_t v = 0;
  TEST_ASSERT_TRUE(m.write(0x7FFC, uint32_t(0x01020304)));
  TEST_ASSERT_TRUE(m.read(0x7FFC, v));
  TEST_ASSERT_EQUAL_HEX32(0x01020304, v);
  DONE();
}
static void test_outside_the_memory_touches_no_bus() {
  Eeprom24 m{bus};
  native::script_load("");
  uint8_t b[8] = {};
  TEST_ASSERT_FALSE(m.write(0x7FFD, b, 4));
  TEST_ASSERT_FALSE(m.read(0x8000, b, 1));
  TEST_ASSERT_FALSE(m.read(1, b, SIZE_MAX));
  TEST_ASSERT_EQUAL_STRING("", native::trace());
}
static void test_verify_finds_one_wrong_bit() {
  Eeprom24 m{bus};
  native::script_load((std::string(kSame) + kBroken).c_str());
  TEST_ASSERT_TRUE(m.verify(0, kData, 20));
  TEST_ASSERT_FALSE(m.verify(0, kData, 20));
  DONE();
}
static void test_a_part_that_stays_busy_fails_after_the_write_time() {
  Eeprom24 m{bus};
  std::string s = "W 50 00 00 03\n";
  for (int i = 0; i < 200; ++i) s += "W 50 = nack\n";
  native::script_load(s.c_str());
  TEST_ASSERT_FALSE(m.write(0, kData, 1));
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(5, vr::millis());   // TWC
  TEST_ASSERT_LESS_OR_EQUAL_UINT32(10, vr::millis());
}
static void test_missing_part_fails_by_name() {
  Eeprom24 m{bus};
  native::script_load("W 50 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(m));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST EEPROM24 FAIL\n[E] EEPROM24 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_write_stops_at_the_page_and_polls); RUN_TEST(test_long_write_and_read);
  RUN_TEST(test_fram_has_no_pages_and_no_wait); RUN_TEST(test_value_at_the_last_bytes);
  RUN_TEST(test_outside_the_memory_touches_no_bus); RUN_TEST(test_verify_finds_one_wrong_bit);
  RUN_TEST(test_a_part_that_stays_busy_fails_after_the_write_time); RUN_TEST(test_missing_part_fails_by_name);
  return UNITY_END();
}
