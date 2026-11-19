// INA226 basic example: voltage, current and power once a second (0.1 ohm shunt).
#include <verino.h>
#include <ina226.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Ina226 power{i2c, 0x40, 0.1f};

VR_APP() {
  if (!vr::begin(power)) vr::log::fatal("drivers missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    if (auto m = power.read()) vr::log::info("%.3f V  %.1f mA  %.1f mW", m->bus_v, m->current_ma, m->power_mw);
  }
}
