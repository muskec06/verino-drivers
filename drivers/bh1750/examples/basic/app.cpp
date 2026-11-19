// BH1750 basic example: illuminance once a second.
#include <verino.h>
#include <bh1750.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Bh1750 light{i2c, 0x23};

VR_APP() {
  if (!vr::begin(light)) vr::log::fatal("drivers missing");
  vr::Every sample{1000};
  for (;;) {
    if (sample && light.ready())
      if (auto lux = light.read()) vr::log::info("%.1f lx", *lux);
  }
}
