#include "vl53l0x.h"

bool Vl53l0x::begin() {
  dev_.setTimeout(timeout_ms_);
  if (!dev_.init(true)) {
    vr::log::error("VL53L0X: init failed (no device at 0x29 or wrong model id)");
    return false;
  }
  return true;
}

std::optional<Vl53l0x::Measurement> Vl53l0x::read() {
  const uint16_t mm = dev_.readRangeSingleMillimeters();
  if (dev_.timeoutOccurred()) return std::nullopt;
  return Measurement{mm};
}
