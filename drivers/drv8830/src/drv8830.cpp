#include "drv8830.h"

// Registers (table 6): 00h CONTROL = VSET[5:0] IN2 IN1, 01h FAULT = CLEAR - - ILIMIT OTS UVLO OCP FAULT.
// Output voltage: 4 x 1.285 V x VSET / 64 (table 1; the formula under it adds 1 to VSET and does not match the table).
namespace {
constexpr uint8_t kControl = 0x00, kFault = 0x01, kClear = 0x80;
constexpr uint8_t kForward = 1, kReverse = 2;
}  // namespace

bool Drv8830::control(uint8_t v) {
  const uint8_t b[2] = {kControl, v};
  return dev_.write(b, 2) == vr::Err::Ok;
}

bool Drv8830::begin() {
  uint8_t v = 0xFF;
  return coast() && clear_faults() && dev_.write_read(&kControl, 1, &v, 1) == vr::Err::Ok && v == 0;
}

bool Drv8830::drive_mv(int mv) {
  if (mv == 0) return coast();
  int32_t size = mv < 0 ? -int32_t(mv > -10000 ? mv : -10000) : mv;
  if (size < kMinMv) return false;
  if (size > kMaxMv) size = kMaxMv;
  const int32_t vset = (size * 64 + 2570) / 5140;
  return control(uint8_t(vset << 2 | (mv < 0 ? kReverse : kForward)));
}

std::optional<Drv8830::Faults> Drv8830::faults() {
  uint8_t f = 0;
  if (dev_.write_read(&kFault, 1, &f, 1) != vr::Err::Ok) return std::nullopt;
  return Faults{(f & 0x10) != 0, (f & 0x02) != 0, (f & 0x08) != 0, (f & 0x04) != 0};
}

bool Drv8830::clear_faults() {
  const uint8_t b[2] = {kFault, kClear};
  return dev_.write(b, 2) == vr::Err::Ok;
}
