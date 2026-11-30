// HC-SR04 ultrasonic distance sensor for Verino, written from the Elecfreaks HC-SR04 datasheet.
// The module runs on 5 V and its echo output is 5 V: on a 3.3 V MCU put a divider (or level shifter) on echo.
#pragma once
#include <verino.h>

class Hcsr04 {
 public:
  static constexpr const char* kName = "HC-SR04";
  Hcsr04(vr::PinId trig, vr::PinId echo) : trig_(trig, vr::Output), echo_(echo, vr::Input) {}
  bool begin();                       // one measurement must come back
  std::optional<float> read_cm();     // 10 us trigger, echo width x 340 m/s / 2; nullopt when no echo (out of range)

 private:
  vr::Pin trig_, echo_;
};
