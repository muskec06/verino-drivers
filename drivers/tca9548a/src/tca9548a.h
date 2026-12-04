// TCA9548A 8-channel I2C switch for Verino, written from the TI datasheet (SCPS207). One control byte:
// bit n connects downstream channel n to the main bus; the new setting takes effect at the STOP, so the
// next transfer already goes through it. Several channels may be on at once (then their parts must not
// share an address). Power-up and RESET: every channel off.
#pragma once
#include <verino.h>

class Tca9548a {
 public:
  static constexpr const char* kName = "TCA9548A";
  // addr: 0x70..0x77 (A0..A2 pins).
  explicit Tca9548a(vr::I2c& bus, uint8_t addr = 0x70) : dev_(bus, addr) {}
  bool begin();                              // every channel off
  bool select(uint8_t channel);              // only this channel (0..7) on
  bool set_channels(uint8_t mask);           // bit n: channel n on; 0: all off
  std::optional<uint8_t> read();             // the control byte as the switch holds it

 private:
  vr::I2cDevice dev_;
};
