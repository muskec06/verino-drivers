#include "ads1220.h"

#include <string.h>

// Commands (table 8-7): RESET 06h, RDATA 10h, RREG 2xh and WREG 4xh with register << 2 | count - 1.
// Registers (8.6.2): 0 MUX 7:4, GAIN 3:1, PGA off 0; 1 DR 7:5, single conversions, temperature sensor 1; 2 VREF 7:6, 50/60 Hz 5:4.
// A write to any register starts one conversion (8.4.2.1), so no START command is needed.
static constexpr uint8_t kReset = 0x06, kReadData = 0x10, kReadAll = 0x23, kWriteAll = 0x43;
// Single-shot conversion times (table 8-4) at 4.096 MHz, + 2 % for the oscillator and + 50 us for its start, in us.
static constexpr uint32_t kCycles[] = {204850, 91218, 46226, 23762, 12562, 6994, 4242};

static uint32_t conversion_us(uint8_t rate) { return kCycles[rate] / 4 + 60; }   // 1 cycle = 0.244 us; / 4 is 2.4 % longer

bool Ads1220::begin() {
  if (dev_.write(&kReset, 1) != vr::Err::Ok) return false;
  vr::delay_us(100);   // 50 us + 32 cycles
  return convert(0, false).has_value();
}

std::optional<int32_t> Ads1220::convert(uint8_t mux, bool sensor) {
  const uint8_t set[5] = {kWriteAll, uint8_t(mux << 4 | uint8_t(gain_) << 1 | (mux >= 8)), uint8_t(uint8_t(rate_) << 5 | (sensor ? 0x02 : 0)),
                          uint8_t(uint8_t(ref_) << 6 | (rate_ == Rate::sps20 ? 0x10 : 0)), 0x00};
  if (dev_.write(set, 5) != vr::Err::Ok) return std::nullopt;
  const uint32_t us = conversion_us(uint8_t(rate_));
  vr::delay_ms(us / 1000 + 1);
  // The result and the registers in one transfer: a part that is gone or lost its power in between does not show the settings.
  const uint8_t ask[9] = {kReadData, 0, 0, 0, kReadAll, 0, 0, 0, 0};
  uint8_t r[9];
  if (dev_.exchange(ask, r, 9) != vr::Err::Ok || memcmp(r + 5, set + 1, 4) != 0) return std::nullopt;
  return int32_t(uint32_t(r[1]) << 24 | uint32_t(r[2]) << 16 | uint32_t(r[3]) << 8) >> 8;
}

std::optional<float> Ads1220::read_mv(uint8_t channel) {
  if (channel > 3 || gain_ > Gain::x4) return std::nullopt;   // with an input at AVSS the amplifier has to be off
  const auto c = convert(uint8_t(8 | channel), false);
  return c ? std::optional<float>(mv(*c)) : std::nullopt;
}

std::optional<int32_t> Ads1220::read_raw(Pair pair) { return convert(uint8_t(pair), false); }

std::optional<float> Ads1220::read_diff_mv(Pair pair) {
  const auto c = read_raw(pair);
  return c ? std::optional<float>(mv(*c)) : std::nullopt;
}

std::optional<float> Ads1220::temperature_c() {
  const auto c = convert(0, true);
  return c ? std::optional<float>(float(*c >> 10) * 0.03125f) : std::nullopt;   // 14 bits, left-justified (8.3.13.1)
}
