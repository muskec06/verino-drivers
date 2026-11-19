#include "ads1115.h"

// Registers (datasheet 9.6): 00h conversion, 01h config, MSB first.
// Config (9.6.3): OS bit 15 (write 1: start; read 1: idle), MUX 14-12 (000..011 differential pairs,
// 100..111 AIN0..AIN3 against GND), PGA 11-9 (000 = 6.144 V .. 101 = 0.256 V), MODE bit 8
// (1 = single shot), DR 7-5 (100 = 128 SPS), COMP_QUE 1-0 (11 = comparator off).
static constexpr uint8_t kConversion = 0x00, kConfig = 0x01;
static constexpr uint16_t kOs = 0x8000, kSingle = 0x0100, kDr128 = 0x0080, kCompOff = 0x0003;
static constexpr float kFsrMv[] = {6144.0f, 4096.0f, 2048.0f, 1024.0f, 512.0f, 256.0f};

bool Ads1115::write16(uint8_t reg, uint16_t v) {
  const uint8_t b[3] = {reg, uint8_t(v >> 8), uint8_t(v)};
  return dev_.write(b, 3) == vr::Err::Ok;
}

bool Ads1115::read16(uint8_t reg, uint16_t& v) {
  uint8_t b[2];
  if (dev_.read_reg(reg, b, 2) != vr::Err::Ok) return false;
  v = uint16_t(b[0] << 8 | b[1]);
  return true;
}

static uint16_t config(uint8_t mux, uint8_t pga) {
  return uint16_t(mux << 12 | pga << 9) | kSingle | kDr128 | kCompOff;
}

bool Ads1115::begin() {
  const uint16_t want = config(0b100, uint8_t(range_));   // idle, AIN0, chosen range
  uint16_t back = 0;
  return write16(kConfig, want) && read16(kConfig, back) && (back & ~kOs) == want;
}

std::optional<float> Ads1115::convert(uint8_t mux) {
  if (!write16(kConfig, kOs | config(mux, uint8_t(range_)))) return std::nullopt;
  // 128 SPS: 7.8 ms per conversion (+10 % oscillator tolerance); poll OS until idle.
  vr::delay_ms(8);
  for (int i = 0; i < 5; ++i) {
    uint16_t c = 0;
    if (!read16(kConfig, c)) return std::nullopt;
    if (c & kOs) {
      uint16_t raw = 0;
      if (!read16(kConversion, raw)) return std::nullopt;
      return float(int16_t(raw)) * kFsrMv[uint8_t(range_)] / 32768.0f;
    }
    vr::delay_ms(1);
  }
  return std::nullopt;   // no conversion finished: wrong chip or stuck
}

std::optional<float> Ads1115::read_mv(uint8_t channel) {
  if (channel > 3) return std::nullopt;
  return convert(uint8_t(0b100 | channel));
}

std::optional<float> Ads1115::read_diff_mv(uint8_t pair) {
  if (pair > 3) return std::nullopt;
  return convert(pair);
}
