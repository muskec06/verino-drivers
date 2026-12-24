// MCP23008 driver against the datasheet register map (DS21919 table 1-3): IODIR 00h, GPINTEN 02h,
// DEFVAL 03h, INTCON 04h, IOCON 05h, GPPU 06h, INTF 07h, INTCAP 08h, GPIO 09h, OLAT 0Ah.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <mcp23008.h>
vr::I2c bus{{0, 21, 22}};
using M = Mcp23008::Mode;
static const char* kBegin = "W 21 05 00\nW 21 00 FF\nW 21 06 00\nW 21 0A 00\nW 21 02 00\n";

static void test_modes_outputs_and_reads() {
  Mcp23008 io{bus, 0x21};
  native::script_load(cat(kBegin, "W 21 00 FE\nW 21 06 80\nW 21 0A 01\nR 21 09 > 7F\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.mode(0, M::Output));
  TEST_ASSERT_TRUE(io.mode(7, M::InputPullup));
  TEST_ASSERT_TRUE(io.write(0, true));
  TEST_ASSERT_FALSE(*io.read(7));
  TEST_ASSERT_FALSE(io.mode(8, M::Output));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_interrupts() {
  Mcp23008 io{bus, 0x21};
  native::script_load(cat(kBegin, "W 21 03 08\nW 21 04 08\nW 21 02 08\nW 21 05 04\nR 21 07 > 08\nR 21 08 > F7\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.interrupt(3, Mcp23008::Irq::WhileLow));
  TEST_ASSERT_TRUE(io.interrupt_output(true));
  TEST_ASSERT_EQUAL_HEX8(0x08, *io.flags());
  TEST_ASSERT_EQUAL_HEX8(0xF7, *io.captured());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_missing_chip_fails_by_name() {
  Mcp23008 io{bus};
  native::script_load("W 20 05 00 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(io));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MCP23008 FAIL\n[E] MCP23008 failed to start\n", native::log_text());
}
static void test_set_up_again_after_a_loss() {
  Mcp23008 io{bus, 0x21};
  native::script_load(cat(kBegin, "W 21 00 FE\nW 21 0A 01 = nack\nW 21 05 00 = nack\n"
      "W 21 05 00\nW 21 0A 01\nW 21 06 00\nW 21 03 00\nW 21 04 00\nW 21 02 00\nW 21 00 FE\nR 21 09 > 01\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.mode(0, M::Output));
  TEST_ASSERT_FALSE(io.write(0, true));       // kept
  TEST_ASSERT_FALSE(io.read_port().has_value());
  TEST_ASSERT_TRUE(*io.read(0));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_set_up_again_after_a_loss);
  RUN_TEST(test_modes_outputs_and_reads); RUN_TEST(test_interrupts); RUN_TEST(test_missing_chip_fails_by_name);
  return UNITY_END();
}
