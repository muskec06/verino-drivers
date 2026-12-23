#include "eeprom24.h"

#include <string.h>

namespace {
constexpr size_t kChunk = 64;   // bytes in one bus transfer: 1.6 ms at 400 kHz, 6.4 ms at 100 kHz
}

// DS20001203Y section 7: START and the control byte for a write; the part acknowledges when the cycle is over.
bool Eeprom24::ready() { return dev_.write(nullptr, 0) == vr::Err::Ok; }

bool Eeprom24::wait_ready() {
  if (chip_.write_ms == 0) return true;
  const uint32_t t0 = vr::millis();
  while (!ready()) {
    if (vr::millis() - t0 > chip_.write_ms + 1u) return false;   // + 1: millis() may be about to step
    vr::delay_us(250);
  }
  return true;
}

bool Eeprom24::read(uint32_t at, uint8_t* data, size_t n) {
  if (!inside(at, n)) return false;
  while (n > 0) {
    const size_t k = n < kChunk ? n : kChunk;
    const uint8_t a[2] = {uint8_t(at >> 8), uint8_t(at)};
    if (dev_.write_read(a, 2, data, k) != vr::Err::Ok) return false;
    at += k; data += k; n -= k;
  }
  return true;
}

bool Eeprom24::write(uint32_t at, const uint8_t* data, size_t n) {
  if (!inside(at, n)) return false;
  uint8_t b[2 + kChunk];
  while (n > 0) {
    size_t k = n < kChunk ? n : kChunk;
    if (chip_.page) {   // past the page's end the part would wrap to the page's start (section 6.2)
      const size_t room = chip_.page - at % chip_.page;
      if (k > room) k = room;
    }
    b[0] = uint8_t(at >> 8);
    b[1] = uint8_t(at);
    memcpy(b + 2, data, k);
    if (dev_.write(b, 2 + k) != vr::Err::Ok || !wait_ready()) return false;
    at += k; data += k; n -= k;
  }
  return true;
}

bool Eeprom24::verify(uint32_t at, const uint8_t* data, size_t n) {
  if (!inside(at, n)) return false;
  uint8_t b[16];
  while (n > 0) {
    const size_t k = n < sizeof b ? n : sizeof b;
    if (!read(at, b, k) || memcmp(b, data, k) != 0) return false;
    at += k; data += k; n -= k;
  }
  return true;
}
