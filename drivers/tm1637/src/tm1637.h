// TM1637 LED display driver (4- or 6-digit 7-segment modules) for Verino, written from the Titan Micro TM1637
// datasheet. Two open-drain lines, CLK and DIO, each with a pull-up (most modules carry them). Segment byte:
// bit 0..6 = a..g, bit 7 = the digit's point (on many 4-digit clock modules the second digit's bit 7 is the
// colon). The chip acknowledges every byte; naks() counts bytes it did not acknowledge (a wiring check).
#pragma once
#include <verino.h>

class Tm1637 {
 public:
  static constexpr const char* kName = "TM1637";
  Tm1637(vr::PinId clk, vr::PinId dio, uint8_t digits = 4)
      : clk_(clk, vr::OpenDrain), dio_(dio, vr::OpenDrain), digits_(digits > 6 ? 6 : digits) {}
  bool begin();                                     // lines released, display cleared and on at full brightness
  void write(const uint8_t* segments, uint8_t n, uint8_t pos = 0);   // n segment bytes from digit pos (0 = left)
  void show_number(int32_t value, bool leading_zeros = false);       // right-aligned; "-" for a minus sign
  void clear();
  void set_brightness(uint8_t level, bool on = true);   // level 0..7: pulse width 1/16 .. 14/16
  static uint8_t digit(uint8_t d);                  // segments of 0..9 (other values: blank)
  uint32_t naks() const { return naks_; }

 private:
  void start();
  void stop();
  void put(uint8_t b);
  void command(uint8_t c);
  vr::Pin clk_, dio_;
  uint8_t digits_;
  uint8_t control_ = 0x88 | 7;   // display on, brightest
  uint32_t naks_ = 0;
};
