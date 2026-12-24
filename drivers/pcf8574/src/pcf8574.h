// PCF8574 / PCF8574A 8-bit quasi-bidirectional I/O expander on I2C for Verino, written from the
// NXP datasheet (PCF8574_PCF8574A rev. 5). A pin written high is a weak pull-up and can be read
// as an input; a pin written low sinks current.
#pragma once
#include <verino.h>

class Pcf8574 {
 public:
  static constexpr const char* kName = "PCF8574";
  // addr: 0x20..0x27 (PCF8574) or 0x38..0x3F (PCF8574A), A0..A2 pins.
  explicit Pcf8574(vr::I2c& bus, uint8_t addr = 0x20) : dev_(bus, addr) {}
  bool begin();                          // all pins high (inputs with pull-up), like at power-on
  // A write that returns false is not lost: the driver writes the port again when the chip answers.
  bool write(uint8_t value);             // all eight pins
  bool write(uint8_t pin, bool level);   // one pin; the others keep their last written state
  std::optional<uint8_t> read();         // pin levels
  std::optional<bool> read(uint8_t pin);

 private:
  vr::I2cDevice dev_;
  uint8_t out_ = 0xFF;
  bool lost_ = false;   // the chip did not answer: it may have lost its power
};
