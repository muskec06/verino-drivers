// Hand-written for the driver build check (BlackPill F411CE): I2C1 and SPI1.
#pragma once
#include <verino.h>
namespace pins {
constexpr vr::I2cBus I2C_MAIN{1, 1 * 16 + 7, 1 * 16 + 6};                  // I2C1: SDA=PB7, SCL=PB6
constexpr vr::SpiBus SPI_MAIN{1, 0 * 16 + 5, 0 * 16 + 7, 0 * 16 + 6};      // SPI1: SCK=PA5, MOSI=PA7, MISO=PA6
constexpr vr::PinId SPI_CS = 0 * 16 + 4;                                   // PA4
}  // namespace pins
