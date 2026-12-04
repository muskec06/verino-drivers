// TCA9548A driver against the datasheet protocol (TI SCPS207, 8.6): one control byte per write, bit n =
// channel n; a read returns the control byte.
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
namespace native = vr::native;
void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}
#include <tca9548a.h>
vr::I2c bus{{0, 21, 22}};

static void test_select_and_mask() {
  Tca9548a mux{bus, 0x71};
  native::script_load("W 71 00\nW 71 01\nW 71 80\nW 71 05\nR 71 > 05\n");
  TEST_ASSERT_TRUE(mux.begin());
  TEST_ASSERT_TRUE(mux.select(0));
  TEST_ASSERT_TRUE(mux.select(7));
  TEST_ASSERT_FALSE(mux.select(8));            // no bus traffic for a channel that does not exist
  TEST_ASSERT_TRUE(mux.set_channels(0x05));
  TEST_ASSERT_EQUAL_HEX8(0x05, *mux.read());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}
static void test_missing_chip_fails_by_name() {
  Tca9548a mux{bus};
  native::script_load("W 70 00 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(mux));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST TCA9548A FAIL\n[E] TCA9548A failed to start\n", native::log_text());
}
int main() {
  UNITY_BEGIN();
  RUN_TEST(test_select_and_mask); RUN_TEST(test_missing_chip_fails_by_name);
  return UNITY_END();
}
