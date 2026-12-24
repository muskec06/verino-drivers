// 16x2 character LCD (HD44780) on a PCF8574 I2C backpack for Verino, written from the Hitachi HD44780U datasheet.
// Backpack wiring (the common one, as in the LiquidCrystal_I2C library): P0 RS, P1 RW, P2 E, P3 backlight,
// P4-P7 D4-D7. Address 0x27 (PCF8574, A2..A0 high) or 0x3F (PCF8574A); the jumpers select the others.
#pragma once
#include <verino.h>

class Lcd1602 {
 public:
  static constexpr const char* kName = "LCD1602";
  explicit Lcd1602(vr::I2c& bus, uint8_t addr = 0x27) : dev_(bus, addr) {}
  bool begin();                              // 4-bit initialisation by instruction, 2 lines, display on, clear
  bool clear();                              // blank, cursor home (1.52 ms)
  bool set_cursor(uint8_t col, uint8_t row); // row 0 or 1, col 0..15
  bool print(const char* text);              // characters from the cursor on; stops at the string's end
  bool backlight(bool on);

 private:
  bool send(uint8_t value, bool data);
  bool nibble(uint8_t n, bool data);
  vr::I2cDevice dev_;
  uint8_t light_ = 0x08;
  bool lost_ = false;   // a write failed: the display may have lost its power
};
