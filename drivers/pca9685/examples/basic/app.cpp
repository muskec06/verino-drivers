// PCA9685 basic example: a servo on channel 0 sweeps, an LED on channel 15 at 25 %.
#include <verino.h>
#include <pca9685.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Pca9685 pwm{i2c, 0x40, 50};

VR_APP() {
  if (!vr::begin(pwm)) vr::log::fatal("drivers missing");
  pwm.set_duty_permille(15, 250);
  vr::Every step{20};
  uint16_t us = 1000;
  int16_t dir = 10;
  for (;;) {
    if (!step) continue;
    pwm.set_pulse_us(0, us);
    if (us >= 2000 || us <= 1000) dir = int16_t(-dir);
    us = uint16_t(us + dir);
  }
}
