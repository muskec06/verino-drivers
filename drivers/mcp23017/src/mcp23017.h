// MCP23017 16-bit I/O expander on I2C for Verino, written from the Microchip datasheet
// (DS20001952C), register bank 0 (IOCON.BANK = 0, the power-on setting). Pins 0..7 are GPA0..7,
// 8..15 are GPB0..7.
#pragma once
#include <verino.h>

class Mcp23017 {
 public:
  static constexpr const char* kName = "MCP23017";
  enum class Mode : uint8_t { Input, InputPullup, Output };

  // addr: 0x20..0x27 (A0..A2 pins).
  explicit Mcp23017(vr::I2c& bus, uint8_t addr = 0x20) : dev_(bus, addr) {}
  bool begin();                                  // sequential addressing on, all pins inputs
  bool mode(uint8_t pin, Mode m);
  bool write(uint8_t pin, bool level);           // output latch
  std::optional<bool> read(uint8_t pin);
  bool write_port(uint16_t value);               // GPB << 8 | GPA
  std::optional<uint16_t> read_port();

 private:
  bool write_pair(uint8_t reg, uint16_t v);
  vr::I2cDevice dev_;
  uint16_t dir_ = 0xFFFF, pullup_ = 0, latch_ = 0;
};
