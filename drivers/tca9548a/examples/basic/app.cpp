// TCA9548A basic example: switch through the eight channels and report which one has a part answering at
// 0x44 (an SHT3x, say: two of them at the same address, each on its own channel).
#include <verino.h>
#include <tca9548a.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Tca9548a mux{i2c, 0x70};
vr::I2cDevice probe{i2c, 0x44};

VR_APP() {
  if (!vr::begin(mux)) vr::log::error("TCA9548A missing");
  vr::Every scan{2000};
  for (;;) {
    if (!scan) continue;
    for (uint8_t ch = 0; ch < 8; ++ch) {
      uint8_t b = 0;
      if (mux.select(ch) && probe.read(&b, 1) == vr::Err::Ok) vr::log::info("0x44 on channel %u", unsigned(ch));
    }
    mux.set_channels(0);
  }
}
