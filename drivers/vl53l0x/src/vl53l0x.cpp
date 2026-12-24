#include "vl53l0x.h"

bool Vl53l0x::begin() {
  dev_.setTimeout(timeout_ms_);
  if (!dev_.init(true)) {
    vr::log::error("VL53L0X: init failed (no device at 0x29 or wrong model id)");
    return false;
  }
  lost_ = false;
  return true;
}

std::optional<Vl53l0x::Measurement> Vl53l0x::read() {
  if (lost_ && !begin()) return std::nullopt;
  const uint16_t mm = dev_.readRangeSingleMillimeters();   // ends with a write: last_status is its acknowledge
  if (dev_.timeoutOccurred() || dev_.last_status != 0) {
    lost_ = true;
    return std::nullopt;
  }
  return Measurement{mm};
}
