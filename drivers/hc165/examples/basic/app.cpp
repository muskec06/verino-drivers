// 74HC165 basic example: eight switches to GND with pull-ups on A..H; prints H..A whenever one changes
// (1 = closed, so the raw bits are inverted).
#include <verino.h>
#include <hc165.h>
#include "pins.h"

Hc165 keys{pins::KEYS_SH_LD, pins::KEYS_CLK, pins::KEYS_QH};

VR_APP() {
  if (!vr::begin(keys)) vr::log::fatal("drivers missing");
  int last = -1;
  for (;;) {
    const uint8_t closed = uint8_t(~keys.read());
    if (closed != last) {
      vr::log::info("KEYS %02x", closed);
      last = closed;
    }
    vr::delay_ms(20);
  }
}
