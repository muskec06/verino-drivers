// LCD1602 driver against the HD44780 initialisation and nibble protocol (tests/models/lcd1602.py).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <lcd1602.h>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void test_begin_print_cursor_backlight() {
  Lcd1602 lcd{bus};
  native::script_load(kHello);
  TEST_ASSERT_TRUE(lcd.begin());
  TEST_ASSERT_TRUE(lcd.print("Hi"));
  TEST_ASSERT_TRUE(lcd.set_cursor(5, 1));
  TEST_ASSERT_TRUE(lcd.print("ok"));
  TEST_ASSERT_TRUE(lcd.backlight(false));
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_no_backpack_fails() {
  Lcd1602 lcd{bus};
  native::script_load("W 27 08 = nack\n");
  TEST_ASSERT_FALSE(vr::begin(lcd));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin_print_cursor_backlight);
  RUN_TEST(test_no_backpack_fails);
  return UNITY_END();
}
