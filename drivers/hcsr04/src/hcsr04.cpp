#include "hcsr04.h"

// Datasheet: a trigger high for at least 10 us starts a burst of 8 cycles at 40 kHz; echo then stays high for
// the time the sound needs there and back: range = high time x 340 m/s / 2 (58 us per cm), 2-400 cm.
// 400 cm is 23.5 ms of echo; waits are bounded so a missing module or target returns nullopt.
static constexpr uint32_t kTrigUs = 12, kRiseTimeoutUs = 5000, kEchoMaxUs = 26000;
static constexpr float kCmPerUs = 340.0f * 100 / 1e6f / 2;

std::optional<float> Hcsr04::read_cm() {
  trig_.low();
  vr::delay_us(4);
  trig_.high();
  vr::delay_us(kTrigUs);
  trig_.low();
  uint32_t t0 = vr::micros();
  while (!echo_.read()) {
    if (vr::micros() - t0 > kRiseTimeoutUs) return std::nullopt;
  }
  const uint32_t rise = vr::micros();
  while (echo_.read()) {
    if (vr::micros() - rise > kEchoMaxUs) return std::nullopt;
  }
  return float(vr::micros() - rise) * kCmPerUs;
}

bool Hcsr04::begin() {
  if (trig_.begin() != vr::Err::Ok || echo_.begin() != vr::Err::Ok) return false;
  trig_.low();
  return read_cm().has_value();
}
