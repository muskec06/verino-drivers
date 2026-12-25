#include "w25q.h"

#include <string.h>

// Instructions (data sheet table 8.1.2) and maximum times (9.6: tPP, tSE, tBE2, tCE).
static constexpr uint8_t kWriteEnable = 0x06, kReadStatus = 0x05, kRead = 0x03, kProgram = 0x02, kEraseSector = 0x20, kEraseBlock = 0xD8,
                         kEraseChip = 0xC7, kWake = 0xAB, kId = 0x9F;
static constexpr uint8_t kBusy = 0x01, kLatch = 0x02;   // status register 1
static constexpr uint32_t kPage = 256, kChunk = 128, kProgramMs = 3, kSectorMs = 400, kBlockMs = 2000, kChipMsPerMiB = 12500;

bool W25q::status(uint8_t& s) { return dev_.write_read(&kReadStatus, 1, &s, 1) == vr::Err::Ok && s != 0xFF; }   // FFh: nothing drives the line

bool W25q::ready() {
  uint8_t s = 0;
  return size_ && status(s) && !(s & kBusy);
}

bool W25q::wait_ready(uint32_t ms) {
  const uint32_t t0 = vr::millis();
  for (uint8_t s = 0;;) {
    if (!status(s)) return false;
    if (!(s & kBusy)) return true;
    if (vr::millis() - t0 > ms + 1u) return false;   // + 1: millis() may be about to step
    if (ms > 10) vr::delay_ms(1);
    else vr::delay_us(50);
  }
}

bool W25q::begin() {
  size_ = 0;
  vr::delay_ms(5);                     // tPUW: no write is taken earlier after power-up
  if (dev_.write(&kWake, 1) != vr::Err::Ok) return false;
  vr::delay_us(5);                     // tRES1
  uint8_t id[3] = {};                  // EFh, 40h or 70h (the /HOLD and quad variants), log2 of the size
  if (dev_.write_read(&kId, 1, id, 3) != vr::Err::Ok || id[0] != 0xEF || (id[1] != 0x40 && id[1] != 0x70)) return false;
  if (id[2] < 0x14 || id[2] > 0x18) return false;   // larger parts need a fourth address byte
  size_ = uint32_t(1) << id[2];
  return true;
}

bool W25q::write_enable() {
  uint8_t s = 0;
  return dev_.write(&kWriteEnable, 1) == vr::Err::Ok && status(s) && (s & (kLatch | kBusy)) == kLatch;
}

bool W25q::read(uint32_t at, uint8_t* data, size_t n) {
  if (!inside(at, n) || !wait_ready(kProgramMs)) return false;
  const uint8_t c[4] = {kRead, uint8_t(at >> 16), uint8_t(at >> 8), uint8_t(at)};
  return n == 0 || dev_.write_read(c, 4, data, n) == vr::Err::Ok;
}

bool W25q::write(uint32_t at, const uint8_t* data, size_t n) {
  if (!inside(at, n)) return false;
  uint8_t b[4 + kChunk];
  while (n > 0) {
    const size_t room = kPage - at % kPage;   // past the page's end the part would wrap to the page's start (8.2.13)
    size_t k = n < kChunk ? n : size_t(kChunk);
    if (k > room) k = room;
    b[0] = kProgram;
    b[1] = uint8_t(at >> 16);
    b[2] = uint8_t(at >> 8);
    b[3] = uint8_t(at);
    memcpy(b + 4, data, k);
    if (!write_enable() || dev_.write(b, 4 + k) != vr::Err::Ok || !wait_ready(kProgramMs)) return false;
    at += k; data += k; n -= k;
  }
  return true;
}

bool W25q::erase(uint32_t at, size_t n) {
  if (!inside(at, n) || at % kSector || n % kSector) return false;
  while (n > 0) {
    const bool block = at % kBlock == 0 && n >= kBlock;
    const uint8_t c[4] = {block ? kEraseBlock : kEraseSector, uint8_t(at >> 16), uint8_t(at >> 8), uint8_t(at)};
    if (!write_enable() || dev_.write(c, 4) != vr::Err::Ok || !wait_ready(block ? kBlockMs : kSectorMs)) return false;
    const uint32_t k = block ? kBlock : kSector;
    at += k; n -= k;
  }
  return true;
}

bool W25q::erase_all() {
  return inside(0, 0) && write_enable() && dev_.write(&kEraseChip, 1) == vr::Err::Ok && wait_ready((size_ >> 20) * kChipMsPerMiB);
}

bool W25q::verify(uint32_t at, const uint8_t* data, size_t n) {
  if (!inside(at, n)) return false;
  uint8_t b[16];
  while (n > 0) {
    const size_t k = n < sizeof b ? n : sizeof b;
    if (!read(at, b, k) || memcmp(b, data, k) != 0) return false;
    at += k; data += k; n -= k;
  }
  return true;
}
