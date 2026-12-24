#include "lis2dw12.h"
#include <string.h>

// Register access for the ST driver. CTRL2.IF_ADD_INC (on after reset) increments the register
// address in multi-byte transfers, so the sub-address is sent as it is (datasheet DS12020 8.3).
int32_t Lis2dw12::write_cb(void* handle, uint8_t reg, const uint8_t* buf, uint16_t len) {
  uint8_t b[1 + 8];
  if (len > 8) return -1;
  b[0] = reg;
  memcpy(b + 1, buf, len);
  return static_cast<vr::I2cDevice*>(handle)->write(b, 1 + len) == vr::Err::Ok ? 0 : -1;
}

int32_t Lis2dw12::read_cb(void* handle, uint8_t reg, uint8_t* buf, uint16_t len) {
  return static_cast<vr::I2cDevice*>(handle)->read_reg(reg, buf, len) == vr::Err::Ok ? 0 : -1;
}

Lis2dw12::Lis2dw12(vr::I2c& bus, uint8_t addr, Range range, uint16_t rate_hz)
    : dev_(bus, addr), ctx_{}, range_(range), rate_hz_(rate_hz) {
  ctx_.write_reg = write_cb;
  ctx_.read_reg = read_cb;
  ctx_.handle = &dev_;
}

// ODR code 2..9 = 12.5, 25, 50, 100, 200, 400, 800, 1600 Hz in high-performance mode.
static lis2dw12_odr_t odr_for(uint16_t hz) {
  static const uint16_t step[] = {12, 25, 50, 100, 200, 400, 800};
  uint8_t code = 2;
  for (uint16_t s : step) if (hz > s) ++code;
  return lis2dw12_odr_t(code);
}

bool Lis2dw12::begin() {
  uint8_t id = 0;
  if (lis2dw12_device_id_get(&ctx_, &id) != 0 || id != LIS2DW12_ID) return false;
  const bool ok = lis2dw12_block_data_update_set(&ctx_, 1) == 0 &&
                  lis2dw12_power_mode_set(&ctx_, LIS2DW12_HIGH_PERFORMANCE) == 0 &&
                  lis2dw12_data_rate_set(&ctx_, odr_for(rate_hz_)) == 0 &&
                  lis2dw12_full_scale_set(&ctx_, lis2dw12_fs_t(range_)) == 0;
  if (ok) state_ = State::Starting;
  return ok;
}

bool Lis2dw12::ready() {
  uint8_t r = 0;
  if (state_ == State::Lost && !begin()) return false;
  if (lis2dw12_flag_data_ready_get(&ctx_, &r) != 0) state_ = State::Lost;
  else if (r) state_ = State::Running;
  return state_ == State::Running && r;
}

std::optional<Lis2dw12::Measurement> Lis2dw12::read() {
  int16_t raw[3];
  if (state_ != State::Running && !ready()) return std::nullopt;   // the registers are 0 until the first sample
  if (lis2dw12_acceleration_raw_get(&ctx_, raw) != 0) {
    state_ = State::Lost;
    return std::nullopt;
  }
  float_t (*mg)(int16_t) = lis2dw12_from_fs2_to_mg;
  if (range_ == Range::g4) mg = lis2dw12_from_fs4_to_mg;
  if (range_ == Range::g8) mg = lis2dw12_from_fs8_to_mg;
  if (range_ == Range::g16) mg = lis2dw12_from_fs16_to_mg;
  return Measurement{mg(raw[0]), mg(raw[1]), mg(raw[2])};
}
