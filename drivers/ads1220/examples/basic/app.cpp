// ADS1220 basic example: all four inputs against ground once a second (internal 2.048 V reference).
#include <verino.h>
#include <ads1220.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Ads1220 adc{spi, pins::SPI_CS};

VR_APP() {
  if (!vr::begin(adc)) vr::log::error("ADS1220 missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    for (uint8_t ch = 0; ch < 4; ++ch)
      if (auto mv = adc.read_mv(ch)) vr::log::info("AIN%u %.4f mV", unsigned(ch), *mv);
    if (auto t = adc.temperature_c()) vr::log::info("chip %.2f C", *t);
  }
}
