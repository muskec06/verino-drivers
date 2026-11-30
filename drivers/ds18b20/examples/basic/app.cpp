// DS18B20 basic example: temperature once a second (a 12-bit conversion takes up to 750 ms).
#include <verino.h>
#include <ds18b20.h>
#include "pins.h"

Ds18b20 probe{pins::ONEWIRE};

VR_APP() {
  if (!vr::begin(probe)) vr::log::fatal("drivers missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    if (auto m = probe.read()) vr::log::info("%.2f C", m->temperature_c);
    else vr::log::warn("DS18B20: no answer or bad CRC");
  }
}
