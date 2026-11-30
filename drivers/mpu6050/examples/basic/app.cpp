// MPU-6050 basic example: acceleration, angular rate and temperature twice a second.
#include <verino.h>
#include <mpu6050.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Mpu6050 imu{i2c, 0x68};

VR_APP() {
  if (!vr::begin(imu)) vr::log::fatal("drivers missing");
  vr::Every sample{500};
  for (;;) {
    if (!sample) continue;
    if (auto m = imu.read())
      vr::log::info("a %.0f %.0f %.0f mg  g %.1f %.1f %.1f dps  %.1f C", m->ax_mg, m->ay_mg, m->az_mg,
                    m->gx_mdps / 1000, m->gy_mdps / 1000, m->gz_mdps / 1000, m->temperature_c);
  }
}
