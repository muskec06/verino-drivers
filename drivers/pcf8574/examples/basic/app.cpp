// PCF8574 basic example: P0 follows the button on P7 (button to GND).
#include <verino.h>
#include <pcf8574.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Pcf8574 io{i2c, 0x20};

VR_APP() {
  if (!vr::begin(io)) vr::log::error("PCF8574 missing");
  vr::Every poll{20};
  for (;;) {
    if (!poll) continue;
    if (auto pressed = io.read(7)) io.write(0, !*pressed);   // P7 low while pressed -> P0 high
  }
}
