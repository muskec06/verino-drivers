#include "ds18b20.h"

// 1-Wire timing (DS18B20 datasheet, 1-Wire signaling): reset low >= 480 us, presence 15-60 us after the release
// for 60-240 us; write 1: low 1-15 us; write 0: low 60-120 us; read: low >= 1 us, sample within 15 us of the fall;
// slots >= 60 us with >= 1 us recovery. ROM: 33h read ROM (family 28h, 48-bit serial, CRC), CCh skip ROM;
// functions: 44h convert T (read slots give 0 until done), BEh read scratchpad (9 bytes, byte 8 = CRC).
// Temperature: signed 16-bit, 1/16 C at 12 bits (default resolution at power-up).
// vr::delay_us(n) may end up to 1 us short (microsecond clock), so the minimum lows get a margin: reset 500 us,
// write 0 65 us (both well inside the datasheet windows).
static constexpr uint32_t kConvMaxMs = 1000;

static uint8_t crc8(const uint8_t* d, int n) {   // Dallas/Maxim CRC-8: x^8 + x^5 + x^4 + 1, LSB first
  uint8_t crc = 0;
  for (int i = 0; i < n; ++i) {
    uint8_t b = d[i];
    for (int k = 0; k < 8; ++k, b >>= 1) crc = ((crc ^ b) & 1) ? (crc >> 1) ^ 0x8C : crc >> 1;
  }
  return crc;
}

bool Ds18b20::reset() {
  bool present;
  pin_.low();
  vr::delay_us(500);
  {
    vr::NoIrq quiet;
    pin_.high();
    vr::delay_us(70);
    present = !pin_.read();
  }
  vr::delay_us(410);
  return present;
}

void Ds18b20::write_byte(uint8_t b) {
  for (int i = 0; i < 8; ++i, b >>= 1) {
    vr::NoIrq quiet;
    pin_.low();
    vr::delay_us(b & 1 ? 6 : 65);
    pin_.high();
    vr::delay_us(b & 1 ? 64 : 5);
  }
}

bool Ds18b20::read_bit() {
  bool bit;
  vr::NoIrq quiet;
  pin_.low();
  vr::delay_us(3);
  pin_.high();
  vr::delay_us(9);
  bit = pin_.read();
  vr::delay_us(53);
  return bit;
}

uint8_t Ds18b20::read_byte() {
  uint8_t b = 0;
  for (int i = 0; i < 8; ++i) b = uint8_t(b >> 1 | (read_bit() ? 0x80 : 0));
  return b;
}

bool Ds18b20::begin() {
  if (pin_.begin() != vr::Err::Ok || !reset()) return false;
  write_byte(0x33);
  for (auto& b : rom_) b = read_byte();
  return rom_[0] == 0x28 && crc8(rom_, 7) == rom_[7];
}

bool Ds18b20::trigger() {
  if (!reset()) return false;
  write_byte(0xCC);
  write_byte(0x44);
  return true;
}

bool Ds18b20::ready() { return read_bit(); }

std::optional<Ds18b20::Measurement> Ds18b20::fetch() {
  uint8_t s[9];
  if (!reset()) return std::nullopt;
  write_byte(0xCC);
  write_byte(0xBE);
  for (auto& b : s) b = read_byte();
  if (crc8(s, 8) != s[8]) return std::nullopt;
  return Measurement{int16_t(uint16_t(s[1] << 8 | s[0])) / 16.0f};
}

std::optional<Ds18b20::Measurement> Ds18b20::read() {
  if (!trigger()) return std::nullopt;
  for (uint32_t t = 0; !ready(); t += 10) {
    if (t >= kConvMaxMs) return std::nullopt;
    vr::delay_ms(10);
  }
  return fetch();
}
