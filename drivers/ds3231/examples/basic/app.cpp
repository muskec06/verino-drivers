// DS3231 basic example: set a time if the clock lost power, then print it once a second.
#include <verino.h>
#include <ds3231.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Ds3231 rtc{i2c};

VR_APP() {
  if (!vr::begin(rtc)) vr::log::fatal("drivers missing");
  if (rtc.lost_power()) rtc.set({2026, 1, 1, 0, 0, 0, 4});
  vr::Every tick{1000};
  for (;;) {
    if (!tick) continue;
    if (auto t = rtc.now())
      vr::log::info("%04u-%02u-%02u %02u:%02u:%02u", unsigned(t->year), unsigned(t->month), unsigned(t->day),
                    unsigned(t->hour), unsigned(t->minute), unsigned(t->second));
  }
}
