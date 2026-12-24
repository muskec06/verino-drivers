// PCF8574 driver against the datasheet protocol (NXP PCF8574 rev. 5, 8.1/8.2): one data byte per
// write sets all pins, one byte per read returns the pin levels.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <string>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
[[maybe_unused]] static std::string cat(const char* a, const char* b) { return std::string(a) + b; }
#include <pcf8574.h>
vr::I2c bus{{0, 21, 22}};

static void test_writes_keep_the_other_pins() {
  Pcf8574 io{bus, 0x27};
  native::script_load("W 27 FF\nW 27 FE\nW 27 BE\nW 27 BF\nW 27 55\n");
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.write(0, false));
  TEST_ASSERT_TRUE(io.write(6, false));
  TEST_ASSERT_TRUE(io.write(0, true));
  TEST_ASSERT_TRUE(io.write(uint8_t(0x55)));
  TEST_ASSERT_FALSE(io.write(8, true));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_reads() {
  Pcf8574 io{bus, 0x38};   // PCF8574A range
  native::script_load("W 38 FF\nR 38 > 7F\nR 38 > 80\n");
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_FALSE(*io.read(7));
  TEST_ASSERT_EQUAL_HEX8(0x80, *io.read());
}
static void test_failed_write_comes_with_the_next() {
  Pcf8574 io{bus};
  native::script_load("W 20 FF\nW 20 FE = nack\nW 20 FC\n");
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_FALSE(io.write(0, false));
  TEST_ASSERT_TRUE(io.write(1, false));   // pin 0 is wanted low since the call before
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_port_again_after_a_loss() {   // back from power-up every pin is high: the port is written before it is read
  Pcf8574 io{bus};
  native::script_load("W 20 FF\nW 20 0F\nR 20 > ?1 = nack\nW 20 0F = nack\nW 20 0F\nR 20 > 0E\nR 20 > 0F\n");
  TEST_ASSERT_TRUE(io.begin());
  TEST_ASSERT_TRUE(io.write(uint8_t(0x0F)));
  TEST_ASSERT_FALSE(io.read().has_value());
  TEST_ASSERT_FALSE(io.read().has_value());
  TEST_ASSERT_EQUAL_HEX8(0x0E, *io.read());
  TEST_ASSERT_EQUAL_HEX8(0x0F, *io.read());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_writes_keep_the_other_pins); RUN_TEST(test_reads); RUN_TEST(test_failed_write_comes_with_the_next); RUN_TEST(test_port_again_after_a_loss);
  return UNITY_END();
}
