// MCP3008 10-bit 8-channel ADC on SPI for Verino, written from the Microchip datasheet
// (DS21295D). 1 MHz (works from 2.7 V), SPI mode 0.
#pragma once
#include <verino.h>

class Mcp3008 {
 public:
  static constexpr const char* kName = "MCP3008";
  // vref_mv: the voltage on VREF.
  Mcp3008(vr::Spi& bus, vr::PinId cs, uint16_t vref_mv = 3300) : dev_(bus, cs, vr::mhz(1), vr::SpiMode0), vref_mv_(vref_mv) {}
  bool begin() { return read_raw(0).has_value(); }   // no ID to check: false only when MISO stays high (no chip, pull-up)
  std::optional<uint16_t> read_raw(uint8_t channel);   // CH0..CH7 against GND, 0..1023
  std::optional<uint16_t> read_diff_raw(uint8_t pair); // 0: CH0-CH1, 1: CH1-CH0, 2: CH2-CH3, ... 7: CH7-CH6
  std::optional<float> read_mv(uint8_t channel);
 private:
  std::optional<uint16_t> convert(uint8_t select);
  vr::SpiDevice dev_;
  uint16_t vref_mv_;
};
