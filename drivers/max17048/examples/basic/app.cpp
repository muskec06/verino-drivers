// MAX17048 basic example: voltage, charge and rate of the battery every 5 seconds, a warning below 10 %.
#include <verino.h>
#include <max17048.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Max17048 gauge{i2c};

VR_APP() {
  if (!vr::begin(gauge) || !gauge.set_low_alert(10)) vr::log::error("MAX17048 missing");
  vr::Every sample{5000};
  for (;;) {
    if (!sample) continue;
    if (auto m = gauge.read()) vr::log::info("%.3f V  %.1f %%  %.1f %%/h", m->voltage_v, m->charge_pct, m->rate_pct_h);
    if (gauge.low_battery().value_or(false)) vr::log::warn("battery low");
  }
}
