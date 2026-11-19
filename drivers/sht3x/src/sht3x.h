// SHT30/31/35 temperature and humidity sensor on I2C for Verino, written from the Sensirion
// datasheet (SHT3x-DIS v7): single shot, high repeatability, no clock stretching.
#pragma once
#include <verino.h>

class Sht3x {
 public:
  static constexpr const char* kName = "SHT3x";
  struct Measurement { float temperature_c, humidity_pct; };
  // addr: 0x44 (ADDR to GND) or 0x45 (ADDR to VDD).
  explicit Sht3x(vr::I2c& bus, uint8_t addr = 0x44) : dev_(bus, addr) {}
  bool begin();                        // reads the status register (presence and CRC)
  std::optional<Measurement> read();   // blocks ~16 ms (conversion)
 private:
  vr::I2cDevice dev_;
};
