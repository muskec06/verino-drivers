// LIS3DH 3-axis accelerometer on I2C for Verino.
// A thin wrapper around ST's platform-independent driver (src/st/lis3dh_reg.c, BSD-3-Clause,
// unchanged copy): it connects the driver's register callbacks to vr::I2cDevice. The full ST API
// stays available through ctx() for FIFO, interrupts, click detection and the temperature sensor.
#pragma once
#include <verino.h>
#include "st/lis3dh_reg.h"

class Lis3dh {
 public:
  static constexpr const char* kName = "LIS3DH";
  enum class Range : uint8_t { g2 = LIS3DH_2g, g4 = LIS3DH_4g, g8 = LIS3DH_8g, g16 = LIS3DH_16g };
  struct Measurement { float x_mg, y_mg, z_mg; };   // acceleration in milli-g

  // addr: 0x18 with SA0/SDO to GND, 0x19 with SA0/SDO to VDD.
  explicit Lis3dh(vr::I2c& bus, uint8_t addr = 0x18, Range range = Range::g2, uint16_t rate_hz = 100);
  bool begin();                        // checks WHO_AM_I, then high-resolution mode at rate_hz
  bool ready();                        // a new X/Y/Z sample is available
  std::optional<Measurement> read();   // the latest sample; does not wait (see ready())
  const stmdev_ctx_t* ctx() const { return &ctx_; }

 private:
  static int32_t write_cb(void* handle, uint8_t reg, const uint8_t* buf, uint16_t len);
  static int32_t read_cb(void* handle, uint8_t reg, uint8_t* buf, uint16_t len);
  vr::I2cDevice dev_;
  stmdev_ctx_t ctx_;
  Range range_;
  uint16_t rate_hz_;
  enum class State : uint8_t { Running, Starting, Lost };   // Starting: no sample since begin(); Lost: an access failed
  State state_ = State::Lost;
};
