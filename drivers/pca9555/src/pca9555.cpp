#include "pca9555.h"

// Command bytes (data sheet table 4): 0/1 input port 0/1, 2/3 output, 4/5 polarity inversion, 6/7
// configuration (1 = input). After one register the next byte goes to the other of its pair.
static constexpr uint8_t kInput = 0, kOutput = 2, kPolarity = 4, kConfig = 6;

bool Pca9555::put(uint8_t cmd, uint16_t v) {
  const uint8_t b[3] = {cmd, uint8_t(v), uint8_t(v >> 8)};   // port 0 first, then port 1
  lost_ = dev_.write(b, 3) != vr::Err::Ok;
  return !lost_;
}

// What the application asked for is kept even when the chip does not answer now: restore() writes it once the chip is back,
// for a chip that lost its power wakes up with every pin an input.
bool Pca9555::restore() { return put(kOutput, latch_) && put(kPolarity, 0) && put(kConfig, dir_); }

bool Pca9555::begin() {
  dir_ = 0xFFFF; latch_ = 0;
  return restore();
}

bool Pca9555::mode(uint8_t pin, Mode m) {
  if (pin > 15) return false;
  const uint16_t bit = uint16_t(1u << pin);
  const uint16_t dir = m == Mode::Output ? uint16_t(dir_ & ~bit) : uint16_t(dir_ | bit);
  const bool changed = dir != dir_;
  dir_ = dir;
  return lost_ ? restore() : !changed || put(kConfig, dir);
}

bool Pca9555::write(uint8_t pin, bool level) {
  if (pin > 15) return false;
  const uint16_t bit = uint16_t(1u << pin);
  return write_port(level ? uint16_t(latch_ | bit) : uint16_t(latch_ & ~bit));
}

bool Pca9555::write_port(uint16_t value) {
  latch_ = value;
  return lost_ ? restore() : put(kOutput, value);
}

std::optional<uint16_t> Pca9555::read_port() {
  uint8_t b[2];
  if (lost_ && !restore()) return std::nullopt;
  lost_ = dev_.read_reg(kInput, b, 2) != vr::Err::Ok;
  if (lost_) return std::nullopt;
  return uint16_t(b[1] << 8 | b[0]);
}

std::optional<bool> Pca9555::read(uint8_t pin) {
  if (pin > 15) return std::nullopt;
  auto v = read_port();
  if (!v) return std::nullopt;
  return bool(*v >> pin & 1);
}
