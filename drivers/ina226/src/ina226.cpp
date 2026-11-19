#include "ina226.h"

// Registers (datasheet 7.6): 00h configuration, 01h shunt voltage (2.5 uV/LSB, signed),
// 02h bus voltage (1.25 mV/LSB), FEh manufacturer ID (5449h, "TI"), FFh die ID (2260h).
// Configuration 4527h: AVG = 010 (16), VBUSCT = VSHCT = 100 (1.1 ms), MODE = 111 (continuous).
static constexpr uint8_t kConfig = 0x00, kShunt = 0x01, kBus = 0x02, kMfr = 0xFE, kDie = 0xFF;
static constexpr uint16_t kConfigValue = 0x4527;

bool Ina226::reg16(uint8_t reg, uint16_t& v) {
  uint8_t b[2];
  if (dev_.read_reg(reg, b, 2) != vr::Err::Ok) return false;
  v = uint16_t(b[0] << 8 | b[1]);
  return true;
}

bool Ina226::begin() {
  uint16_t mfr = 0, die = 0;
  if (!reg16(kMfr, mfr) || mfr != 0x5449 || !reg16(kDie, die) || die != 0x2260) return false;
  const uint8_t w[3] = {kConfig, kConfigValue >> 8, kConfigValue & 0xFF};
  return dev_.write(w, 3) == vr::Err::Ok;
}

std::optional<Ina226::Measurement> Ina226::read() {
  uint16_t s = 0, b = 0;
  if (!reg16(kShunt, s) || !reg16(kBus, b)) return std::nullopt;
  float shunt_mv = float(int16_t(s)) * 0.0025f;
  float bus_v = float(b) * 0.00125f;
  float current_ma = shunt_mv / shunt_ohm_;
  return Measurement{bus_v, shunt_mv, current_ma, bus_v * current_ma};
}
