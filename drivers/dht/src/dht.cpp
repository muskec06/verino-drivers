#include "dht.h"

// Single-bus timing (AM2302 datasheet): the host holds the line low for at least 1 ms (DHT11: 18 ms) and
// releases it; 20-40 us later the sensor pulls low 80 us and releases 80 us, then sends 40 bits MSB first,
// each 50 us low and then 26-28 us high for 0 or 70 us high for 1. A high longer than 40 us is a 1.
// Frame: RH high, RH low, T high, T low, checksum (low 8 bits of the sum). DHT22: tenths, T bit 15 = sign;
// DHT11: integral and decimal bytes. The sensor is not ready in its first second after power-up.
static constexpr uint32_t kPowerUpUs = 1000000, kStartUs22 = 1100, kStartMs11 = 20, kTimeoutUs = 120, kOneUs = 40;

// Microseconds until the line leaves `level`, or -1 after kTimeoutUs.
static int32_t hold(const vr::Pin& pin, bool level) {
  const uint32_t t0 = vr::micros();
  while (pin.read() == level) {
    if (vr::micros() - t0 > kTimeoutUs) return -1;
  }
  return int32_t(vr::micros() - t0);
}

bool Dht::frame(uint8_t (&b)[5]) {
  pin_.low();
  if (type_ == Type::dht11) vr::delay_ms(kStartMs11); else vr::delay_us(kStartUs22);
  // Interrupts go off before the release: the response low ends as early as 100 us after it, and on an ESP32-S3 the
  // release by set_mode() (81 us) plus one tick interrupt took up to 155 us.
  vr::NoIrq quiet;
  pin_.high();                       // open drain: the pull-up takes the line high
  if (hold(pin_, false) < 0) return false;                                                    // the line's rise
  if (hold(pin_, true) < 0 || hold(pin_, false) < 0 || hold(pin_, true) < 0) return false;   // wait, 80 low, 80 high
  for (int i = 0; i < 40; ++i) {
    int32_t high;
    if (hold(pin_, false) < 0 || (high = hold(pin_, true)) < 0) return false;
    b[i / 8] = uint8_t(b[i / 8] << 1 | (high > int32_t(kOneUs)));
  }
  return true;
}

std::optional<Dht::Measurement> Dht::read() {
  uint8_t b[5] = {};
  if (!frame(b) || uint8_t(b[0] + b[1] + b[2] + b[3]) != b[4]) return std::nullopt;
  if (type_ == Type::dht11) return Measurement{b[2] + b[3] / 10.0f, b[0] + b[1] / 10.0f};
  const int16_t t = int16_t((b[2] & 0x7F) << 8 | b[3]);
  return Measurement{(b[2] & 0x80 ? -t : t) / 10.0f, uint16_t(b[0] << 8 | b[1]) / 10.0f};
}

// A sensor that is still settling may miss the first start signal: one more try after its sampling
// period (2 s for the DHT22, 1 s for the DHT11) before begin() reports it missing.
bool Dht::begin() {
  if (pin_.begin() != vr::Err::Ok) return false;
  while (vr::micros() < kPowerUpUs) vr::delay_ms(10);
  if (read().has_value()) return true;
  vr::delay_ms(type_ == Type::dht11 ? 1000 : 2000);
  return read().has_value();
}
