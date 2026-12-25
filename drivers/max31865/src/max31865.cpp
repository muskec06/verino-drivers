#include "max31865.h"

#include <math.h>

// Registers (data sheet tables 1, 2, 4, 6 and 7): 00h configuration (D7 bias, D6 automatic, D4 3-wire, D1 clear the faults, D0 50 Hz),
// 01h/02h ratio in 15 bits and D0 = fault, 03h/04h high and 05h/06h low threshold, 07h faults (D7 high, D6 low, D2 voltage).
// Bit 7 of the address means write. The thresholds stay at FFFFh and 0000h: an open element reads full scale, a short 0.
static constexpr uint8_t kConfig = 0x00, kWrite = 0x80, kBias = 0x80, kClear = 0x02;
static constexpr uint32_t kFirstMs = 67;   // the first conversion takes 66 ms at most (50 Hz)

bool Max31865::begin() {
  running_ = false;
  // Bias first: it needs 10 ms, and a conversion that starts earlier reads too low.
  const uint8_t bias[2] = {kWrite | kConfig, uint8_t((config_ & 0x11) | kBias | kClear)}, run[2] = {kWrite | kConfig, config_};
  if (dev_.write(bias, 2) != vr::Err::Ok) return false;
  vr::delay_ms(11);
  if (dev_.write(run, 2) != vr::Err::Ok) return false;
  uint8_t a = kConfig, back = 0;
  if (dev_.write_read(&a, 1, &back, 1) != vr::Err::Ok || back != config_) return false;
  started_ms_ = vr::millis();
  first_ = false;
  return running_ = true;
}

bool Max31865::ready() const { return running_ && (first_ || vr::millis() - started_ms_ > kFirstMs); }

std::optional<Max31865::Measurement> Max31865::read() {
  if (!running_) {
    begin();
    return std::nullopt;
  }
  while (!ready()) vr::delay_ms(1);
  uint8_t a = kConfig, r[8];
  // Configuration and thresholds with every result: they show a part that is gone, lost its power or was misread.
  if (dev_.write_read(&a, 1, r, 8) != vr::Err::Ok || r[0] != config_ || r[3] != 0xFF || r[4] != 0xFF || r[5] || r[6]) {
    running_ = false;
    return std::nullopt;
  }
  first_ = true;
  Measurement m{0, 0, Fault::None};
  const uint16_t code = uint16_t(r[1] << 8 | r[2]) >> 1;
  if (r[2] & 0x01 || code == 0 || code == 0x7FFF) {   // the ends of the range too: a cleared fault only comes back with the next result
    m.fault = r[7] & 0x04 ? Fault::Voltage : r[7] & 0x80 || code == 0x7FFF ? Fault::Open : Fault::Short;
    const uint8_t clear[2] = {kWrite | kConfig, uint8_t(config_ | kClear)};   // latched until now
    if (dev_.write(clear, 2) != vr::Err::Ok) running_ = false;
    return m;
  }
  m.resistance_ohm = float(code) * rref_ / 32768.0f;
  m.temperature_c = temperature_c(m.resistance_ohm / r0_);
  return m;
}

// Callendar-Van Dusen: R / R0 = 1 + a T + b T^2 + c (T - 100) T^3, c only below 0 C (data sheet page 10).
float Max31865::temperature_c(float ratio) {
  constexpr float a = 3.90830e-3f, b = -5.77500e-7f, c = -4.18301e-12f;
  const float d = ratio - 1.0f;
  float t = 2 * d / (a + sqrtf(a * a + 4 * b * d));   // the quadratic's root, without its cancellation near 0
  if (d < 0)
    for (int i = 0; i < 3; ++i) {   // Newton on the full equation
      const float f = t * (a + t * (b + c * (t - 100) * t)) - d;
      t -= f / (a + t * (2 * b + c * (4 * t - 300) * t));
    }
  return t;
}
