// MCP23008 basic example: GP0 follows the button on GP7 (button to GND, the chip's pull-up on).
#include <verino.h>
#include <mcp23008.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Mcp23008 io{i2c, 0x20};

VR_APP() {
  if (!vr::begin(io)) vr::log::error("MCP23008 missing");
  io.mode(0, Mcp23008::Mode::Output);
  io.mode(7, Mcp23008::Mode::InputPullup);
  vr::Every poll{20};
  for (;;) {
    if (!poll) continue;
    if (auto up = io.read(7)) io.write(0, !*up);   // GP7 low while pressed -> GP0 high
  }
}
