// BH1750 ambient light sensor on I2C for Verino, written from the ROHM datasheet
// (BH1750FVI, rev. D): continuous high-resolution mode, 1 lx resolution, 120 ms per sample.
#pragma once
#include <verino.h>

class Bh1750 {
 public:
  static constexpr const char* kName = "BH1750";
  // addr: 0x23 with ADDR to GND, 0x5C with ADDR to VCC.
  explicit Bh1750(vr::I2c& bus, uint8_t addr = 0x23) : dev_(bus, addr) {}
  bool begin();                  // power on, continuous high-resolution mode
  bool ready();                  // the first sample is done (180 ms after begin, worst case)
  std::optional<float> read();   // illuminance in lux, the latest sample; waits for the first one after begin()

 private:
  vr::I2cDevice dev_;
  uint32_t started_ms_ = 0;
  bool lost_ = false;   // a read failed: the sensor may have lost its power
};
