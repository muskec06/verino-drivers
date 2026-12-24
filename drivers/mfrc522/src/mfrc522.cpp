#include "mfrc522.h"

#include <string.h>

namespace {
constexpr uint8_t kCommand = 0x01, kComIrq = 0x04, kError = 0x06, kFifoData = 0x09, kFifoLevel = 0x0A,
                  kBitFraming = 0x0D, kTxControl = 0x14, kTxAsk = 0x15, kTMode = 0x2A, kTPrescaler = 0x2B,
                  kTReloadHi = 0x2C, kTReloadLo = 0x2D, kVersion = 0x37;
constexpr uint8_t kIdle = 0x00, kTransceive = 0x0C, kSoftReset = 0x0F;
constexpr uint8_t kPowerDown = 0x10, kRxIrq = 0x20, kTimerIrq = 0x01, kCollErr = 0x08, kBadFrame = 0x13;
constexpr uint8_t kMaxFrame = 9;   // SELECT: SEL, NVB, 4 bytes, BCC, CRC

// CRC_A (ISO/IEC 14443-3), low byte first.
void crc_a(const uint8_t* d, size_t n, uint8_t out[2]) {
  uint16_t c = 0x6363;
  for (size_t i = 0; i < n; ++i) {
    uint8_t b = uint8_t(d[i] ^ (c & 0xFF));
    b = uint8_t(b ^ (b << 4));
    c = uint16_t((c >> 8) ^ (b << 8) ^ (b << 3) ^ (b >> 4));
  }
  out[0] = uint8_t(c);
  out[1] = uint8_t(c >> 8);
}
}  // namespace

bool Mfrc522::Card::operator==(const Card& o) const { return size == o.size && memcmp(uid, o.uid, size) == 0; }

const char* Mfrc522::Card::hex(char (&out)[21]) const {
  for (uint8_t i = 0; i < size && i < sizeof uid; ++i) {
    out[2 * i] = "0123456789ABCDEF"[uid[i] >> 4];
    out[2 * i + 1] = "0123456789ABCDEF"[uid[i] & 15];
  }
  out[2 * (size < sizeof uid ? size : sizeof uid)] = 0;
  return out;
}

// SPI address byte (8.1.2.3): bit 7 read, bits 6..1 the register, bit 0 zero.
bool Mfrc522::wr(uint8_t reg, uint8_t v) {
  const uint8_t b[2] = {uint8_t(reg << 1), v};
  return dev_.write(b, 2) == vr::Err::Ok;
}

std::optional<uint8_t> Mfrc522::rd(uint8_t reg) {
  const uint8_t tx[2] = {uint8_t(0x80 | reg << 1), 0};
  uint8_t rx[2] = {};
  if (dev_.exchange(tx, rx, 2) != vr::Err::Ok) return std::nullopt;
  return rx[1];
}

std::optional<uint8_t> Mfrc522::version() { return rd(kVersion); }

// The timer (8.5) starts when a frame is sent and stops when an answer begins: (2 * 169 + 1) / 13.56 MHz = 25 us per
// count, 40 counts = 1 ms, the time after which HLTA counts as taken; a card begins to answer after 0.1 ms.
bool Mfrc522::begin() {
  if (!wr(kCommand, kSoftReset)) return false;
  const uint32_t t0 = vr::millis();
  for (;;) {                                  // PowerDown reads 1 until the chip has started (8.6.2)
    const auto c = rd(kCommand);
    if (!c) return false;
    if (!(*c & kPowerDown)) break;
    if (vr::millis() - t0 > 50) return false;   // an empty bus reads FFh
    vr::delay_us(100);
  }
  if (!wr(kTMode, 0x80) || !wr(kTPrescaler, 169) || !wr(kTReloadHi, 0) || !wr(kTReloadLo, 39) ||
      !wr(kTxAsk, 0x40))                      // Force100ASK: the modulation of type A
    return false;
  if (rd(kTPrescaler) != 169 || rd(kTxAsk) != 0x40) return false;   // a chip is there (SPI has no acknowledge)
  return antenna(true);
}

bool Mfrc522::antenna(bool on) {
  if (!wr(kTxControl, on ? 0x83 : 0x80)) return false;
  if (on) vr::delay_ms(6);                    // a card may take 5 ms of field before its first request (ISO/IEC 14443-3)
  return true;
}

// Sends n bytes, the last with `bits` bits (0: all eight), and receives into rx.
Mfrc522::Result Mfrc522::transceive(const uint8_t* tx, uint8_t n, uint8_t bits, uint8_t* rx, uint8_t cap, uint8_t& got) {
  uint8_t fifo[1 + kMaxFrame] = {uint8_t(kFifoData << 1)};
  memcpy(fifo + 1, tx, n);
  got = 0;
  if (!wr(kCommand, kIdle) || !wr(kComIrq, 0x7F) || !wr(kFifoLevel, 0x80) || dev_.write(fifo, 1u + n) != vr::Err::Ok ||
      !wr(kBitFraming, bits) || !wr(kCommand, kTransceive) || !wr(kBitFraming, uint8_t(0x80 | bits)))
    return Result::Error;
  const uint32_t t0 = vr::millis();
  uint8_t irq = 0;
  while (!(irq & (kRxIrq | kTimerIrq))) {     // the chip's timer ends the wait; the clock here only if the chip is gone
    vr::delay_us(100);                        // an answer takes 0.3 to 1.1 ms: leave the bus alone meanwhile
    const auto v = rd(kComIrq);
    if (!v || vr::millis() - t0 > 10) return Result::Error;
    irq = *v;
  }
  wr(kCommand, kIdle);                        // Transceive does not end by itself (10.3.1.8)
  if (!(irq & kRxIrq)) return Result::NoCard;
  const auto err = rd(kError), level = rd(kFifoLevel);
  if (!err || !level) return Result::Error;
  if (*err & kCollErr) return Result::Collision;
  if (*err & kBadFrame || *level == 0 || *level > cap) return Result::Error;
  uint8_t in[1 + kMaxFrame] = {}, out[1 + kMaxFrame] = {};
  memset(out, 0x80 | kFifoData << 1, *level);   // one address byte for each byte read, then 00h (8.1.2.1)
  if (dev_.exchange(out, in, 1u + *level) != vr::Err::Ok) return Result::Error;
  memcpy(rx, in + 1, *level);
  got = *level;
  return Result::Ok;
}

// ISO/IEC 14443-3 6.5.3: per cascade level the anticollision command returns four bytes and their XOR, SELECT with them
// returns SAK; its bit 3 says that the UID goes on at the next level, and the first of the four bytes was 88h then.
Mfrc522::Result Mfrc522::select(Card& card) {
  card.size = 0;
  for (uint8_t sel = 0x93; sel <= 0x97; sel += 2) {
    uint8_t f[9] = {sel, 0x20}, sak[3], got = 0;
    Result r = transceive(f, 2, 0, f + 2, 5, got);
    if (r != Result::Ok) return r == Result::NoCard ? Result::Error : r;   // it answered before
    if (got != 5 || (f[2] ^ f[3] ^ f[4] ^ f[5]) != f[6]) return Result::Error;
    f[1] = 0x70;
    crc_a(f, 7, f + 7);
    r = transceive(f, 9, 0, sak, 3, got);
    if (r != Result::Ok) return r == Result::NoCard ? Result::Error : r;
    uint8_t crc[2];
    crc_a(sak, 1, crc);
    if (got != 3 || crc[0] != sak[1] || crc[1] != sak[2]) return Result::Error;
    const bool more = sak[0] & 0x04;
    if (more != (f[2] == 0x88) || (more && sel == 0x97)) return Result::Error;
    const uint8_t n = more ? 3 : 4;
    memcpy(card.uid + card.size, f + (more ? 3 : 2), n);
    card.size = uint8_t(card.size + n);
    if (!more) {
      card.sak = sak[0];
      return Result::Ok;
    }
  }
  return Result::Error;
}

void Mfrc522::halt() {
  uint8_t f[4] = {0x50, 0x00}, rx[1], got = 0;
  crc_a(f, 2, f + 2);
  transceive(f, 4, 0, rx, 1, got);            // no answer is the good answer (ISO/IEC 14443-3 6.4.3)
}

std::optional<Mfrc522::Card> Mfrc522::read(Find find) {
  Card card;
  const uint8_t req = find == Find::New ? 0x26 : 0x52;   // REQA, WUPA: seven bits
  uint8_t atqa[2] = {}, got = 0;
  if (result_ == Result::Error) {             // a bad frame, or a chip without its settings: it lost its power
    const auto v = rd(kTPrescaler);
    if (v != 169 && (!v || *v == 0xFF || !begin())) return std::nullopt;   // FFh: an empty bus
  }
  result_ = transceive(&req, 1, 7, atqa, 2, got);
  if (result_ == Result::Ok && got != 2) result_ = Result::Error;
  if (result_ != Result::Ok) return std::nullopt;
  card.atqa = uint16_t(atqa[1] << 8 | atqa[0]);
  result_ = select(card);
  if (result_ != Result::Ok) return std::nullopt;
  halt();
  return card;
}
