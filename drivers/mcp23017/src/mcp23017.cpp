#include "mcp23017.h"

// Bank 0 register map (datasheet table 3-5): A and B registers alternate, so one two-byte
// write or read covers both ports while IOCON.SEQOP = 0 (address auto-increment).
static constexpr uint8_t kIodir = 0x00, kGpinten = 0x04, kDefval = 0x06, kIntcon = 0x08, kIocon = 0x0A,
                         kGppu = 0x0C, kIntf = 0x0E, kIntcap = 0x10, kGpio = 0x12, kOlat = 0x14;

bool Mcp23017::write_pair(uint8_t reg, uint16_t v) {
  const uint8_t b[3] = {reg, uint8_t(v), uint8_t(v >> 8)};   // A first, then B
  return dev_.write(b, 3) == vr::Err::Ok;
}

// IOCON (3.5.6): 00h = BANK 0, sequential operation, active-low push-pull interrupt outputs;
// no pin interrupts (GPINTEN 0).
bool Mcp23017::begin() {
  if (dev_.write_reg(kIocon, 0x00) != vr::Err::Ok) return false;
  dir_ = 0xFFFF; pullup_ = 0; latch_ = 0; inten_ = 0; defval_ = 0; intcon_ = 0;
  return write_pair(kIodir, dir_) && write_pair(kGppu, pullup_) && write_pair(kOlat, latch_) &&
         write_pair(kGpinten, 0);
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

std::optional<uint16_t> Mcp23017::read_pair(uint8_t reg) {
  uint8_t b[2];
  if (dev_.read_reg(reg, b, 2) != vr::Err::Ok) return std::nullopt;
  return uint16_t(b[1] << 8 | b[0]);
}

std::optional<uint16_t> Mcp23017::read_port() { return read_pair(kGpio); }

// DEFVAL and INTCON before GPINTEN, so the pin is never enabled with the old comparison (3.5.3-3.5.5).
bool Mcp23017::interrupt(uint8_t pin, Irq m) {
  if (pin > 15) return false;
  const uint16_t bit = uint16_t(1u << pin);
  const uint16_t con = m == Irq::WhileLow || m == Irq::WhileHigh ? uint16_t(intcon_ | bit) : uint16_t(intcon_ & ~bit);
  const uint16_t def = m == Irq::WhileLow ? uint16_t(defval_ | bit) : uint16_t(defval_ & ~bit);   // flags when unlike DEFVAL
  const uint16_t en = m == Irq::Off ? uint16_t(inten_ & ~bit) : uint16_t(inten_ | bit);
  if (en != inten_ && m == Irq::Off) {           // off first, then the comparison
    if (!write_pair(kGpinten, en)) return false;
    inten_ = en;
  }
  if (def != defval_ && !write_pair(kDefval, def)) return false;
  defval_ = def;
  if (con != intcon_ && !write_pair(kIntcon, con)) return false;
  intcon_ = con;
  if (en != inten_ && !write_pair(kGpinten, en)) return false;
  inten_ = en;
  return true;
}

// IOCON bits: MIRROR 6, ODR 2, INTPOL 1; BANK 0 and SEQOP 0 kept (sequential A/B pairs).
bool Mcp23017::interrupt_output(bool mirror, bool open_drain, bool active_high) {
  const uint8_t v = uint8_t((mirror ? 0x40 : 0) | (open_drain ? 0x04 : 0) | (active_high ? 0x02 : 0));
  return dev_.write_reg(kIocon, v) == vr::Err::Ok;
}

std::optional<uint16_t> Mcp23017::flags() { return read_pair(kIntf); }

std::optional<uint16_t> Mcp23017::captured() { return read_pair(kIntcap); }

std::optional<bool> Mcp23017::read(uint8_t pin) {
  if (pin > 15) return std::nullopt;
  auto v = read_port();
  if (!v) return std::nullopt;
  return bool(*v >> pin & 1);
}
