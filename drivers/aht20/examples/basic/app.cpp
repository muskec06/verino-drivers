// AHT20 basic example: temperature and humidity every two seconds.
#include <verino.h>
#include <aht20.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Aht20 aht{i2c};

VR_APP() {
  if (!vr::begin(aht)) vr::log::fatal("drivers missing");
  vr::Every sample{2000};
  for (;;) {
    if (!sample) continue;
    if (auto m = aht.read()) vr::log::info("%.2f C  %.1f %%", m->temperature_c, m->humidity_pct);
    else vr::log::error("AHT20 read failed");
  }
}
