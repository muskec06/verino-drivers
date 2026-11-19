// SCD4x basic example: CO2, temperature and humidity whenever a sample is ready (every 5 s).
#include <verino.h>
#include <scd4x.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Scd4x co2{i2c};

VR_APP() {
  if (!vr::begin(co2)) vr::log::fatal("drivers missing");
  vr::Every poll{1000};
  for (;;) {
    if (poll && co2.ready())
      if (auto m = co2.read()) vr::log::info("%u ppm  %.1f C  %.0f %%", unsigned(m->co2_ppm), m->temperature_c, m->humidity_pct);
  }
}
