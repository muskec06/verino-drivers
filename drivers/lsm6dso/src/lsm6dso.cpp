#include "lsm6dso.h"
#include <string.h>

// Register access for the ST driver. CTRL3_C.IF_INC (on after reset) increments the register
// address in multi-byte transfers, so the sub-address is sent as it is (datasheet DS12140 9.14).
int32_t Lsm6dso::write_cb(void* handle, uint8_t reg, const uint8_t* buf, uint16_t len) {
  uint8_t b[1 + 8];
  if (len > 8) return -1;
  b[0] = reg;
  memcpy(b + 1, buf, len);
  return static_cast<vr::I2cDevice*>(handle)->write(b, 1 + len) == vr::Err::Ok ? 0 : -1;
}

int32_t Lsm6dso::read_cb(void* handle, uint8_t reg, uint8_t* buf, uint16_t len) {
  return static_cast<vr::I2cDevice*>(handle)->read_reg(reg, buf, len) == vr::Err::Ok ? 0 : -1;
}

Lsm6dso::Lsm6dso(vr::I2c& bus, uint8_t addr, AccelRange accel, GyroRange gyro, uint16_t rate_hz)
    : dev_(bus, addr), ctx_{}, accel_(accel), gyro_(gyro), rate_hz_(rate_hz) {
  ctx_.write_reg = write_cb;
  ctx_.read_reg = read_cb;
  ctx_.handle = &dev_;
}

// ODR code 1..7 = 12.5, 26, 52, 104, 208, 417, 833 Hz (same code for both sensors).
static uint8_t odr_code(uint16_t hz) {
  static const uint16_t step[] = {12, 26, 52, 104, 208, 417};
  uint8_t code = 1;
  for (uint16_t s : step) if (hz > s) ++code;
  return code;
}

bool Lsm6dso::begin() {
  uint8_t id = 0;
  if (lsm6dso_device_id_get(&ctx_, &id) != 0 || id != LSM6DSO_ID) return false;
  uint8_t odr = odr_code(rate_hz_);
  const bool ok = lsm6dso_block_data_update_set(&ctx_, 1) == 0 &&
                  lsm6dso_xl_data_rate_set(&ctx_, lsm6dso_odr_xl_t(odr)) == 0 &&
                  lsm6dso_xl_full_scale_set(&ctx_, lsm6dso_fs_xl_t(accel_)) == 0 &&
                  lsm6dso_gy_data_rate_set(&ctx_, lsm6dso_odr_g_t(odr)) == 0 &&
                  lsm6dso_gy_full_scale_set(&ctx_, lsm6dso_fs_g_t(gyro_)) == 0;
  if (ok) state_ = State::Starting;
  return ok;
}

bool Lsm6dso::ready() {
  uint8_t r = 0;
  if (state_ == State::Lost && !begin()) return false;
  if (lsm6dso_xl_flag_data_ready_get(&ctx_, &r) != 0) state_ = State::Lost;
  else if (r) state_ = State::Running;
  return state_ == State::Running && r;
}

std::optional<Lsm6dso::Measurement> Lsm6dso::read() {
  int16_t a[3], g[3];
  if (state_ != State::Running && !ready()) return std::nullopt;   // the registers are 0 until the first sample
  if (lsm6dso_acceleration_raw_get(&ctx_, a) != 0 || lsm6dso_angular_rate_raw_get(&ctx_, g) != 0) {
    state_ = State::Lost;
    return std::nullopt;
  }
  float_t (*mg)(int16_t) = lsm6dso_from_fs2_to_mg;
  if (accel_ == AccelRange::g4) mg = lsm6dso_from_fs4_to_mg;
  if (accel_ == AccelRange::g8) mg = lsm6dso_from_fs8_to_mg;
  if (accel_ == AccelRange::g16) mg = lsm6dso_from_fs16_to_mg;
  float_t (*mdps)(int16_t) = lsm6dso_from_fs250_to_mdps;
  if (gyro_ == GyroRange::dps125) mdps = lsm6dso_from_fs125_to_mdps;
  if (gyro_ == GyroRange::dps500) mdps = lsm6dso_from_fs500_to_mdps;
  if (gyro_ == GyroRange::dps1000) mdps = lsm6dso_from_fs1000_to_mdps;
  if (gyro_ == GyroRange::dps2000) mdps = lsm6dso_from_fs2000_to_mdps;
  return Measurement{mg(a[0]), mg(a[1]), mg(a[2]), mdps(g[0]), mdps(g[1]), mdps(g[2])};
}
