// MAX31865 converter for platinum resistance sensors (PT100, PT1000) on SPI for Verino, written from the Maxim data sheet
// 19-6478. It converts on its own at about 50 or 60 results a second; read() fetches the latest one.
#pragma once
#include <verino.h>

class Max31865 {
 public:
  static constexpr const char* kName = "MAX31865";
  enum class Wires : uint8_t { Two, Three, Four };
  enum class Mains : uint8_t { Hz60, Hz50 };          // the notch of the input filter
  enum class Fault : uint8_t { None, Open, Short, Voltage };   // Voltage: an input is above VDD or below GND
  struct Measurement { float temperature_c, resistance_ohm; Fault fault; };   // numbers are valid with Fault::None

  // rref_ohm: the reference resistor on the board, mostly 430 for a PT100 and 4300 for a PT1000 (r0_ohm = 1000).
  Max31865(vr::Spi& bus, vr::PinId cs, float r0_ohm = 100, float rref_ohm = 430, Wires wires = Wires::Two,
           Mains mains = Mains::Hz50)
      : dev_(bus, cs, vr::mhz(4), vr::SpiMode1), r0_(r0_ohm), rref_(rref_ohm),
        config_(uint8_t(kRun | (wires == Wires::Three ? 0x10 : 0) | (mains == Mains::Hz50 ? 0x01 : 0))) {}
  bool begin();                        // sets it up (11 ms); the first result comes 67 ms later
  bool ready() const;                  // the first result since begin() is there
  std::optional<Measurement> read();   // waits for the first result, then never; sets the part up again after a loss of power

  static float temperature_c(float ratio);   // R / R0 of a platinum element after IEC 60751, -200 .. 850 C

 private:
  static constexpr uint8_t kRun = 0xC0;   // bias voltage and automatic conversions
  vr::SpiDevice dev_;
  float r0_, rref_;
  uint8_t config_;
  uint32_t started_ms_ = 0;
  bool running_ = false, first_ = false;
};
