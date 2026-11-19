// AHT20 temperature and humidity sensor on I2C for Verino, written from the Aosong datasheet
// (AHT20 V1.0): trigger, wait 80 ms, read 20-bit values with CRC.
#pragma once
#include <verino.h>

class Aht20 {
 public:
  static constexpr const char* kName = "AHT20";
  struct Measurement { float temperature_c, humidity_pct; };

  explicit Aht20(vr::I2c& bus) : dev_(bus, 0x38) {}
  bool begin();                        // status check; calibrates once when the sensor asks for it
  std::optional<Measurement> read();   // blocks ~80 ms (conversion)

 private:
  std::optional<uint8_t> status();
  vr::I2cDevice dev_;
};
