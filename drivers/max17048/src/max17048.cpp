#include "max17048.h"

// Registers (data sheet table 2), 16 bits, MSB first: VCELL 78.125 uV per cell, SOC 1/256 %, VERSION 001xh, CONFIG (D5 ALRT, D4:0 = 32 - alert %),
// CRATE 0.208 %/h, STATUS (D12 charge low, D8 set at power-up).
static constexpr uint8_t kVcell = 0x02, kVersion = 0x08, kConfig = 0x0C, kCrate = 0x16, kStatus = 0x1A;
static constexpr uint16_t kAlert = 0x0020, kLow = 0x1000, kStarted = 0x0100;
static constexpr uint32_t kFirstMs = 1100;   // the first state of charge comes about 1 s after power-up

bool Max17048::get(uint8_t reg, uint16_t& v) {
  uint8_t b[2];
  if (dev_.read_reg(reg, b, 2) != vr::Err::Ok) return false;
  v = uint16_t(b[0] << 8 | b[1]);
  return true;
}

bool Max17048::put(uint8_t reg, uint16_t v) {
  const uint8_t b[3] = {reg, uint8_t(v >> 8), uint8_t(v)};
  return dev_.write(b, 3) == vr::Err::Ok;
}

// The part keeps its own power: only when it lost that (its "started" bit is set) does it need the settings again.
bool Max17048::settings() {
  uint16_t s = 0;
  if (!get(kStatus, s)) return false;
  if (!(s & kStarted)) return true;
  uint16_t c = 0;
  if (!get(kConfig, c) || !put(kConfig, uint16_t((c & ~0x001F) | (32 - low_pct_))) || !put(kStatus, uint16_t(s & ~kStarted))) return false;
  reset_ms_ = vr::millis();
  return fresh_ = true;
}

bool Max17048::begin() {
  uint16_t v = 0;
  return get(kVersion, v) && (v & 0xFFF0) == 0x0010 && settings();
}

bool Max17048::ready() {
  if (!settings()) return false;
  if (fresh_ && vr::millis() - reset_ms_ > kFirstMs) fresh_ = false;
  return !fresh_;
}

std::optional<Max17048::Measurement> Max17048::read() {
  if (!ready()) return std::nullopt;
  uint8_t b[4];   // VCELL and SOC
  uint16_t rate = 0;
  if (dev_.read_reg(kVcell, b, 4) != vr::Err::Ok || !get(kCrate, rate)) return std::nullopt;
  return Measurement{float(b[0] << 8 | b[1]) * 78.125e-6f * float(cells_), float(b[2] << 8 | b[3]) / 256.0f, float(int16_t(rate)) * 0.208f};
}

bool Max17048::set_low_alert(uint8_t pct) {
  uint16_t c = 0;
  if (pct < 1 || pct > 32) return false;
  low_pct_ = pct;
  return get(kConfig, c) && put(kConfig, uint16_t((c & ~0x001F) | (32 - pct)));
}

std::optional<bool> Max17048::low_battery() {
  uint16_t s = 0;
  return get(kStatus, s) ? std::optional<bool>((s & kLow) != 0) : std::nullopt;
}

bool Max17048::clear_alert() {
  uint16_t s = 0, c = 0;
  return get(kStatus, s) && put(kStatus, uint16_t(s & 0x4100)) && get(kConfig, c) && put(kConfig, uint16_t(c & ~kAlert));
}
