// DHT22 basic example: temperature and humidity every two seconds (the sensor's own sampling period).
#include <verino.h>
#include <dht.h>
#include "pins.h"

Dht dht{pins::DHT_DATA, Dht::Type::dht22};

VR_APP() {
  if (!vr::begin(dht)) vr::log::fatal("drivers missing");
  vr::Every sample{2000};
  for (;;) {
    if (!sample) continue;
    if (auto m = dht.read()) vr::log::info("%.1f C  %.1f %%RH", m->temperature_c, m->humidity_pct);
    else vr::log::warn("DHT: no answer or bad checksum");
  }
}
