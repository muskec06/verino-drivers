// SSD1306 driver against an independent model of the controller's GDDRAM layout
// (tests/models/ssd1306.py writes expected.h; the init sequence there is recorded).
#include <unity.h>
#include <verino.h>
#include <verino_native.h>
#include <ssd1306.h>
#include <string>
#include "expected.h"

namespace native = vr::native;
vr::I2c bus{{0, 21, 22}};

void setUp() { native::reset(); native::log_quiet(true); }
void tearDown() {}

static void test_begin_sends_init_sequence() {
  Ssd1306 oled{bus, 0x3C};
  native::script_load(kInit);
  TEST_ASSERT_TRUE(oled.begin());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_text_lands_in_gddram_like_the_model() {
  Ssd1306 oled{bus, 0x3C};
  native::script_load((std::string(kInit) + kHello).c_str());
  TEST_ASSERT_TRUE(oled.begin());
  oled.print("Hi!");
  TEST_ASSERT_TRUE(oled.display());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_scaled_text_and_newline() {
  Ssd1306 oled{bus, 0x3C};
  native::script_load((std::string(kInit) + kBig).c_str());
  TEST_ASSERT_TRUE(oled.begin());
  oled.set_text_size(2);
  oled.printf("%d\nC", 42);
  TEST_ASSERT_TRUE(oled.display());
  TEST_ASSERT_TRUE_MESSAGE(native::script_done(), native::script_error());
}

static void test_missing_display() {
  Ssd1306 oled{bus, 0x3C};
  native::script_load("W 3C 00 AE D5 80 A8 3F D3 00 40 8D 14 20 00 A1 C8 DA 12 81 CF D9 F1 DB 40 A4 A6 AF = nack\n");
  TEST_ASSERT_FALSE(vr::begin(oled));
  TEST_ASSERT_EQUAL_STRING("[I] VR_SELFTEST SSD1306 FAIL\n[E] SSD1306 failed to start\n", native::log_text());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_begin_sends_init_sequence);
  RUN_TEST(test_text_lands_in_gddram_like_the_model);
  RUN_TEST(test_scaled_text_and_newline);
  RUN_TEST(test_missing_display);
  return UNITY_END();
}
