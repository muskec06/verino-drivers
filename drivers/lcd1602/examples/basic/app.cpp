// LCD1602 (I2C backpack) basic example: a title and an uptime counter.
#include <verino.h>
#include <lcd1602.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Lcd1602 lcd{i2c, 0x27};

VR_APP() {
  if (!vr::begin(lcd)) vr::log::error("LCD1602 missing");
  vr::Every tick{1000};
  char line[17];
  for (uint32_t s = 0;; ) {
    if (!tick) continue;
    vr::format(line, sizeof line, "uptime %lu s", static_cast<unsigned long>(s++));
    lcd.set_cursor(0, 0);
    lcd.print("Hello, Verino!");   // both lines each time: a display that was unplugged comes back empty
    lcd.set_cursor(0, 1);
    lcd.print(line);
  }
}
