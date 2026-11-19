// LSM6DSO basic example: acceleration and angular rate ten times a second.
#include <verino.h>
#include <lsm6dso.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Lsm6dso imu{i2c, 0x6A};

VR_APP() {
  if (!vr::begin(imu)) vr::log::fatal("drivers missing");
  vr::Every tick{100};
  for (;;) {
    if (tick && imu.ready())
      if (auto m = imu.read())
        vr::log::info("a %.0f %.0f %.0f mg  g %.0f %.0f %.0f mdps", m->ax_mg, m->ay_mg, m->az_mg, m->gx_mdps, m->gy_mdps, m->gz_mdps);
  }
}
