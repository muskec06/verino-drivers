// MFRC522 13.56 MHz contactless reader (the RC522 breakout) on SPI for Verino, written from the NXP MFRC522 data sheet
// (rev. 3.9). Reads the UID of ISO/IEC 14443 type A cards (MIFARE Classic, NTAG, Ultralight): 4, 7 or 10 bytes.
// SPI mode 0, 4 MHz (the chip takes up to 10 MHz). RST (NRSTPD) goes to 3V3; IRQ is not used.
// One card at a time: two in the field are reported as a collision. A UID is not a secret and can be copied.
#pragma once
#include <verino.h>

class Mfrc522 {
 public:
  static constexpr const char* kName = "MFRC522";
  struct Card {
    uint8_t uid[10] = {};
    uint8_t size = 0;        // 4, 7 or 10
    uint8_t sak = 0;         // card type: 08h MIFARE Classic 1K, 00h NTAG21x
    uint16_t atqa = 0;       // 0004h MIFARE Classic 1K with 4 bytes, 0044h NTAG21x
    bool operator==(const Card& o) const;       // the same UID
    bool operator!=(const Card& o) const { return !(*this == o); }
    const char* hex(char (&out)[21]) const;     // "04A1B2C3"
  };
  // What the last read() met. Error: a damaged answer (a card at the edge of the field), or no reader.
  enum class Result : uint8_t { Ok, NoCard, Collision, Error };
  enum class Find : uint8_t { Any, New };       // New: not a card that read() already returned and that stayed

  Mfrc522(vr::Spi& bus, vr::PinId cs) : dev_(bus, cs, vr::mhz(4), vr::SpiMode0) {}
  bool begin();                                 // soft reset, timer, antenna on
  // The card in the field, or nothing; about 6 ms with a card (the SPI bus included), 2 ms without.
  // The card is put to sleep after it (HLTA), so the next read(Find::Any) finds it again while it stays.
  std::optional<Card> read(Find find = Find::Any);
  Result result() const { return result_; }
  bool antenna(bool on);                        // off: no field, cards lose their power; on: waits until they are ready
  std::optional<uint8_t> version();             // 91h, 92h; copies of the chip answer other values

 private:
  bool wr(uint8_t reg, uint8_t v);
  std::optional<uint8_t> rd(uint8_t reg);
  Result transceive(const uint8_t* tx, uint8_t n, uint8_t bits, uint8_t* rx, uint8_t cap, uint8_t& got);
  Result select(Card& card);
  void halt();
  vr::SpiDevice dev_;
  Result result_ = Result::NoCard;
};
