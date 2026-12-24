// MCP23S17 16-bit I/O expander on SPI for Verino, written from the Microchip datasheet
// (DS20001952C): the MCP23017's registers (bank 0) behind an SPI opcode 0100 A2 A1 A0 R/W (3.3.2).
// Pins 0..7 are GPA0..7, 8..15 are GPB0..7. 5 MHz, SPI mode 0 (the chip takes up to 10 MHz).
// Several chips may share one chip select with different A2..A0: begin() turns hardware addressing on.
#pragma once
#include <verino.h>

class Mcp23s17 {
 public:
  static constexpr const char* kName = "MCP23S17";
  enum class Mode : uint8_t { Input, InputPullup, Output };
  // Interrupt-on-change of an input pin (3.6): on every change, or while the pin is low / high
  // (compared with DEFVAL). INTF and INTCAP hold the first event until read_port() or captured() clears it.
  enum class Irq : uint8_t { Off, Change, WhileLow, WhileHigh };

  // hw_addr: 0..7, the levels on A2..A0.
  Mcp23s17(vr::Spi& bus, vr::PinId cs, uint8_t hw_addr = 0)
      : dev_(bus, cs, vr::mhz(5), vr::SpiMode0), op_(uint8_t(0x40 | (hw_addr & 7) << 1)) {}
  bool begin();                                  // hardware addressing on, all pins inputs; checks IOCON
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
  bool present();
  bool address();
  bool restore();
  bool put(uint8_t reg, uint16_t v);
  bool write_pair(uint8_t reg, uint16_t v);
  bool write_reg(uint8_t reg, uint8_t v, uint8_t op);
  std::optional<uint16_t> read_pair(uint8_t reg);
  vr::SpiDevice dev_;
  uint8_t op_, iocon_ = 0x08;
  uint16_t dir_ = 0xFFFF, pullup_ = 0, latch_ = 0, inten_ = 0, defval_ = 0, intcon_ = 0;
};
