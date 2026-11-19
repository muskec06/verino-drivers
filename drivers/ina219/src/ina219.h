// INA219 current, voltage and power monitor on I2C for Verino, written from the TI datasheet
// (SBOS448G). Current is computed from the shunt voltage and the shunt resistor, so the
// calibration register is not used; range 32 V bus, +-320 mV shunt, 12-bit, continuous.
#pragma once
#include <verino.h>

class Ina219 {
 public:
  static constexpr const char* kName = "INA219";
  struct Measurement { float bus_v, shunt_mv, current_ma, power_mw; };

  // addr: 0x40..0x4F (A0/A1 pins, datasheet table 1). shunt_ohm: 0.1 on most breakout boards.
  explicit Ina219(vr::I2c& bus, uint8_t addr = 0x40, float shunt_ohm = 0.1f) : dev_(bus, addr), shunt_ohm_(shunt_ohm) {}
  bool begin();                        // writes and reads back the configuration
  std::optional<Measurement> read();   // latest conversion (532 us per channel)

 private:
  bool reg16(uint8_t reg, uint16_t& v);
  vr::I2cDevice dev_;
  float shunt_ohm_;
};
