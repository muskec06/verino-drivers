// 74HC165 parallel-in shift register for Verino, written from TI's SN74HC165 datasheet: 8 inputs A..H read over
// three pins, SH/LD (an output), CLK (an output) and QH (an input). CLK INH goes to GND. Chips chain: QH of the
// second to SER of the first, and so on; read(buf, n) reads n chips (buf[0] = the chip whose QH is on the pin).
#pragma once
#include <verino.h>

class Hc165 {
 public:
  static constexpr const char* kName = "74HC165";
  Hc165(vr::PinId sh_ld, vr::PinId clk, vr::PinId qh)
      : load_(sh_ld, vr::Output), clk_(clk, vr::Output), qh_(qh, vr::Input) {}
  bool begin();
  uint8_t read();                        // inputs H..A as bits 7..0 (1 = the input is high)
  void read(uint8_t* buf, uint8_t n);    // n chained chips

 private:
  vr::Pin load_, clk_, qh_;
};
