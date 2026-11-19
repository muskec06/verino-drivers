// MCP3008 basic example: all eight channels once a second (VREF = 3.3 V).
#include <verino.h>
#include <mcp3008.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Mcp3008 adc{spi, pins::SPI_CS, 3300};

VR_APP() {
  if (!vr::begin(adc)) vr::log::fatal("drivers missing");
  vr::Every sample{1000};
  for (;;) {
    if (!sample) continue;
    for (uint8_t ch = 0; ch < 8; ++ch)
      if (auto mv = adc.read_mv(ch)) vr::log::info("CH%u %.0f mV", unsigned(ch), *mv);
  }
}
