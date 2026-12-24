// ADS1115 basic example: all four inputs once a second, +-4.096 V range.
#include <verino.h>
#include <ads1115.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Ads1115 adc{i2c, 0x48, Ads1115::Range::mv4096};

VR_APP() {
  if (!vr::begin(adc)) vr::log::error("ADS1115 missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    for (uint8_t ch = 0; ch < 4; ++ch)
      if (auto mv = adc.read_mv(ch)) vr::log::info("AIN%u %.2f mV", unsigned(ch), *mv);
  }
}
