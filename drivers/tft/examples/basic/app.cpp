// TFT basic example: colour bars, then a square that moves once a second.
#include <verino.h>
#include <tft.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Tft tft{spi, pins::TFT_CS, pins::TFT_DC, Tft::Model::st7789_240x240};

VR_APP() {
  if (!vr::begin(tft)) vr::log::fatal("drivers missing");
  const uint16_t bars[3] = {Tft::rgb565(255, 0, 0), Tft::rgb565(0, 255, 0), Tft::rgb565(0, 0, 255)};
  for (int i = 0; i < 3; ++i) tft.fill_rect(uint16_t(i * 80), 200, 80, 40, bars[i]);
  vr::Every tick{1000};
  for (uint16_t x = 0;; ) {
    if (!tick) continue;
    tft.fill_rect(x, 60, 40, 40, 0);
    x = uint16_t((x + 40) % 200);
    tft.fill_rect(x, 60, 40, 40, Tft::rgb565(255, 255, 0));
  }
}
