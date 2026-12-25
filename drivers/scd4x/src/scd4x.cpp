#include "scd4x.h"
extern "C" {
#include "sensirion/scd4x_i2c.h"
}

void Scd4x::select() {
  sensirion_verino_use(bus_);
  scd4x_init(addr_);
}

bool Scd4x::begin() {
  bus_.limit(vr::khz(100));   // data sheet: SCL clock frequency
  select();
  uint16_t serial[3];
  lost_ = scd4x_stop_periodic_measurement() != 0 || scd4x_get_serial_number(serial, 3) != 0 ||
          scd4x_start_periodic_measurement() != 0;
  return !lost_;
}

bool Scd4x::ready() {
  select();
  bool r = false;
  if (lost_ && scd4x_start_periodic_measurement() != 0) return false;   // no effect while it still measures
  lost_ = scd4x_get_data_ready_status(&r) != 0;
  return !lost_ && r;
}

// Conversion from the datasheet (section 3.6.2): T = -45 + 175 * word / 2^16, RH = 100 * word / 2^16.
std::optional<Scd4x::Measurement> Scd4x::read() {
  select();
  uint16_t co2 = 0, t = 0, h = 0;
  if (lost_ && !ready()) return std::nullopt;
  if (scd4x_read_measurement_raw(&co2, &t, &h) != 0) {   // also: no sample is waiting
    lost_ = true;
    return std::nullopt;
  }
  return Measurement{co2, -45.0f + 175.0f * float(t) / 65536.0f, 100.0f * float(h) / 65536.0f};
}
