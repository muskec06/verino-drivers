// INA226 current, voltage and power monitor on I2C for Verino, written from the TI datasheet
// (SBOS547A). Current is computed from the shunt voltage and the shunt resistor (no calibration
// register); 16 averages, 1.1 ms conversions, continuous.
#pragma once
#include <verino.h>

class Ina226 {
 public:
  static constexpr const char* kName = "INA226";
  struct Measurement { float bus_v, shunt_mv, current_ma, power_mw; };

  // addr: 0x40..0x4F (A0/A1, datasheet table 2). shunt_ohm: 0.1 on most breakout boards.
  explicit Ina226(vr::I2c& bus, uint8_t addr = 0x40, float shunt_ohm = 0.1f) : dev_(bus, addr), shunt_ohm_(shunt_ohm) {}
  bool begin();                        // checks the manufacturer and die ID, writes the configuration
  std::optional<Measurement> read();   // latest averaged conversion (~35 ms per new value)

 private:
  bool reg16(uint8_t reg, uint16_t& v);
  vr::I2cDevice dev_;
  float shunt_ohm_;
};
