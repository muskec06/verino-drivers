#include "pca9555.h"

// Command bytes (data sheet table 4): 0/1 input port 0/1, 2/3 output, 4/5 polarity inversion, 6/7
// configuration (1 = input). After one register the next byte goes to the other of its pair.
static constexpr uint8_t kInput = 0, kOutput = 2, kPolarity = 4, kConfig = 6;

bool Pca9555::write_pair(uint8_t cmd, uint16_t v) {
  const uint8_t b[3] = {cmd, uint8_t(v), uint8_t(v >> 8)};   // port 0 first, then port 1
  return dev_.write(b, 3) == vr::Err::Ok;
}

bool Pca9555::begin() {
  dir_ = 0xFFFF; latch_ = 0;
  return write_pair(kOutput, latch_) && write_pair(kPolarity, 0) && write_pair(kConfig, dir_);
}

bool Pca9555::mode(uint8_t pin, Mode m) {
  if (pin > 15) return false;
  const uint16_t bit = uint16_t(1u << pin);
  const uint16_t dir = m == Mode::Output ? uint16_t(dir_ & ~bit) : uint16_t(dir_ | bit);
  if (dir != dir_ && !write_pair(kConfig, dir)) return false;
  dir_ = dir;
  return true;
}

bool Pca9555::write(uint8_t pin, bool level) {
  if (pin > 15) return false;
  const uint16_t bit = uint16_t(1u << pin);
  return write_port(level ? uint16_t(latch_ | bit) : uint16_t(latch_ & ~bit));
}

bool Pca9555::write_port(uint16_t value) {
  if (!write_pair(kOutput, value)) return false;
  latch_ = value;
  return true;
}

std::optional<uint16_t> Pca9555::read_port() {
  uint8_t b[2];
  if (dev_.read_reg(kInput, b, 2) != vr::Err::Ok) return std::nullopt;
  return uint16_t(b[1] << 8 | b[0]);
}

std::optional<bool> Pca9555::read(uint8_t pin) {
  if (pin > 15) return std::nullopt;
  auto v = read_port();
  if (!v) return std::nullopt;
  return bool(*v >> pin & 1);
}
