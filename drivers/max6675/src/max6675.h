// MAX6675 K-type thermocouple converter (0..1024 C) on SPI for Verino, written from the Maxim
// datasheet (MAX6675 rev. 2). Read-only, 16 bits, up to 4.3 MHz; a conversion takes 220 ms.
#pragma once
#include <verino.h>

class Max6675 {
 public:
  static constexpr const char* kName = "MAX6675";
  Max6675(vr::Spi& bus, vr::PinId cs) : dev_(bus, cs, vr::mhz(4), vr::SpiMode0) {}
  bool begin();                  // one read; fails when the bus answers all zeros or all ones
  std::optional<float> read();   // degrees C; nullopt when the thermocouple is open
 private:
  vr::SpiDevice dev_;
};
