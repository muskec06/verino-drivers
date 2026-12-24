// LSM6DSO 6-axis IMU (accelerometer + gyroscope) on I2C for Verino.
// Wraps ST's platform-independent driver (src/st/lsm6dso_reg.c, BSD-3-Clause, unchanged copy);
// the full ST API (FIFO, interrupts, pedometer, tap, sensor hub) stays available through ctx().
#pragma once
#include <verino.h>
#include "st/lsm6dso_reg.h"

class Lsm6dso {
 public:
  static constexpr const char* kName = "LSM6DSO";
  enum class AccelRange : uint8_t { g2 = LSM6DSO_2g, g4 = LSM6DSO_4g, g8 = LSM6DSO_8g, g16 = LSM6DSO_16g };
  enum class GyroRange : uint8_t {
    dps125 = LSM6DSO_125dps, dps250 = LSM6DSO_250dps, dps500 = LSM6DSO_500dps,
    dps1000 = LSM6DSO_1000dps, dps2000 = LSM6DSO_2000dps };
  // Acceleration in milli-g, angular rate in milli-degrees per second.
  struct Measurement { float ax_mg, ay_mg, az_mg, gx_mdps, gy_mdps, gz_mdps; };

  // addr: 0x6A with SDO/SA0 to GND, 0x6B with SDO/SA0 to VDD. rate_hz: 12..833, both sensors.
  explicit Lsm6dso(vr::I2c& bus, uint8_t addr = 0x6A, AccelRange accel = AccelRange::g2,
                   GyroRange gyro = GyroRange::dps250, uint16_t rate_hz = 104);
  bool begin();                        // checks WHO_AM_I, then both sensors on at rate_hz
  bool ready();                        // a new accelerometer sample is available
  std::optional<Measurement> read();   // the latest sample of both sensors; does not wait
  const stmdev_ctx_t* ctx() const { return &ctx_; }

 private:
  static int32_t write_cb(void* handle, uint8_t reg, const uint8_t* buf, uint16_t len);
  static int32_t read_cb(void* handle, uint8_t reg, uint8_t* buf, uint16_t len);
  vr::I2cDevice dev_;
  stmdev_ctx_t ctx_;
  AccelRange accel_;
  GyroRange gyro_;
  uint16_t rate_hz_;
  enum class State : uint8_t { Running, Starting, Lost };   // Starting: no sample since begin(); Lost: an access failed
  State state_ = State::Lost;
};
