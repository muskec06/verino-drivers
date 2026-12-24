// PCA9555 / TCA9555 basic example: P00 follows the button on P17 (button to GND, the chip's pull-up).
#include <verino.h>
#include <pca9555.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Pca9555 io{i2c, 0x20};

VR_APP() {
  if (!vr::begin(io)) vr::log::error("PCA9555 missing");
  io.mode(0, Pca9555::Mode::Output);
  vr::Every poll{20};
  for (;;) {
    if (!poll) continue;
    if (auto up = io.read(15)) io.write(0, !*up);   // P17 low while pressed -> P00 high
  }
}
