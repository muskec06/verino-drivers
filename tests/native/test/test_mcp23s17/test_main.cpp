// MCP23S17 driver against the datasheet SPI framing (DS20001952C 3.2.3, 3.3.2): opcode 0100 A2 A1 A0 R/W,
// register address, data (bank 0, A then B). begin() turns HAEN on at 000 and 100, then reads IOCON back.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <mcp23s17.h>
vr::Spi spi{{2, 18, 23, 19}};
// chip at A2..A0 = 010 (opcode 44h) on chip select 5
static const char* kBegin = "S 05 40 0A 08\nS 05 48 0A 08\nX 05 45 0A 00 > FF FF 08\n"
                            "S 05 44 00 FF FF\nS 05 44 0C 00 00\nS 05 44 14 00 00\nS 05 44 04 00 00\n";

static void test_begin_outputs_and_reads() {
  Mcp23s17 io{spi, 5, 2};
  native::script_load(cat(kBegin, "X 05 45 0A 00 > FF FF 08\nS 05 44 00 FE FF\nX 05 45 0A 00 > FF FF 08\nS 05 44 14 01 00\nX 05 45 0A 00 > FF FF 08\nX 05 45 12 00 00 > FF FF 01 FE\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.mode(0, Mcp23s17::Mode::Output));
  TEST_ASSERT_TRUE(io.write(0, true));
  TEST_ASSERT_FALSE(*io.read(8));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_interrupt_output_keeps_haen() {
  Mcp23s17 io{spi, 5, 2};
  native::script_load(cat(kBegin, "X 05 45 0A 00 > FF FF 08\nS 05 44 0A 4C\nX 05 45 0A 00 > FF FF 4C\nX 05 45 10 00 00 > FF FF FF FE\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.interrupt_output(true, true));
  TEST_ASSERT_EQUAL_HEX16(0xFEFF, *io.captured());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_no_value_without_a_chip() {   // the cable is out (FFh), then the chip is back from power-up (00h)
  Mcp23s17 io{spi, 5, 2};
  const char* gone = "S 05 40 0A 08\nS 05 48 0A 08\nX 05 45 0A 00 > FF FF FF\n";
  native::script_load((cat(kBegin, "X 05 45 0A 00 > FF FF 08\nS 05 44 00 FE FF\n") +
                       "X 05 45 0A 00 > FF FF FF\n" + gone +              // the write finds nobody, and is kept
                       "X 05 45 0A 00 > FF FF FF\n" + gone +              // no value
                       "X 05 45 0A 00 > FF FF 00\n"                       // back: modes and levels again, then the value
                       "S 05 40 0A 08\nS 05 48 0A 08\nX 05 45 0A 00 > FF FF 08\n"
                       "S 05 44 14 01 00\nS 05 44 0C 00 00\nS 05 44 06 00 00\nS 05 44 08 00 00\nS 05 44 04 00 00\nS 05 44 00 FE FF\n"
                       "X 05 45 12 00 00 > FF FF 09 00\n").c_str());
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.mode(0, Mcp23s17::Mode::Output));
  TEST_ASSERT_FALSE(io.write(0, true));
  TEST_ASSERT_FALSE(io.read_port().has_value());
  TEST_ASSERT_TRUE(*io.read(3));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_missing_chip_reads_ff() {   // nothing on MISO: IOCON reads FFh
  Mcp23s17 io{spi, 5};
  native::script_load("S 05 40 0A 08\nS 05 48 0A 08\nX 05 41 0A 00 > FF FF FF\n");
  TEST_ASSERT_FALSE(vr::begin(io));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST MCP23S17 FAIL\n[E] MCP23S17 failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin_outputs_and_reads); RUN_TEST(test_interrupt_output_keeps_haen); RUN_TEST(test_no_value_without_a_chip); RUN_TEST(test_missing_chip_reads_ff);
  return UNITY_END();
}
