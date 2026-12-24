// VL53L0X basic example: distance every half second.
// platformio.ini: custom_verino_arduino = yes, lib_compat_mode = off.
#include <verino.h>
#include <vl53l0x.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
VR_ARDUINO_WIRE(i2c);
Vl53l0x tof{Wire};

VR_APP() {
  if (!vr::begin(tof)) vr::log::error("VL53L0X missing");
  for (;;) {
    vr::delay_ms(500);
    if (auto m = tof.read()) vr::log::info("%u mm", unsigned(m->distance_mm));
    else vr::log::error("VL53L0X: no range");
  }
}
