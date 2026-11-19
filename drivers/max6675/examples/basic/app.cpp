// MAX6675 basic example: thermocouple temperature once a second (a conversion takes 220 ms).
#include <verino.h>
#include <max6675.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Max6675 tc{spi, pins::SPI_CS};

VR_APP() {
  if (!vr::begin(tc)) vr::log::fatal("drivers missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    if (auto c = tc.read()) vr::log::info("%.2f C", *c);
    else vr::log::error("thermocouple open or no MAX6675");
  }
}
