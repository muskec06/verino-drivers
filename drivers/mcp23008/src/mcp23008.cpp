#include "mcp23008.h"

// Register map (datasheet table 1-3).
static constexpr uint8_t kIodir = 0x00, kGpinten = 0x02, kDefval = 0x03, kIntcon = 0x04, kIocon = 0x05,
                         kGppu = 0x06, kIntf = 0x07, kIntcap = 0x08, kGpio = 0x09, kOlat = 0x0A;

std::optional<uint8_t> Mcp23008::get(uint8_t r) {
  uint8_t v = 0;
  if (dev_.read_reg(r, &v, 1) != vr::Err::Ok) return std::nullopt;
  return v;
}

// IOCON (1.6.6): 00h = sequential operation, active-low push-pull INT.
bool Mcp23008::begin() {
  if (!reg(kIocon, 0x00)) return false;
  dir_ = 0xFF; pullup_ = 0; latch_ = 0; inten_ = 0; defval_ = 0; intcon_ = 0;
  return reg(kIodir, dir_) && reg(kGppu, pullup_) && reg(kOlat, latch_) && reg(kGpinten, 0);
}

bool Mcp23008::mode(uint8_t pin, Mode m) {
  if (pin > 7) return false;
  const uint8_t bit = uint8_t(1u << pin);
  const uint8_t dir = m == Mode::Output ? uint8_t(dir_ & ~bit) : uint8_t(dir_ | bit);
  const uint8_t pu = m == Mode::InputPullup ? uint8_t(pullup_ | bit) : uint8_t(pullup_ & ~bit);
  if (pu != pullup_ && !reg(kGppu, pu)) return false;
  pullup_ = pu;
  if (dir != dir_ && !reg(kIodir, dir)) return false;
  dir_ = dir;
  return true;
}

bool Mcp23008::write(uint8_t pin, bool level) {
  if (pin > 7) return false;
  const uint8_t bit = uint8_t(1u << pin);
  return write_port(level ? uint8_t(latch_ | bit) : uint8_t(latch_ & ~bit));
}

bool Mcp23008::write_port(uint8_t value) {
  if (!reg(kOlat, value)) return false;
  latch_ = value;
  return true;
}

std::optional<uint8_t> Mcp23008::read_port() { return get(kGpio); }

std::optional<bool> Mcp23008::read(uint8_t pin) {
  if (pin > 7) return std::nullopt;
  auto v = read_port();
  if (!v) return std::nullopt;
  return bool(*v >> pin & 1);
}

// DEFVAL and INTCON before GPINTEN, so the pin is never enabled with the old comparison.
bool Mcp23008::interrupt(uint8_t pin, Irq m) {
  if (pin > 7) return false;
  const uint8_t bit = uint8_t(1u << pin);
  const uint8_t con = m == Irq::WhileLow || m == Irq::WhileHigh ? uint8_t(intcon_ | bit) : uint8_t(intcon_ & ~bit);
  const uint8_t def = m == Irq::WhileLow ? uint8_t(defval_ | bit) : uint8_t(defval_ & ~bit);
  const uint8_t en = m == Irq::Off ? uint8_t(inten_ & ~bit) : uint8_t(inten_ | bit);
  if (en != inten_ && m == Irq::Off) {
    if (!reg(kGpinten, en)) return false;
    inten_ = en;
  }
  if (def != defval_ && !reg(kDefval, def)) return false;
  defval_ = def;
  if (con != intcon_ && !reg(kIntcon, con)) return false;
  intcon_ = con;
  if (en != inten_ && !reg(kGpinten, en)) return false;
  inten_ = en;
  return true;
}

// IOCON bits: ODR 2, INTPOL 1; SEQOP 0 kept.
bool Mcp23008::interrupt_output(bool open_drain, bool active_high) {
  return reg(kIocon, uint8_t((open_drain ? 0x04 : 0) | (active_high ? 0x02 : 0)));
}

std::optional<uint8_t> Mcp23008::flags() { return get(kIntf); }

std::optional<uint8_t> Mcp23008::captured() { return get(kIntcap); }
