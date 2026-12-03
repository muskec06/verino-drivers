// HX711 basic example: a 5 kg load cell of 1.0 mV/V on channel A, the weight at every conversion (10 a second
// with RATE low). grams = mV/V / rated mV/V x capacity; a real scale also subtracts an unloaded reading (tare).
#include <verino.h>
#include <hx711.h>
#include "pins.h"

Hx711 scale{pins::SCALE_SCK, pins::SCALE_DOUT};
constexpr float kRatedMvV = 1.0f, kCapacityG = 5000.0f;

VR_APP() {
  if (!vr::begin(scale)) vr::log::fatal("drivers missing");
  for (;;) {
    if (auto raw = scale.read()) vr::log::info("%.1f g", scale.ratio_mv_v(*raw) / kRatedMvV * kCapacityG);
    else vr::log::warn("no conversion");
  }
}
