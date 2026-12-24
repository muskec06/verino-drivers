#include "mcp23s17.h"

// Bank 0 register map (datasheet table 3-5): A and B registers alternate, so one two-byte
// write or read covers both ports while IOCON.SEQOP = 0 (address auto-increment).
static constexpr uint8_t kIodir = 0x00, kGpinten = 0x04, kDefval = 0x06, kIntcon = 0x08, kIocon = 0x0A,
                         kGppu = 0x0C, kIntf = 0x0E, kIntcap = 0x10, kGpio = 0x12, kOlat = 0x14;

// One chip-select cycle: opcode (write: R/W = 0), register address, data; the address increments.
bool Mcp23s17::write_pair(uint8_t reg, uint16_t v) {
  const uint8_t b[4] = {op_, reg, uint8_t(v), uint8_t(v >> 8)};   // A first, then B
  return dev_.write(b, 4) == vr::Err::Ok;
}

bool Mcp23s17::write_reg(uint8_t reg, uint8_t v, uint8_t op) {
  const uint8_t b[3] = {op, reg, v};
  return dev_.write(b, 3) == vr::Err::Ok;
}

// SPI has no acknowledge; an empty bus reads 00h or FFh. IOCON as begin() left it (HAEN on; BANK, SEQOP and bit 0
// off, whatever interrupt_output() set) proves that the chip is there and has kept its power.
bool Mcp23s17::present() {
  uint8_t tx[3] = {uint8_t(op_ | 1), kIocon, 0}, rx[3] = {};
  return dev_.exchange(tx, rx, 3) == vr::Err::Ok && (rx[2] & 0xA9) == 0x08;
}

// IOCON (3.5.6): HAEN (08h) on, bank 0, sequential, active-low push-pull INT. Until HAEN is on every chip
// on this select answers at A2..A0 = 000, so the first write goes there; the same write to 100 covers early
// silicon that answers at 1xx with A2 high (MCP23x17 errata).
bool Mcp23s17::address() { return write_reg(kIocon, iocon_, 0x40) && write_reg(kIocon, iocon_, 0x48) && present(); }

// What the application asked for is kept even when the chip does not answer now: restore() writes it once the chip is back,
// for a chip that lost its power wakes up with every pin an input.
bool Mcp23s17::restore() {
  return address() && write_pair(kOlat, latch_) && write_pair(kGppu, pullup_) && write_pair(kDefval, defval_) &&
         write_pair(kIntcon, intcon_) && write_pair(kGpinten, inten_) && write_pair(kIodir, dir_);   // the levels before the outputs
}

// SPI has no acknowledge, so a write asks first whether the chip is still as begin() left it.
bool Mcp23s17::put(uint8_t reg, uint16_t v) { return present() ? write_pair(reg, v) : restore(); }

bool Mcp23s17::begin() {
  dir_ = 0xFFFF; pullup_ = 0; latch_ = 0; inten_ = 0; defval_ = 0; intcon_ = 0; iocon_ = 0x08;
  if (!address()) return false;
  return write_pair(kIodir, dir_) && write_pair(kGppu, pullup_) && write_pair(kOlat, latch_) &&
         write_pair(kGpinten, 0);
}

bool Mcp23s17::mode(uint8_t pin, Mode m) {
  if (pin > 15) return false;
  const uint16_t bit = uint16_t(1u << pin);
  const uint16_t dir = m == Mode::Output ? uint16_t(dir_ & ~bit) : uint16_t(dir_ | bit);
  const uint16_t pu = m == Mode::InputPullup ? uint16_t(pullup_ | bit) : uint16_t(pullup_ & ~bit);
  const bool new_pu = pu != pullup_, new_dir = dir != dir_;
  pullup_ = pu;
  dir_ = dir;
  return (!new_pu || put(kGppu, pu)) && (!new_dir || put(kIodir, dir)) && (new_pu || new_dir || present() || restore());
}

bool Mcp23s17::write(uint8_t pin, bool level) {
  if (pin > 15) return false;
  uint16_t bit = uint16_t(1u << pin);
  return write_port(level ? uint16_t(latch_ | bit) : uint16_t(latch_ & ~bit));
}

bool Mcp23s17::write_port(uint16_t value) {
  latch_ = value;
  return put(kOlat, value);
}

std::optional<uint16_t> Mcp23s17::read_pair(uint8_t reg) {
  const uint8_t tx[4] = {uint8_t(op_ | 1), reg, 0, 0};
  uint8_t rx[4] = {};
  if ((!present() && !restore()) || dev_.exchange(tx, rx, 4) != vr::Err::Ok) return std::nullopt;
  return uint16_t(rx[3] << 8 | rx[2]);
}

std::optional<uint16_t> Mcp23s17::read_port() { return read_pair(kGpio); }

// DEFVAL and INTCON before GPINTEN, so the pin is never enabled with the old comparison (3.5.3-3.5.5).
bool Mcp23s17::interrupt(uint8_t pin, Irq m) {
  if (pin > 15) return false;
  const uint16_t bit = uint16_t(1u << pin);
  const uint16_t con = m == Irq::WhileLow || m == Irq::WhileHigh ? uint16_t(intcon_ | bit) : uint16_t(intcon_ & ~bit);
  const uint16_t def = m == Irq::WhileLow ? uint16_t(defval_ | bit) : uint16_t(defval_ & ~bit);   // flags when unlike DEFVAL
  const uint16_t en = m == Irq::Off ? uint16_t(inten_ & ~bit) : uint16_t(inten_ | bit);
  const bool new_en = en != inten_, new_def = def != defval_, new_con = con != intcon_, off = m == Irq::Off;
  inten_ = en;
  defval_ = def;
  intcon_ = con;
  return (!(new_en && off) || put(kGpinten, en)) &&   // off first, then the comparison
         (!new_def || put(kDefval, def)) && (!new_con || put(kIntcon, con)) && (!(new_en && !off) || put(kGpinten, en));
}

// IOCON bits: MIRROR 6, HAEN 3, ODR 2, INTPOL 1; BANK 0 and SEQOP 0 kept (sequential A/B pairs).
bool Mcp23s17::interrupt_output(bool mirror, bool open_drain, bool active_high) {   // HAEN stays on
  iocon_ = uint8_t(0x08 | (mirror ? 0x40 : 0) | (open_drain ? 0x04 : 0) | (active_high ? 0x02 : 0));
  return present() ? write_reg(kIocon, iocon_, op_) : restore();
}

std::optional<uint16_t> Mcp23s17::flags() { return read_pair(kIntf); }

std::optional<uint16_t> Mcp23s17::captured() { return read_pair(kIntcap); }

std::optional<bool> Mcp23s17::read(uint8_t pin) {
  if (pin > 15) return std::nullopt;
  auto v = read_port();
  if (!v) return std::nullopt;
  return bool(*v >> pin & 1);
}
