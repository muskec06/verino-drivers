// ADS1220 24-bit ADC with 4 inputs and a gain of up to 128 on SPI for Verino, written from the TI data sheet (SBAS501D).
// Single conversions; the DRDY pin is not needed.
#pragma once
#include <verino.h>

class Ads1220 {
 public:
  static constexpr const char* kName = "ADS1220";
  enum class Gain : uint8_t { x1, x2, x4, x8, x16, x32, x64, x128 };
  enum class Rate : uint8_t { sps20, sps45, sps90, sps175, sps330, sps600, sps1000 };   // sps20 also rejects 50 and 60 Hz
  enum class Reference : uint8_t { Internal, Pins, Inputs, Supply };   // 2.048 V; REFP0/REFN0; AIN0/AIN3; AVDD
  enum class Pair : uint8_t { a0a1, a0a2, a0a3, a1a2, a1a3, a2a3, a1a0, a3a2 };

  // vref_mv: the voltage of the reference, 2048 for the internal one. The input range is vref_mv / gain.
  Ads1220(vr::Spi& bus, vr::PinId cs, Gain gain = Gain::x1, Rate rate = Rate::sps20, Reference ref = Reference::Internal,
          float vref_mv = 2048)
      : dev_(bus, cs, vr::mhz(4), vr::SpiMode1), gain_(gain), rate_(rate), ref_(ref), vref_mv_(vref_mv) {}
  bool begin();                                   // resets it, writes and reads back the configuration
  std::optional<float> read_mv(uint8_t channel);  // AINn against AVSS, gain x1, x2 or x4 only; blocks 53 ms at sps20
  std::optional<float> read_diff_mv(Pair pair);   // between two inputs, 0.2 V away from the supplies when the gain is above x4
  std::optional<int32_t> read_raw(Pair pair);     // -8388608 .. 8388607: for bridges and other ratios
  std::optional<float> temperature_c();           // of the chip, 0.03 C per step

 private:
  std::optional<int32_t> convert(uint8_t mux, bool sensor);
  float mv(int32_t code) const { return float(code) * vref_mv_ / float(1u << uint8_t(gain_)) / 8388608.0f; }
  vr::SpiDevice dev_;
  Gain gain_;
  Rate rate_;
  Reference ref_;
  float vref_mv_;
};
