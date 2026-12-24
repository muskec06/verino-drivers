// PCA9555 (NXP) / TCA9555 (TI) 16-bit I/O expander on I2C for Verino, written from the NXP PCA9555
// product data sheet; the TCA9555 has the same registers. A command byte selects one of four register
// pairs (input, output, polarity inversion, configuration); a two-byte transfer covers port 0 then
// port 1. Pins 0..7 are P00..P07, 8..15 are P10..P17. The I/Os have the chip's own pull-ups to VDD.
// INT (open drain, active low) goes low when an input changes; reading the port releases it.
#pragma once
#include <verino.h>

class Pca9555 {
 public:
  static constexpr const char* kName = "PCA9555";
  enum class Mode : uint8_t { Input, Output };

  // addr: 0x20..0x27 (A0..A2 pins).
  explicit Pca9555(vr::I2c& bus, uint8_t addr = 0x20) : dev_(bus, addr) {}
  bool begin();                                  // outputs latched low, every pin an input, no inversion
  // A call that returns false is not lost: the driver writes modes and levels again when the chip answers.
  bool mode(uint8_t pin, Mode m);
  bool write(uint8_t pin, bool level);           // output register
  std::optional<bool> read(uint8_t pin);
  bool write_port(uint16_t value);               // P1x << 8 | P0x
  std::optional<uint16_t> read_port();           // the pin levels; also releases INT

 private:
  bool put(uint8_t cmd, uint16_t v);
  bool restore();
  vr::I2cDevice dev_;
  uint16_t dir_ = 0xFFFF, latch_ = 0;
  bool lost_ = false;   // the chip did not answer: it may have lost its power
};
