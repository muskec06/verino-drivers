// WS2812 basic example: the on-board RGB LED (or a chain) runs through red, green and blue, once a second.
#include <verino.h>
#include <ws2812.h>
#include "pins.h"

Ws2812<1> led{pins::RGB_LED};

VR_APP() {
  if (!vr::begin(led)) vr::log::fatal("RGB LED missing");
  led.brightness(40);   // the on-board LED is bright
  const Rgb colours[] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}};
  vr::Every step{1000};
  for (unsigned i = 0;;) {
    if (step) {
      led.fill(colours[i++ % 3]);
      led.show();
    }
  }
}
