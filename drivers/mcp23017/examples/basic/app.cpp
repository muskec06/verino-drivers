// MCP23017 basic example: GPA0 blinks, GPB0 is a button input with pull-up.
#include <verino.h>
#include <mcp23017.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Mcp23017 io{i2c, 0x20};

VR_APP() {
  if (!vr::begin(io)) vr::log::error("MCP23017 missing");
  io.mode(0, Mcp23017::Mode::Output);
  io.mode(8, Mcp23017::Mode::InputPullup);
  vr::Every blink{500};
  bool on = false;
  for (;;) {
    if (!blink) continue;
    io.write(0, on = !on);
    if (auto b = io.read(8)) vr::log::info("GPB0 %s", *b ? "high" : "low");
  }
}
