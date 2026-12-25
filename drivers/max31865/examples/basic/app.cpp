// MAX31865 basic example: temperature of a PT100 once a second (430 ohm reference resistor, 2 wires).
#include <verino.h>
#include <max31865.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Max31865 rtd{spi, pins::SPI_CS};

VR_APP() {
  if (!vr::begin(rtd)) vr::log::error("MAX31865 missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    auto m = rtd.read();
    if (!m) vr::log::error("no MAX31865");
    else if (m->fault != Max31865::Fault::None) vr::log::error("sensor fault %u", unsigned(m->fault));
    else vr::log::info("%.2f C  %.2f ohm", m->temperature_c, m->resistance_ohm);
  }
}
