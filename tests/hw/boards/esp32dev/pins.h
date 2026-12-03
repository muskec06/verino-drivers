// Hand-written for the driver build check (ESP32-DevKitC): I2C on the board's usual pins.
#pragma once
#include <verino.h>
namespace pins {
constexpr vr::I2cBus I2C_MAIN{0, 21, 22};            // SDA=GPIO21, SCL=GPIO22
constexpr vr::SpiBus SPI_MAIN{2, 18, 23, 19};        // VSPI: SCK=18, MOSI=23, MISO=19
constexpr vr::PinId SPI_CS = 5;
constexpr vr::PinId SONAR_TRIG = 25, SONAR_ECHO = 26;   // GPIO drivers (hcsr04, dht, hx711): any free pins
constexpr vr::PinId DHT_DATA = 27;
constexpr vr::PinId SCALE_SCK = 32, SCALE_DOUT = 33;
constexpr vr::PinId DISP_CLK = 16, DISP_DIO = 17;
}  // namespace pins
