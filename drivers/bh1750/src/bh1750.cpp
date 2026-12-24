#include "bh1750.h"

// Instruction set (datasheet p. 5): 01h power on, 10h continuously H-resolution mode.
static constexpr uint8_t kPowerOn = 0x01, kContinuousHigh = 0x10;
static constexpr uint32_t kMaxConversionMs = 180;   // H-resolution, max (p. 2)

bool Bh1750::begin() {
  if (dev_.write(&kPowerOn, 1) != vr::Err::Ok || dev_.write(&kContinuousHigh, 1) != vr::Err::Ok) return false;
  started_ms_ = vr::millis();
  lost_ = false;
  return true;
}

// More than, not equal: started_ms_ may be almost 1 ms old already.
bool Bh1750::ready() { return vr::millis() - started_ms_ > kMaxConversionMs; }

// Before the first sample ends the data register is 0, which looks like darkness: wait for it.
// Two bytes, high byte first; lux = count / 1.2 with the default measurement time (p. 7).
std::optional<float> Bh1750::read() {
  uint8_t b[2];
  if (lost_ && !begin()) return std::nullopt;
  while (!ready()) vr::delay_ms(1);
  if (dev_.read(b, 2) != vr::Err::Ok) {
    lost_ = true;
    return std::nullopt;
  }
  return float(uint16_t(b[0] << 8 | b[1])) / 1.2f;
}
