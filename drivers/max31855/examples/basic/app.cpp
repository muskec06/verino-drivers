// MAX31855 basic example: thermocouple and cold-junction temperature once a second.
#include <verino.h>
#include <max31855.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Max31855 tc{spi, pins::SPI_CS};

VR_APP() {
  if (!vr::begin(tc)) vr::log::error("MAX31855 missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    auto m = tc.read();
    if (!m) vr::log::error("MAX31855 read failed");
    else if (m->fault != Max31855::Fault::None) vr::log::error("thermocouple fault %u", unsigned(m->fault));
    else vr::log::info("%.2f C (board %.2f C)", m->thermocouple_c, m->internal_c);
  }
}
