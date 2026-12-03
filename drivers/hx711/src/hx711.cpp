#include "hx711.h"

// Datasheet (Avia Semiconductor HX711): DOUT stays high until a conversion is ready, then goes low. Each
// PD_SCK positive pulse shifts out one bit, MSB first, valid 0.1 us after the rising edge (T2); after 24 bits
// the 25th pulse sets DOUT high again, and 25, 26 or 27 pulses in total choose channel A gain 128, channel B
// gain 32 or channel A gain 64 for the next conversion. PD_SCK high for more than 60 us powers the chip down;
// taking it low again resets it (channel A, gain 128). Output data rate 10 or 80 samples/s (RATE pin); the
// first result after power-up, reset or a gain change settles in 400 ms at 10 samples/s.
// PD_SCK high time must stay under 50 us (T3), so the 24 bits are read with interrupts held off.
static constexpr uint32_t kReadyTimeoutMs = 500;   // longest wait: one settling time at 10 samples/s (400 ms)

int32_t Hx711::shift_in() {
  uint32_t v = 0;
  const int pulses = int(next_);
  {
    vr::NoIrq hold;
    for (int i = 0; i < pulses; ++i) {
      sck_.high();
      vr::delay_us(1);   // T2: DOUT is valid 0.1 us after the rising edge
      if (i < 24) v = v << 1 | (dout_.read() ? 1u : 0u);
      sck_.low();
      vr::delay_us(1);   // T4: PD_SCK low at least 0.2 us
    }
  }
  gain_ = next_;
  return int32_t(v << 8) >> 8;   // 24-bit two's complement, 800000h..7FFFFFh
}

std::optional<int32_t> Hx711::read() {
  const uint32_t t0 = vr::millis();
  while (!ready()) {
    if (vr::millis() - t0 > kReadyTimeoutMs) return std::nullopt;
    vr::delay_ms(1);
  }
  return shift_in();
}

void Hx711::set_gain(Gain g) { next_ = g; }

float Hx711::ratio_mv_v(int32_t raw) const {
  const int gain = gain_ == Gain::a128 ? 128 : gain_ == Gain::a64 ? 64 : 32;
  return float(raw) / (2.0f * float(gain) * 8388608.0f) * 1000.0f;   // +-0.5 AVDD / gain over 2^23 codes
}

void Hx711::power_down() {
  sck_.low();
  sck_.high();   // high for more than 60 us: powered down
  vr::delay_us(80);
}

void Hx711::power_up() {
  sck_.low();    // the chip resets: channel A, gain 128
  gain_ = Gain::a128;
}

bool Hx711::begin() {
  if (sck_.begin() != vr::Err::Ok || dout_.begin() != vr::Err::Ok) return false;
  power_down();
  power_up();
  const Gain want = next_;
  next_ = Gain::a128;
  if (!read()) return false;   // the first conversion after the reset: the chip answers
  next_ = want;   // the next read still returns gain 128 and asks for `want` from then on
  return true;
}
