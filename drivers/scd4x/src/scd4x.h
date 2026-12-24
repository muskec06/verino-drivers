// SCD40/SCD41 CO2, temperature and humidity sensor on I2C for Verino.
// Wraps Sensirion's embedded-i2c-scd4x driver (src/sensirion, BSD-3-Clause, unchanged copy) in
// periodic mode (one sample every 5 s). Calibration, altitude, pressure compensation and the
// SCD41 single-shot mode stay available as scd4x_* functions after begin().
#pragma once
#include <verino.h>
#include <sensirion_verino.h>

class Scd4x {
 public:
  static constexpr const char* kName = "SCD4x";
  struct Measurement { uint16_t co2_ppm; float temperature_c, humidity_pct; };

  explicit Scd4x(vr::I2c& bus, uint8_t addr = 0x62) : bus_(bus), addr_(addr) {}
  bool begin();                        // stops a running measurement (500 ms), checks the serial, starts periodic mode
  bool ready();                        // a new sample is waiting (every 5 s)
  std::optional<Measurement> read();   // the waiting sample (~1 ms)

 private:
  void select();
  vr::I2c& bus_;
  uint8_t addr_;
  bool lost_ = false;   // an access failed: after a loss of power the sensor waits for a start
};
