#include "sht3x.h"

// Commands are 16 bit, MSB first (datasheet 4.3): 2400h single shot, high repeatability, clock
// stretching off (max 15.5 ms, table 4); F32Dh read status. Every 16-bit word is followed by
// CRC-8 0x31, init FFh (4.12). T = -45 + 175 * S_T / 65535, RH = 100 * S_RH / 65535 (4.13).
static uint8_t crc8(const uint8_t* d) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < 2; ++i) {
    crc ^= d[i];
    for (int b = 0; b < 8; ++b) crc = crc & 0x80 ? uint8_t(crc << 1 ^ 0x31) : uint8_t(crc << 1);
  }
  return crc;
}

bool Sht3x::begin() {
  static const uint8_t cmd[] = {0xF3, 0x2D};
  uint8_t r[3];
  return dev_.write(cmd, 2) == vr::Err::Ok && dev_.read(r, 3) == vr::Err::Ok && crc8(r) == r[2];
}

std::optional<Sht3x::Measurement> Sht3x::read() {
  static const uint8_t cmd[] = {0x24, 0x00};
  if (dev_.write(cmd, 2) != vr::Err::Ok) return std::nullopt;
  vr::delay_ms(16);
  uint8_t r[6];
  if (dev_.read(r, 6) != vr::Err::Ok || crc8(r) != r[2] || crc8(r + 3) != r[5]) return std::nullopt;
  float t = float(uint16_t(r[0] << 8 | r[1]));
  float h = float(uint16_t(r[3] << 8 | r[4]));
  return Measurement{-45.0f + 175.0f * t / 65535.0f, 100.0f * h / 65535.0f};
}
