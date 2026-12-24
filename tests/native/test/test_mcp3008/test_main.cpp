// MCP3008 driver against an independent model (tests/models/mcp3008.py), full-duplex SPI replay.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
[[maybe_unused]] static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#define DONE() TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error())
#include <mcp3008.h>
#include "expected.h"
vr::Spi spi{{2, 18, 23, 19}};

static void test_single_ended_and_millivolts() {
  Mcp3008 adc{spi, 5, 3300};
  native::script_load((std::string(kCh2) + kCh2 + kCh7Full).c_str());
  TEST_ASSERT_EQUAL(kCh2_code, *adc.read_raw(2));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, kCh2_mv, *adc.read_mv(2));
  TEST_ASSERT_EQUAL(kCh7Full_code, *adc.read_raw(7));
  DONE();
}
static void test_differential() {
  Mcp3008 adc{spi, 5};
  native::script_load(kDiff76);
  TEST_ASSERT_EQUAL(kDiff76_code, *adc.read_diff_raw(7));
  DONE();
}
static void test_bad_channel() {
  Mcp3008 adc{spi, 5};
  TEST_ASSERT_FALSE(adc.read_raw(8).has_value());
  TEST_ASSERT_FALSE(adc.read_diff_raw(8).has_value());
}
static void test_empty_bus_is_an_error() {   // the null bit before B9 reads 0 from a chip (figure 6-1)
  Mcp3008 adc{spi, 5};
  native::script_load("X 05 01 80 00 > FF FF FF\nX 05 01 80 00 > FF FF FF\n");
  TEST_ASSERT_FALSE(adc.begin());
  TEST_ASSERT_FALSE(adc.read_mv(0).has_value());
  DONE();
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_single_ended_and_millivolts); RUN_TEST(test_differential); RUN_TEST(test_bad_channel); RUN_TEST(test_empty_bus_is_an_error);
  return UNITY_END();
}
