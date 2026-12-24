// MCP4725 basic example: a slow 0 -> 3.3 V ramp.
#include <verino.h>
#include <mcp4725.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Mcp4725 dac{i2c, 0x60, 3300};

VR_APP() {
  if (!vr::begin(dac)) vr::log::error("MCP4725 missing");
  vr::Every step{10};
  uint16_t code = 0;
  for (;;) {
    if (!step) continue;
    dac.write(code);
    code = uint16_t((code + 16) & 0x0FFF);
  }
}
