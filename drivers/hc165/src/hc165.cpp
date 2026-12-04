#include "hc165.h"

// SN74HC165 function table: SH/LD low loads A..H into the register (asynchronously) and QH shows H; with SH/LD
// high and CLK INH low each CLK rising edge shifts towards H, SER entering at A, so QH shows G, F, .. A in turn.
// The datasheet's timings (pulse widths and set-up of tens of ns at 2 V) are far below 1 us.
static constexpr uint32_t kUs = 1;

bool Hc165::begin() {
  if (load_.begin() != vr::Err::Ok || clk_.begin() != vr::Err::Ok || qh_.begin() != vr::Err::Ok) return false;
  clk_.low();
  load_.high();
  return true;
}

void Hc165::read(uint8_t* buf, uint8_t n) {
  load_.low();   // parallel load
  vr::delay_us(kUs);
  load_.high();
  vr::delay_us(kUs);
  for (uint8_t b = 0; b < n; ++b) {
    uint8_t v = 0;
    for (int i = 0; i < 8; ++i) {
      v = uint8_t(v << 1 | (qh_.read() ? 1 : 0));   // H first
      clk_.high();
      vr::delay_us(kUs);
      clk_.low();
      vr::delay_us(kUs);
    }
    buf[b] = v;
  }
}

uint8_t Hc165::read() {
  uint8_t v = 0;
  read(&v, 1);
  return v;
}
