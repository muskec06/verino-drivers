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
constexpr vr::PinId PAD_R1 = 13, PAD_R2 = 14, PAD_R3 = 15, PAD_R4 = 2;    // keypad rows
constexpr vr::PinId PAD_C1 = 4, PAD_C2 = 12, PAD_C3 = 26, PAD_C4 = 27;   // keypad columns (pull-ups: not 34-39)
constexpr vr::PinId KEYS_SH_LD = 16, KEYS_CLK = 17, KEYS_QH = 34;      // 74HC165
constexpr vr::UartBus UART_MODEM{2, 17, 16};       // U2TXD=GPIO17, U2RXD=GPIO16 (quectel)
constexpr vr::PinId ONEWIRE = 25;                  // ds18b20
constexpr vr::PinId RGB_LED = 27;                  // ws2812
constexpr vr::PinId TFT_CS = 5, TFT_DC = 26;       // tft, on SPI_MAIN
constexpr vr::PinId BUSY = 26, DIO1 = 27, RESET = 25;  // sx1262, on SPI_MAIN
}  // namespace pins
