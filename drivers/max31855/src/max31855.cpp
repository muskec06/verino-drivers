#include "max31855.h"

// Memory map (datasheet table 2): D31..D18 thermocouple temperature, signed, 0.25 C/LSB;
// D16 fault; D15..D4 cold-junction temperature, signed, 0.0625 C/LSB; D2 SCV, D1 SCG, D0 OC.
// D17 and D3 always read 0: a line without a chip that is pulled up, or a disturbed frame, shows there.
static bool plausible(uint32_t w) { return w != 0 && !(w & 0x00020008); }

static bool frame(vr::SpiDevice& dev, uint32_t& w) {
  uint8_t b[4];
  if (dev.read(b, 4) != vr::Err::Ok) return false;
  w = uint32_t(b[0]) << 24 | uint32_t(b[1]) << 16 | uint32_t(b[2]) << 8 | b[3];
  return true;
}

bool Max31855::begin() {
  uint32_t w = 0;
  return frame(dev_, w) && plausible(w);
}

std::optional<Max31855::Measurement> Max31855::read() {
  uint32_t w = 0;
  if (!frame(dev_, w) || !plausible(w)) return std::nullopt;
  int32_t tc = int32_t(w) >> 18;                        // arithmetic shift keeps the sign
  int32_t cj = int32_t(w << 16) >> 20;
  Fault f = (w & 0x00010000) ? Fault(w & 0x07) : Fault::None;
  return Measurement{float(tc) * 0.25f, float(cj) * 0.0625f, f};
}
