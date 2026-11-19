#include "mcp4725.h"

// Fast mode write (datasheet figure 6-1): C2 C1 = 00, PD1 PD0 = 00 (normal), then D11..D0 in two
// bytes. Write DAC register and EEPROM (figure 6-2): C2 C1 C0 = 011 -> 60h, D11..D4, D3..D0 << 4.
// Read (figure 6-3): status (bit 7 RDY/BSY: 1 = EEPROM write done), DAC D11..D4, D3..D0 << 4,
// EEPROM (PD1 PD0 in bits 6-5, D11..D8), EEPROM D7..D0.
bool Mcp4725::begin() {
  uint8_t r[5];
  if (dev_.read(r, 5) != vr::Err::Ok) return false;
  eeprom_ = uint16_t((r[3] & 0x0F) << 8 | r[4]);
  return true;
}

bool Mcp4725::write(uint16_t code) {
  if (code > 4095) return false;
  const uint8_t b[2] = {uint8_t(code >> 8), uint8_t(code)};
  return dev_.write(b, 2) == vr::Err::Ok;
}

bool Mcp4725::write_mv(float mv) {
  if (!(mv > 0.0f)) return write(0);   // also NaN
  float code = mv * 4096.0f / float(vdd_mv_) + 0.5f;
  return write(code >= 4095.0f ? 4095 : uint16_t(code));
}

bool Mcp4725::store(uint16_t code) {
  if (code > 4095) return false;
  const uint8_t b[3] = {0x60, uint8_t(code >> 4), uint8_t(code << 4)};
  if (dev_.write(b, 3) != vr::Err::Ok) return false;
  for (int i = 0; i < 10; ++i) {   // EEPROM write time 25 ms typ., 50 ms max (table 1-1)
    vr::delay_ms(5);
    uint8_t s = 0;
    if (dev_.read(&s, 1) != vr::Err::Ok) return false;
    if (s & 0x80) { eeprom_ = code; return true; }
  }
  return false;
}
