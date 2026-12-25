#include "lcd1602.h"

// HD44780U: instructions 01h clear (1.52 ms), 06h entry mode increment, 08h|D<<2|C<<1|B display control,
// 28h function set 4-bit / 2 lines / 5x8, 80h|addr set DDRAM address (line 2 starts at 40h). Initialisation
// by instruction (figure 24): more than 40 ms after power-up, 3h, wait 4.1 ms, 3h, wait 100 us, 3h, then 2h
// selects the 4-bit interface; from then on every byte is two nibbles, high first, each latched on E falling.
// Other instructions take 37 us, less than one I2C byte at 100 kHz.
static constexpr uint8_t kRs = 0x01, kE = 0x04;

bool Lcd1602::nibble(uint8_t n, bool data) {
  const uint8_t port = uint8_t(n << 4) | light_ | (data ? kRs : 0);
  const uint8_t pulse[2] = {uint8_t(port | kE), port};   // E high, then low: the LCD latches D4-D7
  if (dev_.write(pulse, 2) != vr::Err::Ok) lost_ = true;
  return !lost_;
}

bool Lcd1602::send(uint8_t value, bool data) { return nibble(value >> 4, data) && nibble(value & 0x0F, data); }

bool Lcd1602::begin() {
  dev_.limit(vr::khz(100));   // the backpack's PCF8574 (data sheet: fSCL)
  const uint8_t idle = light_;
  lost_ = dev_.write(&idle, 1) != vr::Err::Ok;   // no ACK: no backpack at this address
  if (lost_) return false;
  vr::delay_ms(50);
  if (!nibble(0x3, false)) return false;
  vr::delay_ms(5);
  if (!nibble(0x3, false)) return false;
  vr::delay_us(150);
  if (!nibble(0x3, false) || !nibble(0x2, false)) return false;
  return send(0x28, false) && send(0x08, false) && clear() && send(0x06, false) && send(0x0C, false);
}

bool Lcd1602::clear() {
  if ((lost_ && !begin()) || !send(0x01, false)) return false;
  vr::delay_ms(2);
  return true;
}

bool Lcd1602::set_cursor(uint8_t col, uint8_t row) {
  if (lost_ && !begin()) return false;
  return send(uint8_t(0x80 | ((row ? 0x40 : 0x00) + (col < 16 ? col : 15))), false);
}

bool Lcd1602::print(const char* text) {
  if (lost_ && !begin()) return false;
  for (; *text; ++text) {
    if (!send(uint8_t(*text), true)) return false;
  }
  return true;
}

bool Lcd1602::backlight(bool on) {
  light_ = on ? 0x08 : 0x00;
  if (dev_.write(&light_, 1) != vr::Err::Ok) lost_ = true;
  return !lost_;
}
