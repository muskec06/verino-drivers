#include "tca9548a.h"

// The control register has no register address: one data byte after the address byte writes it, one byte
// read returns it (datasheet 8.6).
bool Tca9548a::begin() { return set_channels(0x00); }

bool Tca9548a::select(uint8_t channel) {
  if (channel > 7) return false;
  return set_channels(uint8_t(1u << channel));
}

bool Tca9548a::set_channels(uint8_t mask) { return dev_.write(&mask, 1) == vr::Err::Ok; }

std::optional<uint8_t> Tca9548a::read() {
  uint8_t v = 0;
  if (dev_.read(&v, 1) != vr::Err::Ok) return std::nullopt;
  return v;
}
