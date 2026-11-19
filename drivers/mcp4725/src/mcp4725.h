// MCP4725 12-bit DAC with EEPROM on I2C for Verino, written from the Microchip datasheet
// (DS22039D). Output = VDD * code / 4096.
#pragma once
#include <verino.h>

class Mcp4725 {
 public:
  static constexpr const char* kName = "MCP4725";
  // addr: 0x60..0x67 (A0 pin and the factory A2/A1 option of the part number). vdd_mv: the supply,
  // which is the reference.
  explicit Mcp4725(vr::I2c& bus, uint8_t addr = 0x60, uint16_t vdd_mv = 3300) : dev_(bus, addr), vdd_mv_(vdd_mv) {}
  bool begin();                       // reads the registers (presence)
  bool write(uint16_t code);          // 0..4095, fast write, output updates at the stop condition
  bool write_mv(float mv);            // clipped to 0..VDD
  bool store(uint16_t code);          // DAC and EEPROM: the value after the next power-up (~25 ms)
  uint16_t eeprom() const { return eeprom_; }   // EEPROM code read by begin()

 private:
  vr::I2cDevice dev_;
  uint16_t vdd_mv_;
  uint16_t eeprom_ = 0;
};
