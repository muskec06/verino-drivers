// XPT2046 basic example: prints where the panel is touched, in raw plate units and as pixels of a 240 x 320 screen.
// Calibrate yours: touch three known points, note their raw values and put both into Calibration::from().
#include <verino.h>
#include <xpt2046.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Xpt2046 touch{spi, pins::SPI_CS};

VR_APP() {
  if (!vr::begin(touch)) vr::log::fatal("drivers missing");
  const Xpt2046::Raw raw[3] = {{672, 3424}, {3424, 2048}, {2048, 672}};
  const Xpt2046::Point screen[3] = {{24, 32}, {216, 160}, {120, 288}};
  if (const auto c = Xpt2046::Calibration::from(raw, screen)) touch.calibrate(*c);
  for (;;) {
    if (const auto t = touch.read())
      vr::log::info("x %d y %d raw %u %u, %u ohm", t->x, t->y, t->raw.x, t->raw.y, t->ohm);
    vr::delay_ms(50);
  }
}
