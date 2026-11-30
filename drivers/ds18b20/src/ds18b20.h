// DS18B20 1-Wire temperature sensor for Verino, written from the Maxim DS18B20 datasheet (one sensor on the line,
// external power). The line needs a 4.7 k pull-up to 3.3 V; the pin runs in vr::OpenDrain mode.
#pragma once
#include <verino.h>

class Ds18b20 {
 public:
  static constexpr const char* kName = "DS18B20";
  struct Measurement { float temperature_c; };

  explicit Ds18b20(vr::PinId data) : pin_(data, vr::OpenDrain) {}
  bool begin();                        // presence pulse, ROM (family 28h, CRC) read back
  bool trigger();                      // start a conversion (750 ms at 12 bits)
  bool ready();                        // true when the conversion has ended
  std::optional<Measurement> read();   // blocking: trigger, wait (at most 1 s), read the scratchpad (CRC checked)
  std::optional<Measurement> fetch();  // the last result from the scratchpad, after ready()
  const uint8_t* rom() const { return rom_; }

 private:
  bool reset();
  void write_byte(uint8_t b);
  uint8_t read_byte();
  bool read_bit();
  vr::Pin pin_;
  uint8_t rom_[8] = {};
};
