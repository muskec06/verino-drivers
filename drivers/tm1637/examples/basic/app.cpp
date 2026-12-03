// TM1637 basic example: counts up once a second on a 4-digit module, dims every fifth step.
#include <verino.h>
#include <tm1637.h>
#include "pins.h"

Tm1637 disp{pins::DISP_CLK, pins::DISP_DIO};

VR_APP() {
  if (!vr::begin(disp)) vr::log::fatal("drivers missing");
  for (int n = 0;; ++n) {
    disp.set_brightness(n % 5 == 4 ? 0 : 7);
    disp.show_number(n, true);
    vr::log::info("%04d (no ACK %lu)", n, static_cast<unsigned long>(disp.naks()));
    vr::delay_ms(1000);
  }
}
