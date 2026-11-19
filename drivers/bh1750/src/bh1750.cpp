#include "bh1750.h"

// Instruction set (datasheet p. 5): 01h power on, 10h continuously H-resolution mode.
static constexpr uint8_t kPowerOn = 0x01, kContinuousHigh = 0x10;
static constexpr uint32_t kMaxConversionMs = 180;   // H-resolution, max (p. 2)

bool Bh1750::begin() {
  if (dev_.write(&kPowerOn, 1) != vr::Err::Ok || dev_.write(&kContinuousHigh, 1) != vr::Err::Ok) return false;
  started_ms_ = vr::millis();
  return true;
}

bool Bh1750::ready() { return vr::millis() - started_ms_ >= kMaxConversionMs; }

// Two bytes, high byte first; lux = count / 1.2 with the default measurement time (p. 7).
std::optional<float> Bh1750::read() {
  uint8_t b[2];
  if (dev_.read(b, 2) != vr::Err::Ok) return std::nullopt;
  return float(uint16_t(b[0] << 8 | b[1])) / 1.2f;
}
