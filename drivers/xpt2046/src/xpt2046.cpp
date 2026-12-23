#include "xpt2046.h"

namespace {
// Control byte (tables 6 to 8): S, A2..A0, MODE 0 = 12 bits, SER/DFR 0 = differential, PD1 PD0. PD0 = 1 keeps the plates
// driven between conversions; the last one of a run has PD = 00, which turns PENIRQ on again.
constexpr uint8_t kX = 0xD1, kY = 0x91, kZ1 = 0xB1, kZ2 = 0xC1, kLast = 0xFE;
constexpr uint8_t kSamples = 5, kMax = 2 + 2 * (1 + kSamples) + 1;
constexpr uint16_t kMinZ1 = 20;           // counts: nothing touches below it
constexpr float kPlateOhm = 400, kMaxOhm = 5000;

uint16_t middle(uint16_t* v) {            // of 5: the mean of the 3 in the middle
  for (uint8_t i = 1; i < kSamples; ++i)
    for (uint8_t j = i; j && v[j] < v[j - 1]; --j) {
      const uint16_t t = v[j];
      v[j] = v[j - 1];
      v[j - 1] = t;
    }
  return uint16_t((v[1] + v[2] + v[3] + 1) / 3);
}
int16_t rounded(float f) {
  if (f > 32767) return 32767;
  if (f < -32768) return -32768;
  return int16_t(f < 0 ? f - 0.5f : f + 0.5f);
}
}  // namespace

// 16 clocks per conversion: each control byte goes out while the last bits of the one before come in (figure 14).
bool Xpt2046::convert(const uint8_t* control, uint16_t* value, uint8_t n) {
  uint8_t tx[2 * kMax + 1] = {}, rx[2 * kMax + 1] = {};
  for (uint8_t i = 0; i < n; ++i) tx[2 * i] = control[i];
  if (dev_.exchange(tx, rx, 2u * n + 1) != vr::Err::Ok) return false;
  for (uint8_t i = 0; i < n; ++i) {
    const uint8_t hi = rx[2 * i + 1], lo = rx[2 * i + 2];
    if (hi & 0x80 || lo & 0x07) return false;   // the clock before the 12 bits and the 3 after them read 0
    value[i] = uint16_t((hi << 8 | lo) >> 3);
  }
  return true;
}

bool Xpt2046::begin() {
  // Z2 is the upper plate's end when nothing touches, and never 0 when something does: a dead bus shows.
  const uint8_t control = kZ2 & kLast;
  uint16_t z2 = 0;
  return convert(&control, &z2, 1) && z2 != 0;
}

bool Xpt2046::pressed() { return penirq_ ? !penirq_->read() : read().has_value(); }

std::optional<Xpt2046::Touch> Xpt2046::read() {
  uint8_t control[kMax];
  uint16_t v[kMax];
  control[0] = kZ1;
  control[1] = kZ2;
  for (uint8_t i = 0; i <= kSamples; ++i) {
    control[2 + i] = kX;
    control[3 + kSamples + i] = kY;
  }
  control[kMax - 1] = kZ1 & kLast;
  if (!convert(control, v, kMax)) return std::nullopt;
  if (v[0] < kMinZ1 || v[kMax - 1] < kMinZ1) return std::nullopt;
  const Raw raw{middle(v + 3), middle(v + 4 + kSamples)};
  // Equation (3): R = R_xplate * X / 4096 * (Z2 / Z1 - 1)
  const float ohm = v[1] > v[0] ? kPlateOhm * raw.x / 4096 * (float(v[1]) / v[0] - 1) : 0;
  if (ohm > kMaxOhm) return std::nullopt;
  const Point p = cal_.map(raw);
  return Touch{p.x, p.y, raw, uint16_t(ohm + 0.5f)};
}

Xpt2046::Point Xpt2046::Calibration::map(Raw r) const {
  return {rounded(ax * r.x + bx * r.y + cx), rounded(ay * r.x + by * r.y + cy)};
}

std::optional<Xpt2046::Calibration> Xpt2046::Calibration::from(const Raw (&r)[3], const Point (&s)[3]) {
  // Differences to the third point leave two equations per screen axis.
  const int32_t x0 = r[0].x - r[2].x, y0 = r[0].y - r[2].y, x1 = r[1].x - r[2].x, y1 = r[1].y - r[2].y;
  const int32_t det = x0 * y1 - x1 * y0;
  if (det > -10000 && det < 10000) return std::nullopt;   // on one line, or all in one place
  const auto axis = [&](int32_t s0, int32_t s1, int32_t s2, float& a, float& b, float& c) {
    a = float((s0 - s2) * y1 - (s1 - s2) * y0) / det;
    b = float(x0 * (s1 - s2) - x1 * (s0 - s2)) / det;
    c = s2 - a * r[2].x - b * r[2].y;
  };
  Calibration k;
  axis(s[0].x, s[1].x, s[2].x, k.ax, k.bx, k.cx);
  axis(s[0].y, s[1].y, s[2].y, k.ay, k.by, k.cy);
  return k;
}
