// MCP23017 16-bit I/O expander on I2C for Verino, written from the Microchip datasheet
// (DS20001952C), register bank 0 (IOCON.BANK = 0, the power-on setting). Pins 0..7 are GPA0..7,
// 8..15 are GPB0..7.
#pragma once
#include <verino.h>

class Mcp23017 {
 public:
  static constexpr const char* kName = "MCP23017";
  enum class Mode : uint8_t { Input, InputPullup, Output };
  // Interrupt-on-change of an input pin (3.6): on every change, or while the pin is low / high
  // (compared with DEFVAL). INTF and INTCAP hold the first event until read_port() or captured() clears it.
  enum class Irq : uint8_t { Off, Change, WhileLow, WhileHigh };

  // addr: 0x20..0x27 (A0..A2 pins).
  explicit Mcp23017(vr::I2c& bus, uint8_t addr = 0x20) : dev_(bus, addr) {}
  bool begin();                                  // sequential addressing on, all pins inputs
  // A call that returns false is not lost: the driver writes modes, levels and interrupts again when the chip answers.
  bool mode(uint8_t pin, Mode m);
  bool write(uint8_t pin, bool level);           // output latch
  std::optional<bool> read(uint8_t pin);
  bool write_port(uint16_t value);               // GPB << 8 | GPA
  std::optional<uint16_t> read_port();         // also clears pending interrupts (3.6.4)

  bool interrupt(uint8_t pin, Irq m);
  // IOCON (3.5.6): mirror = INTA and INTB both show either port; open_drain wins over active_high.
  bool interrupt_output(bool mirror, bool open_drain, bool active_high = false);
  std::optional<uint16_t> flags();               // INTF, GPB << 8 | GPA: the pins that interrupted
  std::optional<uint16_t> captured();            // INTCAP: the ports when it happened; clears the interrupt

 private:
  bool put(uint8_t reg, uint16_t v);
  bool restore();
  vr::I2cDevice dev_;
  std::optional<uint16_t> read_pair(uint8_t reg);
  uint16_t dir_ = 0xFFFF, pullup_ = 0, latch_ = 0, inten_ = 0, defval_ = 0, intcon_ = 0;
  uint8_t iocon_ = 0;
  bool lost_ = false;   // the chip did not answer: it may have lost its power
};
