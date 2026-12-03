#include "tm1637.h"

// Datasheet (Titan Micro TM1637): start = DIO falls while CLK is high, stop = DIO rises while CLK is high.
// DIO changes while CLK is low and the chip reads it on CLK rising, least significant bit first. After the
// eighth bit the chip pulls DIO low for one more clock (ACK). Commands: 0x40 data command (write, auto address
// increment; 0x44 fixed address), 0xC0 | address (grid 1..6 = 0..5) followed by the segment bytes, 0x80 display
// control (bit 3 on, bits 2..0 pulse width 1/16, 2/16, 4/16, 10/16 .. 14/16). The datasheet's clock is far
// above what a few microseconds per edge give; the waits keep long module wires and their pull-ups happy.
static constexpr uint32_t kEdgeUs = 5;
static constexpr uint8_t kFont[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};
static constexpr uint8_t kMinus = 0x40;   // segment g

void Tm1637::start() {   // CLK and DIO are high (idle) before
  dio_.low();
  vr::delay_us(kEdgeUs);
  clk_.low();
  vr::delay_us(kEdgeUs);
}

void Tm1637::stop() {
  dio_.low();
  vr::delay_us(kEdgeUs);
  clk_.high();
  vr::delay_us(kEdgeUs);
  dio_.high();
  vr::delay_us(kEdgeUs);
}

void Tm1637::put(uint8_t b) {
  for (int i = 0; i < 8; ++i) {   // least significant bit first
    dio_.write(b >> i & 1);
    vr::delay_us(kEdgeUs);
    clk_.high();
    vr::delay_us(kEdgeUs);
    clk_.low();
  }
  dio_.high();                    // let go: the chip pulls DIO low for the ninth clock (ACK)
  vr::delay_us(kEdgeUs);
  clk_.high();
  vr::delay_us(kEdgeUs);
  if (dio_.read()) ++naks_;
  clk_.low();
  vr::delay_us(kEdgeUs);
}

void Tm1637::command(uint8_t c) {
  start();
  put(c);
  stop();
}

void Tm1637::write(const uint8_t* segments, uint8_t n, uint8_t pos) {
  if (pos >= digits_) return;
  if (n > digits_ - pos) n = digits_ - pos;
  command(0x40);                  // write display data, auto address increment
  start();
  put(0xC0 | pos);
  for (uint8_t i = 0; i < n; ++i) put(segments[i]);
  stop();
  command(control_);
}

void Tm1637::show_number(int32_t value, bool leading_zeros) {
  uint8_t s[6] = {};
  const bool neg = value < 0;
  uint32_t v = neg ? 0u - uint32_t(value) : uint32_t(value);
  int i = digits_ - 1;
  do {
    s[i--] = kFont[v % 10];
    v /= 10;
  } while (v && i >= 0);
  while (leading_zeros && i >= (neg ? 1 : 0)) s[i--] = kFont[0];
  if (neg && i >= 0) s[i] = kMinus;
  write(s, digits_);
}

void Tm1637::clear() {
  const uint8_t blank[6] = {};
  write(blank, digits_);
}

void Tm1637::set_brightness(uint8_t level, bool on) {
  control_ = uint8_t(0x80 | (on ? 0x08 : 0) | (level > 7 ? 7 : level));
  command(control_);
}

uint8_t Tm1637::digit(uint8_t d) { return d < 10 ? kFont[d] : 0; }

bool Tm1637::begin() {
  if (clk_.begin() != vr::Err::Ok || dio_.begin() != vr::Err::Ok) return false;
  clk_.high();
  dio_.high();
  clear();
  return true;   // the ACK is not required: naks() reports it (Simora does not answer it, a board does)
}
