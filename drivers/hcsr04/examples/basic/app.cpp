// HC-SR04 basic example: distance every 100 ms (the datasheet suggests at least 60 ms between measurements).
#include <verino.h>
#include <hcsr04.h>
#include "pins.h"

Hcsr04 sonar{pins::SONAR_TRIG, pins::SONAR_ECHO};

VR_APP() {
  if (!vr::begin(sonar)) vr::log::error("HC-SR04 missing");
  vr::Every sample{100};
  for (;;) {
    if (!sample) continue;
    if (auto cm = sonar.read_cm()) vr::log::info("%.1f cm", *cm);
    else vr::log::warn("no echo");
  }
}
