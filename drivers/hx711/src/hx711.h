// HX711 24-bit ADC for load cells, for Verino, written from the Avia Semiconductor HX711 datasheet.
// Two pins: PD_SCK (an output) and DOUT (an input). Channel A takes a load cell at gain 128 or 64, channel B a
// smaller signal at gain 32. read() returns the raw two's complement code; ratio_mv_v() turns it into the
// bridge's output in mV per volt of excitation (full scale is +-0.5 AVDD / gain, so AVDD drops out).
#pragma once
#include <verino.h>

class Hx711 {
 public:
  static constexpr const char* kName = "HX711";
  enum class Gain : uint8_t { a128 = 25, b32 = 26, a64 = 27 };   // PD_SCK pulses per read that select it next

  Hx711(vr::PinId sck, vr::PinId dout, Gain gain = Gain::a128)
      : sck_(sck, vr::Output), dout_(dout, vr::Input), gain_(Gain::a128), next_(gain) {}
  bool begin();                       // resets the chip and waits for its first conversion (500 ms at most)
  bool ready() const { return !dout_.read(); }   // DOUT low: a conversion is waiting
  std::optional<int32_t> read();      // waits up to 500 ms for a conversion; nullopt if none came
  void set_gain(Gain g);              // takes effect on the conversion after the next read (datasheet)
  Gain gain() const { return gain_; }   // the gain of the value read() returns next
  float ratio_mv_v(int32_t raw) const;  // bridge output in mV/V at the gain the code was read with
  void power_down();                  // PD_SCK high: the chip sleeps after 60 us
  void power_up();                    // PD_SCK low: the chip resets to channel A, gain 128, and settles

 private:
  int32_t shift_in();
  vr::Pin sck_, dout_;
  Gain gain_, next_;
};
