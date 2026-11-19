// ADS1115 16-bit 4-channel ADC on I2C for Verino, written from the TI datasheet (SBAS444D).
// Single-shot conversions at 128 samples/s, comparator off.
#pragma once
#include <verino.h>

class Ads1115 {
 public:
  static constexpr const char* kName = "ADS1115";
  // Full-scale range of the programmable gain amplifier (PGA). Inputs must stay within
  // GND - 0.3 V .. VDD + 0.3 V whatever the range.
  enum class Range : uint8_t { mv6144, mv4096, mv2048, mv1024, mv512, mv256 };

  // addr: 0x48 (ADDR to GND), 0x49 (VDD), 0x4A (SDA), 0x4B (SCL).
  explicit Ads1115(vr::I2c& bus, uint8_t addr = 0x48, Range range = Range::mv2048) : dev_(bus, addr), range_(range) {}
  bool begin();                             // writes and reads back the configuration
  std::optional<float> read_mv(uint8_t channel);       // AINn against GND, blocks ~8 ms
  std::optional<float> read_diff_mv(uint8_t pair);     // 0: AIN0-AIN1, 1: AIN0-AIN3, 2: AIN1-AIN3, 3: AIN2-AIN3

 private:
  std::optional<float> convert(uint8_t mux);
  bool write16(uint8_t reg, uint16_t v);
  bool read16(uint8_t reg, uint16_t& v);
  vr::I2cDevice dev_;
  Range range_;
};
