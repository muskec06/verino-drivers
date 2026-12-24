#include "lis3dh.h"
#include <string.h>

// Register access for the ST driver. Multi-byte transfers set bit 7 of the sub-address so the
// chip increments the register address (datasheet DocID17530 section 6.1.1).
int32_t Lis3dh::write_cb(void* handle, uint8_t reg, const uint8_t* buf, uint16_t len) {
  uint8_t b[1 + 8];
  if (len > 8) return -1;
  b[0] = uint8_t(len > 1 ? reg | 0x80 : reg);
  memcpy(b + 1, buf, len);
  return static_cast<vr::I2cDevice*>(handle)->write(b, 1 + len) == vr::Err::Ok ? 0 : -1;
}

int32_t Lis3dh::read_cb(void* handle, uint8_t reg, uint8_t* buf, uint16_t len) {
  uint8_t r = uint8_t(len > 1 ? reg | 0x80 : reg);
  return static_cast<vr::I2cDevice*>(handle)->read_reg(r, buf, len) == vr::Err::Ok ? 0 : -1;
}

Lis3dh::Lis3dh(vr::I2c& bus, uint8_t addr, Range range, uint16_t rate_hz)
    : dev_(bus, addr), ctx_{}, range_(range), rate_hz_(rate_hz) {
  ctx_.write_reg = write_cb;
  ctx_.read_reg = read_cb;
  ctx_.handle = &dev_;
}

static lis3dh_odr_t odr_for(uint16_t hz) {
  if (hz <= 1) return LIS3DH_ODR_1Hz;
  if (hz <= 10) return LIS3DH_ODR_10Hz;
  if (hz <= 25) return LIS3DH_ODR_25Hz;
  if (hz <= 50) return LIS3DH_ODR_50Hz;
  if (hz <= 100) return LIS3DH_ODR_100Hz;
  if (hz <= 200) return LIS3DH_ODR_200Hz;
  return LIS3DH_ODR_400Hz;
}

bool Lis3dh::begin() {
  uint8_t id = 0;
  if (lis3dh_device_id_get(&ctx_, &id) != 0 || id != LIS3DH_ID) return false;
  const bool ok = lis3dh_block_data_update_set(&ctx_, 1) == 0 &&
                  lis3dh_data_rate_set(&ctx_, odr_for(rate_hz_)) == 0 &&
                  lis3dh_full_scale_set(&ctx_, lis3dh_fs_t(range_)) == 0 &&
                  lis3dh_operating_mode_set(&ctx_, LIS3DH_HR_12bit) == 0;
  if (ok) state_ = State::Starting;
  return ok;
}

bool Lis3dh::ready() {
  uint8_t r = 0;
  if (state_ == State::Lost && !begin()) return false;
  if (lis3dh_xl_data_ready_get(&ctx_, &r) != 0) state_ = State::Lost;
  else if (r) state_ = State::Running;
  return state_ == State::Running && r;
}

std::optional<Lis3dh::Measurement> Lis3dh::read() {
  int16_t raw[3];
  if (state_ != State::Running && !ready()) return std::nullopt;   // the registers are 0 until the first sample
  if (lis3dh_acceleration_raw_get(&ctx_, raw) != 0) {
    state_ = State::Lost;
    return std::nullopt;
  }
  float_t (*mg)(int16_t) = lis3dh_from_fs2_hr_to_mg;
  if (range_ == Range::g4) mg = lis3dh_from_fs4_hr_to_mg;
  if (range_ == Range::g8) mg = lis3dh_from_fs8_hr_to_mg;
  if (range_ == Range::g16) mg = lis3dh_from_fs16_hr_to_mg;
  return Measurement{mg(raw[0]), mg(raw[1]), mg(raw[2])};
}
