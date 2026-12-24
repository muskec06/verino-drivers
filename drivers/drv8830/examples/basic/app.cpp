// DRV8830 basic example: 3 V forward, stop, 3 V reverse, stop; a stalled motor is switched off.
#include <verino.h>
#include <drv8830.h>
#include "pins.h"

vr::I2c i2c{pins::I2C_MAIN};
Drv8830 motor{i2c, 0x60};

VR_APP() {
  if (!vr::begin(motor)) vr::log::error("DRV8830 missing");
  const int steps[] = {3000, 0, -3000, 0};
  for (unsigned n = 0;; ++n) {
    motor.drive_mv(steps[n % 4]);
    for (int i = 0; i < 20; ++i) {
      vr::delay_ms(100);
      const auto f = motor.faults();
      if (!f || !f->any()) continue;
      vr::log::warn("fault: current %d short %d hot %d supply %d", f->current, f->short_circuit, f->hot, f->undervoltage);
      motor.coast();
      motor.clear_faults();
    }
  }
}
