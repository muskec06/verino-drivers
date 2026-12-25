// MAX17048 (one Li+ cell) and MAX17049 (two) fuel gauge on I2C for Verino, written from the Maxim data sheet 19-6171.
#pragma once
#include <verino.h>

class Max17048 {
 public:
  static constexpr const char* kName = "MAX17048";
  struct Measurement { float voltage_v, charge_pct, rate_pct_h; };   // rate above 0 while charging

  // cells: 1 for a MAX17048, 2 for a MAX17049 (voltage_v is then the whole pack's). The address is always 0x36.
  explicit Max17048(vr::I2c& bus, uint8_t cells = 1) : dev_(bus, 0x36), cells_(cells) {}
  bool begin();                        // checks its version and its settings
  bool ready();                        // the first state of charge since the gauge got its power is there (1 s)
  std::optional<Measurement> read();   // the latest values; none before ready()

  // The ALRT pin goes low, and low_battery() is true, once the charge falls to less than pct (1 .. 32). Kept over a loss of power.
  bool set_low_alert(uint8_t pct);
  std::optional<bool> low_battery();   // since the last clear_alert()
  bool clear_alert();                  // lets go of the ALRT pin

 private:
  bool get(uint8_t reg, uint16_t& v);
  bool put(uint8_t reg, uint16_t v);
  bool settings();
  vr::I2cDevice dev_;
  uint8_t cells_, low_pct_ = 4;        // 4 %: the part's own default
  uint32_t reset_ms_ = 0;
  bool fresh_ = false;                 // the gauge started a moment ago
};
