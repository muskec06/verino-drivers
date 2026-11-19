#include "mcp23017.h"

// Bank 0 register map (datasheet table 3-5): A and B registers alternate, so one two-byte
// write or read covers both ports while IOCON.SEQOP = 0 (address auto-increment).
static constexpr uint8_t kIodir = 0x00, kGppu = 0x0C, kGpio = 0x12, kOlat = 0x14, kIocon = 0x0A;

bool Mcp23017::write_pair(uint8_t reg, uint16_t v) {
  const uint8_t b[3] = {reg, uint8_t(v), uint8_t(v >> 8)};   // A first, then B
  return dev_.write(b, 3) == vr::Err::Ok;
}

// IOCON (3.5.6): 00h = BANK 0, sequential operation, active-low interrupt outputs.
bool Mcp23017::begin() {
  if (dev_.write_reg(kIocon, 0x00) != vr::Err::Ok) return false;
  dir_ = 0xFFFF; pullup_ = 0; latch_ = 0;
  return write_pair(kIodir, dir_) && write_pair(kGppu, pullup_) && write_pair(kOlat, latch_);
}

bool Mcp23017::mode(uint8_t pin, Mode m) {
  if (pin > 15) return false;
  uint16_t bit = uint16_t(1u << pin);
  uint16_t dir = m == Mode::Output ? uint16_t(dir_ & ~bit) : uint16_t(dir_ | bit);
  uint16_t pu = m == Mode::InputPullup ? uint16_t(pullup_ | bit) : uint16_t(pullup_ & ~bit);
  if (pu != pullup_ && !write_pair(kGppu, pu)) return false;
  pullup_ = pu;
  if (dir != dir_ && !write_pair(kIodir, dir)) return false;
  dir_ = dir;
  return true;
}

bool Mcp23017::write(uint8_t pin, bool level) {
  if (pin > 15) return false;
  uint16_t bit = uint16_t(1u << pin);
  return write_port(level ? uint16_t(latch_ | bit) : uint16_t(latch_ & ~bit));
}

bool Mcp23017::write_port(uint16_t value) {
  if (!write_pair(kOlat, value)) return false;
  latch_ = value;
  return true;
}

std::optional<uint16_t> Mcp23017::read_port() {
  uint8_t b[2];
  if (dev_.read_reg(kGpio, b, 2) != vr::Err::Ok) return std::nullopt;
  return uint16_t(b[1] << 8 | b[0]);
}

std::optional<bool> Mcp23017::read(uint8_t pin) {
  if (pin > 15) return std::nullopt;
  auto v = read_port();
  if (!v) return std::nullopt;
  return bool(*v >> pin & 1);
}
