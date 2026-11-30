// DHT22 (AM2302) and DHT11 humidity and temperature sensors on one data wire for Verino, written from the
// Aosong AM2302 and DHT11 datasheets. The line needs a pull-up (most modules carry one).
#pragma once
#include <verino.h>

class Dht {
 public:
  static constexpr const char* kName = "DHT";
  enum class Type : uint8_t { dht11, dht22 };
  struct Measurement { float temperature_c, humidity_pct; };

  Dht(vr::PinId data, Type type) : pin_(data, vr::InputPullup), type_(type) {}
  bool begin();                        // waits out the sensor's first second after power-up, then one read
  std::optional<Measurement> read();   // start signal, response, 40 bits, checksum; nullopt on a timeout or bad sum

 private:
  bool frame(uint8_t (&b)[5]);
  vr::Pin pin_;
  Type type_;
};
