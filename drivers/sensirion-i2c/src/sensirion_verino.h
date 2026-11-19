// Sensirion embedded I2C drivers on Verino: the HAL that Sensirion's generated C drivers call
// (sensirion_i2c_hal.h), implemented on vr::I2c. One bus at a time: each driver wrapper selects
// its bus with sensirion_verino_use() before calling into the Sensirion code.
#pragma once
#include <verino.h>

void sensirion_verino_use(vr::I2c& bus);
