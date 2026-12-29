// MPU-6050 6-axis IMU (accelerometer + gyroscope + temperature) on I2C for Verino, written from the
// InvenSense register map RM-MPU-6000A-00 (MPU-6000/MPU-6050 Register Map and Descriptions).
// The MPU-6500 and the MPU-9250 (without its magnetometer) are recognised by their WHO_AM_I and read with their own temperature scale;
// many boards sold as "MPU-6050" or "GY-521" carry one of them.
// Units as Lsm6dso: acceleration in milli-g, angular rate in milli-degrees per second.
#pragma once
#include <verino.h>

class Mpu6050 {
 public:
  static constexpr const char* kName = "MPU6050";
  enum class AccelRange : uint8_t { g2 = 0, g4 = 1, g8 = 2, g16 = 3 };              // AFS_SEL
  enum class GyroRange : uint8_t { dps250 = 0, dps500 = 1, dps1000 = 2, dps2000 = 3 };   // FS_SEL
  struct Measurement { float ax_mg, ay_mg, az_mg, gx_mdps, gy_mdps, gz_mdps, temperature_c; };

  // addr: 0x68 with AD0 low, 0x69 with AD0 high (register map 4.32).
  explicit Mpu6050(vr::I2c& bus, uint8_t addr = 0x68, AccelRange accel = AccelRange::g2,
                   GyroRange gyro = GyroRange::dps250)
      : dev_(bus, addr), accel_(accel), gyro_(gyro) {}
  bool begin();                        // checks WHO_AM_I, wakes the chip, sets and reads back both ranges
  std::optional<Measurement> read();   // one 14-byte burst: accelerometer, temperature, gyroscope

 private:
  vr::I2cDevice dev_;
  AccelRange accel_;
  GyroRange gyro_;
  bool lost_ = false;    // a read failed or the chip sleeps: it lost its power
  bool newer_ = false;   // an MPU-6500 or MPU-9250
};
