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
constexpr vr::PinId PAD_R1 = 0 * 16 + 0, PAD_R2 = 0 * 16 + 1, PAD_R3 = 0 * 16 + 2, PAD_R4 = 0 * 16 + 3;  // PA0..PA3
constexpr vr::PinId PAD_C1 = 0 * 16 + 8, PAD_C2 = 0 * 16 + 9, PAD_C3 = 0 * 16 + 10, PAD_C4 = 0 * 16 + 15;  // PA8..PA10, PA15
constexpr vr::PinId KEYS_SH_LD = 1 * 16 + 12, KEYS_CLK = 1 * 16 + 13, KEYS_QH = 1 * 16 + 14;  // PB12..PB14
constexpr vr::UartBus UART_MODEM{2, 0 * 16 + 2, 0 * 16 + 3};   // USART2: TX=PA2, RX=PA3 (quectel)
constexpr vr::PinId ONEWIRE = 1 * 16 + 0;                      // PB0 (ds18b20)
constexpr vr::PinId TFT_CS = 0 * 16 + 4, TFT_DC = 1 * 16 + 1;  // PA4, PB1 (tft, on SPI_MAIN)
constexpr vr::PinId BUSY = 1 * 16 + 0, DIO1 = 1 * 16 + 1, RESET = 1 * 16 + 10;  // PB0, PB1, PB10 (sx1262, on SPI_MAIN)
}  // namespace pins
