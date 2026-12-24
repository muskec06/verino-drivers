#include "pca9685.h"

// Registers (datasheet 7.3): 00h MODE1 (bit 7 RESTART, bit 5 AI auto-increment, bit 4 SLEEP),
// 01h MODE2 (bit 2 OUTDRV: totem pole), 06h + 4 * n LEDn_ON_L, ON_H, OFF_L, OFF_H (bit 4 of ON_H
// / OFF_H = full on / full off), FEh PRE_SCALE (writable only while SLEEP = 1).
// prescale = round(25 MHz / (4096 * f)) - 1 (equation 1); the oscillator needs 500 us after wake-up.
static constexpr uint8_t kMode1 = 0x00, kMode2 = 0x01, kLed0 = 0x06, kPrescale = 0xFE;
static constexpr uint8_t kAi = 0x20, kSleep = 0x10, kOutdrv = 0x04;

bool Pca9685::begin() {
  used_ = 0;
  return start();
}

bool Pca9685::start() {
  lost_ = true;
  uint32_t hz = hz_ < 24 ? 24 : hz_ > 1526 ? 1526 : hz_;
  uint32_t p = (25000000u + 2048u * hz) / (4096u * hz) - 1;   // rounded division
  prescale_ = uint8_t(p);
  uint8_t m1 = 0;
  if (dev_.read_reg(kMode1, &m1, 1) != vr::Err::Ok) return false;
  if (dev_.write_reg(kMode1, kAi | kSleep) != vr::Err::Ok || dev_.write_reg(kPrescale, prescale_) != vr::Err::Ok ||
      dev_.write_reg(kMode2, kOutdrv) != vr::Err::Ok || dev_.write_reg(kMode1, kAi) != vr::Err::Ok)
    return false;
  vr::delay_us(500);
  lost_ = false;
  return true;
}

bool Pca9685::set(uint8_t channel, uint16_t on, uint16_t off) {
  if (channel > 15) return false;
  on_[channel] = on;   // kept even when the chip does not answer: a chip that is back gets every channel again
  off_[channel] = off;
  used_ |= uint16_t(1u << channel);
  if (!lost_) return send(channel);
  if (!start()) return false;
  for (uint8_t c = 0; c < 16; ++c)
    if ((used_ >> c & 1) && !send(c)) return false;
  return true;
}

bool Pca9685::send(uint8_t channel) {
  const uint16_t on = on_[channel], off = off_[channel];
  const uint8_t b[5] = {uint8_t(kLed0 + 4 * channel), uint8_t(on), uint8_t(on >> 8), uint8_t(off), uint8_t(off >> 8)};
  lost_ = dev_.write(b, 5) != vr::Err::Ok;
  return !lost_;
}

bool Pca9685::set_duty_permille(uint8_t channel, uint16_t permille) {
  if (permille == 0) return set(channel, 0, 0x1000);       // full off
  if (permille >= 1000) return set(channel, 0x1000, 0);    // full on
  return set(channel, 0, uint16_t(uint32_t(permille) * 4096u / 1000u));
}

bool Pca9685::set_pulse_us(uint8_t channel, uint16_t us) {
  // One count lasts (prescale + 1) / 25 MHz.
  uint32_t counts = uint32_t(us) * 25u / (prescale_ + 1u);
  return set(channel, 0, uint16_t(counts > 4095 ? 4095 : counts));
}
