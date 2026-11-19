#include "sht4x.h"
extern "C" {
#include "sensirion/sht4x_i2c.h"
}

void Sht4x::select() {
  sensirion_verino_use(bus_);
  sht4x_init(addr_);
}

bool Sht4x::begin() {
  select();
  return sht4x_serial_number(&serial_) == 0;
}

// Conversion from the datasheet (section 4.6): T = -45 + 175 * S_T / 65535,
// RH = -6 + 125 * S_RH / 65535, cropped to 0..100 %.
std::optional<Sht4x::Measurement> Sht4x::read() {
  select();
  uint16_t t = 0, h = 0;
  if (sht4x_measure_high_precision_ticks(&t, &h) != 0) return std::nullopt;
  float rh = -6.0f + 125.0f * float(h) / 65535.0f;
  rh = rh < 0.0f ? 0.0f : rh > 100.0f ? 100.0f : rh;
  return Measurement{-45.0f + 175.0f * float(t) / 65535.0f, rh};
}
