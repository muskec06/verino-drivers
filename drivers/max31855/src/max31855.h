// MAX31855 thermocouple-to-digital converter on SPI for Verino, written from the Analog Devices /
// Maxim datasheet (MAX31855 rev. 6). Read-only: 32 bits per read, up to 5 MHz, SPI mode 0.
#pragma once
#include <verino.h>

class Max31855 {
 public:
  static constexpr const char* kName = "MAX31855";
  enum class Fault : uint8_t { None = 0, Open = 1, ShortToGnd = 2, ShortToVcc = 4 };
  struct Measurement { float thermocouple_c, internal_c; Fault fault; };

  Max31855(vr::Spi& bus, vr::PinId cs) : dev_(bus, cs, vr::mhz(4), vr::SpiMode0) {}
  bool begin();                        // one read; fails when the bus answers all zeros or all ones
  std::optional<Measurement> read();   // a fault is reported in .fault (thermocouple_c is then invalid)

 private:
  vr::SpiDevice dev_;
};
