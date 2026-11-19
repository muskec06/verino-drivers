// DS3231 real-time clock with temperature-compensated crystal on I2C for Verino, written from the
// Analog Devices / Maxim datasheet (DS3231 rev. 10). 24-hour mode, years 2000..2199.
#pragma once
#include <verino.h>

class Ds3231 {
 public:
  static constexpr const char* kName = "DS3231";
  struct DateTime { uint16_t year; uint8_t month, day, hour, minute, second, weekday; };   // weekday 1..7, user-defined

  explicit Ds3231(vr::I2c& bus) : dev_(bus, 0x68) {}
  bool begin();                       // reads the status register
  bool lost_power() const { return lost_power_; }   // the oscillator stopped since the time was last set
  std::optional<DateTime> now();
  bool set(const DateTime& t);        // also clears the oscillator-stop flag
  std::optional<float> temperature_c();   // 0.25 C steps, updated every 64 s

 private:
  vr::I2cDevice dev_;
  bool lost_power_ = false;
};
