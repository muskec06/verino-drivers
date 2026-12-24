// MCP23S17 basic example: GPA0 follows the button on GPB0 (button to GND, the chip's pull-up on).
#include <verino.h>
#include <mcp23s17.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Mcp23s17 io{spi, pins::SPI_CS, 0};

VR_APP() {
  if (!vr::begin(io)) vr::log::error("MCP23S17 missing");
  io.mode(0, Mcp23s17::Mode::Output);
  io.mode(8, Mcp23s17::Mode::InputPullup);
  vr::Every poll{20};
  for (;;) {
    if (!poll) continue;
    if (auto up = io.read(8)) io.write(0, !*up);   // GPB0 low while pressed -> GPA0 high
  }
}
