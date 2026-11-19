#include "aht20.h"

// Datasheet section 7.4: status byte bit 7 = busy, bit 3 = calibration enabled. If the
// calibration bit is clear, send BEh 08h 00h (initialise) and wait 10 ms. Measurement: ACh 33h 00h,
// wait 80 ms, read 7 bytes: status, humidity (20 bit), temperature (20 bit), CRC-8 (x^8+x^5+x^4+1,
// init FFh). RH = S_RH / 2^20 * 100 %, T = S_T / 2^20 * 200 - 50 C (section 8).
static constexpr uint8_t kBusy = 0x80, kCalibrated = 0x08;

static uint8_t crc8(const uint8_t* d, size_t n) {
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < n; ++i) {
    crc ^= d[i];
    for (int b = 0; b < 8; ++b) crc = crc & 0x80 ? uint8_t(crc << 1 ^ 0x31) : uint8_t(crc << 1);
  }
  return crc;
}

std::optional<uint8_t> Aht20::status() {
  uint8_t s = 0;
  if (dev_.read(&s, 1) != vr::Err::Ok) return std::nullopt;
  return s;
}

bool Aht20::begin() {
  vr::delay_ms(40);   // power-on time before the first command (7.4 step 1)
  auto s = status();
  if (!s) return false;
  if (*s & kCalibrated) return true;
  static const uint8_t init[] = {0xBE, 0x08, 0x00};
  if (dev_.write(init, 3) != vr::Err::Ok) return false;
  vr::delay_ms(10);
  s = status();
  return s && (*s & kCalibrated);
}

std::optional<Aht20::Measurement> Aht20::read() {
  static const uint8_t trigger[] = {0xAC, 0x33, 0x00};
  if (dev_.write(trigger, 3) != vr::Err::Ok) return std::nullopt;
  vr::delay_ms(80);
  uint8_t b[7];
  if (dev_.read(b, 7) != vr::Err::Ok || (b[0] & kBusy) || crc8(b, 6) != b[6]) return std::nullopt;
  uint32_t h = uint32_t(b[1]) << 12 | uint32_t(b[2]) << 4 | b[3] >> 4;
  uint32_t t = uint32_t(b[3] & 0x0F) << 16 | uint32_t(b[4]) << 8 | b[5];
  return Measurement{float(t) / 1048576.0f * 200.0f - 50.0f, float(h) / 1048576.0f * 100.0f};
}
