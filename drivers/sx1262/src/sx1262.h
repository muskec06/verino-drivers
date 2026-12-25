// SX1262 LoRa radio on SPI for Verino, written from the Semtech DS.SX1261-2 data sheet (rev. 1.2). Point to point packets of up to 255 bytes
// with an explicit header and a CRC; not LoRaWAN, no encryption: anyone in range reads and forges them.
// Both ends need the same frequency, spreading factor, bandwidth and network (sync word). Which channel, power and share of time on the air are
// allowed is the law of the place; nothing here enforces it.
#pragma once
#include <string.h>
#include <verino.h>

class Sx1262 {
 public:
  static constexpr const char* kName = "SX1262";
  enum class Bandwidth : uint8_t { khz62_5 = 3, khz125 = 4, khz250 = 5, khz500 = 6 };
  // Supply of the module's TCXO, which DIO3 feeds. none: the module has a crystal. The module's data sheet says which; with a TCXO that is not
  // named here begin() fails.
  enum class Tcxo : uint8_t { v1_6, v1_7, v1_8, v2_2, v2_4, v2_7, v3_0, v3_3, none = 0xFF };
  struct Config {
    uint32_t hz = 868100000;
    uint8_t sf = 7;                              // 5..12: each step about doubles the time on the air and adds 2.5 dB
    Bandwidth bw = Bandwidth::khz125;
    uint8_t cr = 5;                              // coding rate 4/5..4/8
    int8_t dbm = 14;                             // -9..22
    uint16_t preamble = 8;                       // symbols
    bool public_network = false;                 // the sync word: true as LoRaWAN has it
    Tcxo tcxo = Tcxo::none;
    bool dio2_switch = true;                     // DIO2 turns the antenna switch to TX, as on most modules
  };
  struct Packet {
    uint8_t size;                                // bytes stored
    int16_t rssi_dbm;
    float snr_db;
  };

  // reset may be left out: begin() then takes the chip as it is.
  Sx1262(vr::Spi& bus, vr::PinId cs, vr::PinId busy, vr::PinId dio1, vr::PinId reset, const Config& c)
      : dev_(bus, cs, vr::mhz(8)), busy_(busy, vr::Input), dio1_(dio1, vr::Input), reset_id_(reset), reset_(reset == vr::kNoPin ? cs : reset, vr::Output),
        c_(c) {}
  Sx1262(vr::Spi& bus, vr::PinId cs, vr::PinId busy, vr::PinId dio1, vr::PinId reset = vr::kNoPin) : Sx1262(bus, cs, busy, dio1, reset, Config{}) {}

  // up to 25 ms; false: no answer, or its clock does not start. After a failed call send() and listen() begin again by themselves.
  bool begin();
  bool send(const void* data, size_t n);         // waits until the packet is out: air_time_us(); then listens again if it did
  bool send(const char* text) { return send(text, strlen(text)); }
  bool start_send(const void* data, size_t n);   // returns at once; sent() tells. A received packet that nobody fetched is lost
  bool sent();                                   // true once, when the packet is out
  bool listen();                                 // from now on receive() finds packets
  bool listening();                              // asks the radio: false after it lost its power, then listen() again
  std::optional<Packet> receive(void* data, size_t capacity);   // does not wait; a longer packet is cut
  bool standby();                                // stops listening
  bool sleep();                                  // 0.6 uA with its settings kept (data sheet); the next call wakes it
  uint32_t air_time_us(size_t n) const;          // data sheet 6.1.4
  uint32_t crc_errors() const { return crc_errors_; }

 private:
  bool wait(uint32_t us = 10000);                // BUSY low
  bool cmd(const uint8_t* c, size_t n);
  template <class... B> bool op(B... b) { const uint8_t c[] = {uint8_t(b)...}; return cmd(c, sizeof c); }
  bool get(const uint8_t* c, size_t n, uint8_t* r, size_t rn);
  std::optional<uint16_t> flags();               // reads and clears them
  bool set_register(uint16_t at, uint8_t clear, uint8_t set);
  bool packet(uint8_t length);
  bool fail() { return ready_ = false; }
  bool ldro() const;
  vr::SpiDevice dev_;
  vr::Pin busy_, dio1_;
  vr::PinId reset_id_;
  vr::Pin reset_;
  Config c_;
  bool ready_ = false, listening_ = false, asleep_ = false;
  uint32_t crc_errors_ = 0;
};
