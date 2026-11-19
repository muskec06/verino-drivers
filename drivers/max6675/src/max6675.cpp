#include "max6675.h"

// Output (datasheet figure 1b): D15 dummy (0), D14..D3 12-bit temperature, 0.25 C/LSB,
// D2 thermocouple input open, D1 device ID (0), D0 three-state.
static bool frame(vr::SpiDevice& dev, uint16_t& w) {
  uint8_t b[2];
  if (dev.read(b, 2) != vr::Err::Ok) return false;
  w = uint16_t(b[0] << 8 | b[1]);
  return w != 0xFFFF && !(w & 0x8002);   // dummy and ID bits must read 0
}

bool Max6675::begin() {
  uint16_t w = 0;
  return frame(dev_, w) && w != 0;
}

std::optional<float> Max6675::read() {
  uint16_t w = 0;
  if (!frame(dev_, w) || (w & 0x0004)) return std::nullopt;
  return float(w >> 3) * 0.25f;
}
