// Keypad basic example: prints each key as it is pressed on a 4x4 membrane keypad.
#include <verino.h>
#include <keypad.h>
#include "pins.h"

Keypad4x4 pad{pins::PAD_R1, pins::PAD_R2, pins::PAD_R3, pins::PAD_R4,
              pins::PAD_C1, pins::PAD_C2, pins::PAD_C3, pins::PAD_C4};

VR_APP() {
  if (!vr::begin(pad)) vr::log::fatal("drivers missing");
  for (;;) {
    if (char k = pad.read()) vr::log::info("KEY %c", k);
    vr::delay_ms(5);
  }
}
