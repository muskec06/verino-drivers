#include "mcp23008.h"

// Register map (datasheet table 1-3).
static constexpr uint8_t kIodir = 0x00, kGpinten = 0x02, kDefval = 0x03, kIntcon = 0x04, kIocon = 0x05,
                         kGppu = 0x06, kIntf = 0x07, kIntcap = 0x08, kGpio = 0x09, kOlat = 0x0A;

std::optional<uint8_t> Mcp23008::get(uint8_t r) {
  uint8_t v = 0;
  if (lost_ && !restore()) return std::nullopt;
  lost_ = dev_.read_reg(r, &v, 1) != vr::Err::Ok;
  if (lost_) return std::nullopt;
  return v;
}

bool Mcp23008::put(uint8_t r, uint8_t v) {
  lost_ = dev_.write_reg(r, v) != vr::Err::Ok;
  return !lost_;
}

// What the application asked for is kept even when the chip does not answer now: restore() writes it once the chip is back,
// for a chip that lost its power wakes up with every pin an input.
bool Mcp23008::restore() {
  return put(kIocon, iocon_) && put(kOlat, latch_) && put(kGppu, pullup_) && put(kDefval, defval_) && put(kIntcon, intcon_) &&
         put(kGpinten, inten_) && put(kIodir, dir_);   // the levels before the outputs
}

// IOCON (1.6.6): 00h = sequential operation, active-low push-pull INT.
bool Mcp23008::begin() {
  dir_ = 0xFF; pullup_ = 0; latch_ = 0; inten_ = 0; defval_ = 0; intcon_ = 0; iocon_ = 0;
  return put(kIocon, iocon_) && put(kIodir, dir_) && put(kGppu, pullup_) && put(kOlat, latch_) && put(kGpinten, 0);
}

bool Mcp23008::mode(uint8_t pin, Mode m) {
  if (pin > 7) return false;
  const uint8_t bit = uint8_t(1u << pin);
  const uint8_t dir = m == Mode::Output ? uint8_t(dir_ & ~bit) : uint8_t(dir_ | bit);
  const uint8_t pu = m == Mode::InputPullup ? uint8_t(pullup_ | bit) : uint8_t(pullup_ & ~bit);
  const bool new_pu = pu != pullup_, new_dir = dir != dir_;
  pullup_ = pu;
  dir_ = dir;
  if (lost_) return restore();
  return (!new_pu || put(kGppu, pu)) && (!new_dir || put(kIodir, dir));
}

bool Mcp23008::write(uint8_t pin, bool level) {
  if (pin > 7) return false;
  const uint8_t bit = uint8_t(1u << pin);
  return write_port(level ? uint8_t(latch_ | bit) : uint8_t(latch_ & ~bit));
}

bool Mcp23008::write_port(uint8_t value) {
  latch_ = value;
  return lost_ ? restore() : put(kOlat, value);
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
  const uint8_t def = m == Irq::WhileLow ? uint8_t(defval_ | bit) : uint8_t(defval_ & ~bit);   // flags when unlike DEFVAL
  const uint8_t en = m == Irq::Off ? uint8_t(inten_ & ~bit) : uint8_t(inten_ | bit);
  const bool new_en = en != inten_, new_def = def != defval_, new_con = con != intcon_, off = m == Irq::Off;
  inten_ = en;
  defval_ = def;
  intcon_ = con;
  if (lost_) return restore();
  return (!(new_en && off) || put(kGpinten, en)) &&   // off first, then the comparison
         (!new_def || put(kDefval, def)) && (!new_con || put(kIntcon, con)) && (!(new_en && !off) || put(kGpinten, en));
}

// IOCON bits: ODR 2, INTPOL 1; SEQOP 0 kept.
bool Mcp23008::interrupt_output(bool open_drain, bool active_high) {
  iocon_ = uint8_t((open_drain ? 0x04 : 0) | (active_high ? 0x02 : 0));
  return lost_ ? restore() : put(kIocon, iocon_);
}

std::optional<uint8_t> Mcp23008::flags() { return get(kIntf); }

std::optional<uint8_t> Mcp23008::captured() { return get(kIntcap); }
