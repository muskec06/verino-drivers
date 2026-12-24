// ST VL53L0X time-of-flight distance sensor on I2C for Verino.
// Wraps Pololu vl53l0x-arduino (src/pololu, MIT + ST BSD-3-Clause, unchanged copy) through the
// Verino Arduino layer: the project sets `custom_verino_arduino = yes` and the app makes `Wire`
// its bus with VR_ARDUINO_WIRE(i2c). The Pololu API (setMeasurementTimingBudget, startContinuous,
// ...) stays available through sensor().
#pragma once
#include <verino.h>
#include "pololu/VL53L0X.h"

class Vl53l0x {
 public:
  static constexpr const char* kName = "VL53L0X";
  struct Measurement { uint16_t distance_mm; };

  explicit Vl53l0x(TwoWire& wire, uint16_t timeout_ms = 500) : timeout_ms_(timeout_ms) {
    dev_.setBus(&wire);
  }
  bool begin();                        // checks the model id, loads ST's tuning, calibrates (2V8 I/O)
  std::optional<Measurement> read();   // one single-shot range; blocks ~33 ms (default budget)
  VL53L0X& sensor() { return dev_; }

 private:
  VL53L0X dev_;
  uint16_t timeout_ms_;
  bool lost_ = false;   // a range failed: the sensor may have lost its power and with it the settings
};
