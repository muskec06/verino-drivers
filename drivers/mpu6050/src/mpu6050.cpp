#include "mpu6050.h"

// Registers (RM-MPU-6000A-00 section 3): 1Bh GYRO_CONFIG (FS_SEL bits 4:3), 1Ch ACCEL_CONFIG (AFS_SEL bits 4:3),
// 3Bh..48h ACCEL_XOUT_H .. GYRO_ZOUT_L (big-endian int16: accel X Y Z, temperature, gyro X Y Z),
// 6Bh PWR_MGMT_1 (reset 40h: SLEEP set), 75h WHO_AM_I (68h; AD0 is not reflected in it).
static constexpr uint8_t kGyroConfig = 0x1B, kAccelXH = 0x3B, kPwrMgmt1 = 0x6B, kWhoAmI = 0x75;
static constexpr uint8_t kWhoAmIValue = 0x68;
static constexpr uint8_t kClockPllXGyro = 0x01;   // PWR_MGMT_1: SLEEP clear, CLKSEL 1 (PLL, X gyro reference)

// Sensitivities (sections 4.18 and 4.20): 16384 / 8192 / 4096 / 2048 LSB per g, 131 / 65.5 / 32.8 / 16.4 LSB per dps.
static constexpr float kAccelLsbPerG[4] = {16384.0f, 8192.0f, 4096.0f, 2048.0f};
static constexpr float kGyroLsbPerDps[4] = {131.0f, 65.5f, 32.8f, 16.4f};

bool Mpu6050::begin() {
  uint8_t id = 0;
  if (dev_.read_reg(kWhoAmI, &id, 1) != vr::Err::Ok) return false;
  if (id != kWhoAmIValue) {   // another chip at this address (an MPU-6500 answers 70h): say which
    vr::log::warn("MPU6050: WHO_AM_I %02X, expected 68", id);
    return false;
  }
  const uint8_t wake[2] = {kPwrMgmt1, kClockPllXGyro};
  const uint8_t ranges[3] = {kGyroConfig, uint8_t(uint8_t(gyro_) << 3), uint8_t(uint8_t(accel_) << 3)};
  uint8_t back[2] = {0, 0};
  const bool ok = dev_.write(wake, 2) == vr::Err::Ok && dev_.write(ranges, 3) == vr::Err::Ok &&
                  dev_.read_reg(kGyroConfig, back, 2) == vr::Err::Ok && back[0] == ranges[1] && back[1] == ranges[2];
  if (ok) lost_ = false;
  return ok;
}

// Temperature (section 4.19): degrees C = TEMP_OUT (signed) / 340 + 36.53.
std::optional<Mpu6050::Measurement> Mpu6050::read() {
  uint8_t b[14], any = 0;
  if (lost_ && !begin()) return std::nullopt;
  if (dev_.read_reg(kAccelXH, b, sizeof b) != vr::Err::Ok) {
    lost_ = true;
    return std::nullopt;
  }
  for (uint8_t v : b) any |= v;
  if (!any) {   // the registers after power-up: no sample yet, or the chip sleeps because it lost its power
    uint8_t power = 0;
    lost_ = dev_.read_reg(kPwrMgmt1, &power, 1) != vr::Err::Ok || power != kClockPllXGyro;
    return std::nullopt;
  }
  auto s16 = [&](int i) { return float(int16_t(uint16_t(b[i] << 8 | b[i + 1]))); };
  const float a = 1000.0f / kAccelLsbPerG[uint8_t(accel_)], g = 1000.0f / kGyroLsbPerDps[uint8_t(gyro_)];
  return Measurement{s16(0) * a, s16(2) * a, s16(4) * a, s16(8) * g, s16(10) * g, s16(12) * g,
                     s16(6) / 340.0f + 36.53f};
}
