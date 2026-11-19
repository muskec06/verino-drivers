// MCP23017 driver against the datasheet register map (DS20001952C table 3-5, IOCON.BANK = 0):
// IODIRA 00h / IODIRB 01h, GPPUA 0Ch, GPIOA 12h, OLATA 14h, IOCON 0Ah; A then B in one transfer.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <mcp23017.h>
vr::I2c bus{{0, 21, 22}};
using M = Mcp23017::Mode;
static const char* kBegin = "W 20 0A 00\nW 20 00 FF FF\nW 20 0C 00 00\nW 20 14 00 00\n";

static void test_modes_and_outputs() {
  Mcp23017 io{bus};
  native::script_load(cat(kBegin, "W 20 00 FE FF\nW 20 0C 00 01\nW 20 14 01 00\nW 20 00 FE 7F\nW 20 14 01 80\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.mode(0, M::Output));        // GPA0 out
  TEST_ASSERT_TRUE(io.mode(8, M::InputPullup));   // GPB0 pull-up, already an input
  TEST_ASSERT_TRUE(io.write(0, true));
  TEST_ASSERT_TRUE(io.mode(15, M::Output));       // GPB7 out
  TEST_ASSERT_TRUE(io.write(15, true));
  TEST_ASSERT_FALSE(io.mode(16, M::Output));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_reads_port_a_low_byte() {
  Mcp23017 io{bus};
  native::script_load(cat(kBegin, "R 20 12 > 01 80\nR 20 12 > 00 01\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_EQUAL_HEX16(0x8001, *io.read_port());
  TEST_ASSERT_TRUE(*io.read(8));
}
static void test_missing_chip_fails_by_name() {
  Mcp23017 io{bus};
  native::script_load("W 20 0A 00 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(io));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MCP23017 FAIL\n[E] MCP23017 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_modes_and_outputs); RUN_TEST(test_reads_port_a_low_byte); RUN_TEST(test_missing_chip_fails_by_name);
  return UNITY_END();
}
