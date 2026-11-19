// SHT3x basic example: temperature and humidity every two seconds.
#include <verino.h>
#include <sht3x.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Sht3x sht{i2c, 0x44};

VR_APP() {
  if (!vr::begin(sht)) vr::log::fatal("drivers missing");
  vr::log::info("SHT3x ready");
  vr::Every sample{2000};
  for (;;) {
    if (!sample) continue;
    if (auto m = sht.read()) vr::log::info("%.2f C  %.1f %%", m->temperature_c, m->humidity_pct);
    else vr::log::error("SHT3x read failed");
  }
}
