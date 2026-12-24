// LIS2DW12 basic example: print the acceleration ten times a second.
#include <verino.h>
#include <lis2dw12.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Lis2dw12 accel{i2c, 0x19, Lis2dw12::Range::g2, 100};

VR_APP() {
  if (!vr::begin(accel)) vr::log::error("LIS2DW12 missing");
  vr::Every tick{100};
  for (;;) {
    if (tick && accel.ready())
      if (auto a = accel.read()) vr::log::info("x %.0f  y %.0f  z %.0f mg", a->x_mg, a->y_mg, a->z_mg);
  }
}
