// SHT40/41/43/45 temperature and humidity sensor on I2C for Verino.
// Wraps Sensirion's embedded-i2c-sht4x driver (src/sensirion, BSD-3-Clause, unchanged copy);
// its heater and lower-precision commands stay available as sht4x_* functions after begin().
#pragma once
#include <verino.h>
#include <sensirion_verino.h>

class Sht4x {
 public:
  static constexpr const char* kName = "SHT4x";
  struct Measurement { float temperature_c, humidity_pct; };

  // addr: 0x44 (SHT4x-A), 0x45 (-B) or 0x46 (-C), per part number.
  explicit Sht4x(vr::I2c& bus, uint8_t addr = 0x44) : bus_(bus), addr_(addr) {}
  bool begin();                        // reads the serial number (checks presence and CRC)
  std::optional<Measurement> read();   // high precision; blocks ~10 ms (conversion time)
  uint32_t serial() const { return serial_; }

 private:
  void select();
  vr::I2c& bus_;
  uint8_t addr_;
  uint32_t serial_ = 0;
};
