// PCA9685 16-channel 12-bit PWM driver on I2C for Verino, written from the NXP datasheet
// (PCA9685 rev. 4). Internal 25 MHz oscillator, totem-pole outputs; servos and LEDs.
#pragma once
#include <verino.h>

class Pca9685 {
 public:
  static constexpr const char* kName = "PCA9685";
  // addr: 0x40..0x7F (A0..A5); 0x70 is the all-call address, avoid it. hz: 24..1526.
  explicit Pca9685(vr::I2c& bus, uint8_t addr = 0x40, uint16_t hz = 50) : dev_(bus, addr), hz_(hz) {}
  bool begin();                                         // sets the frequency, wakes the oscillator
  bool set_duty_permille(uint8_t channel, uint16_t permille);   // 0 = fully off, 1000 = fully on
  bool set_pulse_us(uint8_t channel, uint16_t us);              // servo: 500..2500 us at 50 Hz
  uint8_t prescale() const { return prescale_; }

 private:
  bool set(uint8_t channel, uint16_t on, uint16_t off);
  vr::I2cDevice dev_;
  uint16_t hz_;
  uint8_t prescale_ = 0;
  bool lost_ = false;   // a write failed: after a loss of power the oscillator is off
};
