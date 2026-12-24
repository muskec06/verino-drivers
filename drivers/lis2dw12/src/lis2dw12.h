// LIS2DW12 3-axis low-power accelerometer on I2C for Verino.
// Wraps ST's platform-independent driver (src/st/lis2dw12_reg.c, BSD-3-Clause, unchanged copy) in
// high-performance mode (14 bit); low-power modes, wake-up, tap, free-fall and FIFO stay
// available through ctx().
#pragma once
#include <verino.h>
#include "st/lis2dw12_reg.h"

class Lis2dw12 {
 public:
  static constexpr const char* kName = "LIS2DW12";
  enum class Range : uint8_t { g2 = LIS2DW12_2g, g4 = LIS2DW12_4g, g8 = LIS2DW12_8g, g16 = LIS2DW12_16g };
  struct Measurement { float x_mg, y_mg, z_mg; };   // acceleration in milli-g

  // addr: 0x18 with SA0 to GND, 0x19 with SA0 to VDD. rate_hz: 12..1600.
  explicit Lis2dw12(vr::I2c& bus, uint8_t addr = 0x19, Range range = Range::g2, uint16_t rate_hz = 100);
  bool begin();                        // checks WHO_AM_I, then high-performance mode at rate_hz
  bool ready();                        // a new X/Y/Z sample is available
  std::optional<Measurement> read();   // the latest sample; does not wait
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
