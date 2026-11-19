// Hand-written for the driver build check (ESP32-DevKitC): I2C on the board's usual pins.
#pragma once
#include <verino.h>
namespace pins {
constexpr vr::I2cBus I2C_MAIN{0, 21, 22};            // SDA=GPIO21, SCL=GPIO22
constexpr vr::SpiBus SPI_MAIN{2, 18, 23, 19};        // VSPI: SCK=18, MOSI=23, MISO=19
constexpr vr::PinId SPI_CS = 5;
}  // namespace pins
