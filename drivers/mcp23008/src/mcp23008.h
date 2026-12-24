// MCP23008 8-bit I/O expander on I2C for Verino, written from the Microchip datasheet (DS21919):
// the MCP23017's register set with one port (00h..0Ah). Pins 0..7 are GP0..GP7.
#pragma once
#include <verino.h>

class Mcp23008 {
 public:
  static constexpr const char* kName = "MCP23008";
  enum class Mode : uint8_t { Input, InputPullup, Output };
  // Interrupt-on-change of an input pin (1.6): on every change, or while the pin is low / high (DEFVAL).
  // INTF and INTCAP hold the first event until read_port() or captured() clears it.
  enum class Irq : uint8_t { Off, Change, WhileLow, WhileHigh };

  // addr: 0x20..0x27 (A0..A2 pins).
  explicit Mcp23008(vr::I2c& bus, uint8_t addr = 0x20) : dev_(bus, addr) {}
  bool begin();                                  // sequential addressing on, all pins inputs, no interrupts
  // A call that returns false is not lost: the driver writes modes, levels and interrupts again when the chip answers.
  bool mode(uint8_t pin, Mode m);
  bool write(uint8_t pin, bool level);           // output latch
  std::optional<bool> read(uint8_t pin);
  bool write_port(uint8_t value);
  std::optional<uint8_t> read_port();            // also clears a pending interrupt

  bool interrupt(uint8_t pin, Irq m);
  bool interrupt_output(bool open_drain, bool active_high = false);   // IOCON ODR / INTPOL
  std::optional<uint8_t> flags();                // INTF: the pins that interrupted
  std::optional<uint8_t> captured();             // INTCAP: the port when it happened; clears the interrupt

 private:
  bool put(uint8_t r, uint8_t v);
  bool restore();
  std::optional<uint8_t> get(uint8_t r);
  vr::I2cDevice dev_;
  uint8_t dir_ = 0xFF, pullup_ = 0, latch_ = 0, inten_ = 0, defval_ = 0, intcon_ = 0, iocon_ = 0;
  bool lost_ = false;   // the chip did not answer: it may have lost its power
};
