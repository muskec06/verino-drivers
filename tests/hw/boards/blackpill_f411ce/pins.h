// Hand-written for the driver build check (BlackPill F411CE): I2C1 and SPI1.
#pragma once
#include <verino.h>
namespace pins {
constexpr vr::I2cBus I2C_MAIN{1, 1 * 16 + 7, 1 * 16 + 6};                  // I2C1: SDA=PB7, SCL=PB6
constexpr vr::SpiBus SPI_MAIN{1, 0 * 16 + 5, 0 * 16 + 7, 0 * 16 + 6};      // SPI1: SCK=PA5, MOSI=PA7, MISO=PA6
constexpr vr::PinId SPI_CS = 0 * 16 + 4;                                   // PA4
constexpr vr::PinId SONAR_TRIG = 1 * 16 + 0, SONAR_ECHO = 1 * 16 + 1;   // PB0, PB1: GPIO drivers (hcsr04, dht, hx711)
constexpr vr::PinId DHT_DATA = 1 * 16 + 10;                             // PB10
constexpr vr::PinId SCALE_SCK = 1 * 16 + 12, SCALE_DOUT = 1 * 16 + 13;  // PB12, PB13
constexpr vr::PinId DISP_CLK = 1 * 16 + 14, DISP_DIO = 1 * 16 + 15;    // PB14, PB15
}  // namespace pins
