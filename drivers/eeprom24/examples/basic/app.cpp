// EEPROM24 basic example: a boot counter that stays when the power goes.
#include <verino.h>
#include <eeprom24.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Eeprom24 memory{i2c};   // a FRAM: Eeprom24 memory{i2c, 0x50, Eeprom24::kMb85rc256v};

struct Saved { uint32_t magic, boots; };

VR_APP() {
  if (!vr::begin(memory)) vr::log::error("EEPROM24 missing");
  Saved s{};
  if (!memory.read(0, s)) {
    vr::log::error("EEPROM does not answer");   // nothing is known, so nothing is written over it
  } else {
    if (s.magic != 0x56524E4F) s = {0x56524E4F, 0};   // first use: the part is empty
    s.boots++;
    if (!memory.write(0, s)) vr::log::error("EEPROM write failed");
    vr::log::info("boot %u", unsigned(s.boots));
  }
  for (;;) vr::delay_ms(1000);
}
