#include "pcf8574.h"

// Write: one data byte after the address sets the eight outputs (datasheet 8.1).
// Read: one byte returns the pin levels (8.2).
bool Pcf8574::begin() {
  dev_.limit(vr::khz(100));   // data sheet: fSCL
  return write(uint8_t(0xFF));
}

bool Pcf8574::write(uint8_t value) {
  out_ = value;   // kept even when nobody answers: read() writes it to a chip that is back and woke up with every pin high
  lost_ = dev_.write(&value, 1) != vr::Err::Ok;
  return !lost_;
}

bool Pcf8574::write(uint8_t pin, bool level) {
  if (pin > 7) return false;
  uint8_t v = level ? uint8_t(out_ | 1u << pin) : uint8_t(out_ & ~(1u << pin));
  return write(v);
}

std::optional<uint8_t> Pcf8574::read() {
  uint8_t v = 0;
  if (lost_ && !write(out_)) return std::nullopt;
  lost_ = dev_.read(&v, 1) != vr::Err::Ok;
  if (lost_) return std::nullopt;
  return v;
}

std::optional<bool> Pcf8574::read(uint8_t pin) {
  if (pin > 7) return std::nullopt;
  auto v = read();
  if (!v) return std::nullopt;
  return bool(*v >> pin & 1);
}
