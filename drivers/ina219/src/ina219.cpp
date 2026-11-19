#include "ina219.h"

// Registers (datasheet 8.6): 00h configuration, 01h shunt voltage, 02h bus voltage.
// Configuration 399Fh: BRNG = 1 (32 V), PG = 11 (/8, +-320 mV), BADC = SADC = 0011 (12 bit),
// MODE = 111 (shunt and bus, continuous) -- the power-on value, written to undo earlier changes.
static constexpr uint8_t kConfig = 0x00, kShunt = 0x01, kBus = 0x02;
static constexpr uint16_t kConfigValue = 0x399F;

bool Ina219::reg16(uint8_t reg, uint16_t& v) {
  uint8_t b[2];
  if (dev_.read_reg(reg, b, 2) != vr::Err::Ok) return false;
  v = uint16_t(b[0] << 8 | b[1]);   // MSB first
  return true;
}

bool Ina219::begin() {
  const uint8_t w[3] = {kConfig, kConfigValue >> 8, kConfigValue & 0xFF};
  uint16_t back = 0;
  return dev_.write(w, 3) == vr::Err::Ok && reg16(kConfig, back) && back == kConfigValue;
}

// Shunt voltage: signed, 10 uV per LSB (8.6.3.1). Bus voltage: bits 15-3, 4 mV per LSB; bit 0
// (OVF) means the power or current calculation overflowed (8.6.3.2).
std::optional<Ina219::Measurement> Ina219::read() {
  uint16_t s = 0, b = 0;
  if (!reg16(kShunt, s) || !reg16(kBus, b)) return std::nullopt;
  float shunt_mv = float(int16_t(s)) * 0.01f;
  float bus_v = float(b >> 3) * 0.004f;
  float current_ma = shunt_mv / shunt_ohm_;
  return Measurement{bus_v, shunt_mv, current_ma, bus_v * current_ma};
}
