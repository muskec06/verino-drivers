#include "sx1262.h"

// Commands (data sheet table 11-1 to 11-5), interrupt flags (table 13-29), registers (table 12-1).
static constexpr uint8_t kSleep = 0x84, kStandby = 0x80, kTx = 0x83, kRx = 0x82, kRegulator = 0x96, kCalibrate = 0x89, kCalibrateImage = 0x98,
                         kPaConfig = 0x95, kWriteRegister = 0x0D, kReadRegister = 0x1D, kWriteBuffer = 0x0E, kReadBuffer = 0x1E, kDioIrq = 0x08,
                         kGetIrq = 0x12, kClearIrq = 0x02, kDio2Switch = 0x9D, kDio3Tcxo = 0x97, kFrequency = 0x86, kPacketType = 0x8A, kTxParams = 0x8E,
                         kModulation = 0x8B, kPacketParams = 0x8C, kBufferBase = 0x8F, kGetRxBuffer = 0x13, kGetPacketStatus = 0x14, kGetStatus = 0xC0,
                         kGetErrors = 0x17, kClearErrors = 0x07;
static constexpr uint16_t kTxDone = 0x01, kRxDone = 0x02, kCrcErr = 0x40, kClockErr = 0x20;
static constexpr uint16_t kSyncWord = 0x0740, kTxModulation = 0x0889, kTxClamp = 0x08D8;
static constexpr uint32_t kTcxoSteps = 320;      // 5 ms in steps of 15.625 us until the TCXO is steady

static uint32_t bandwidth_hz(Sx1262::Bandwidth b) { return 62500u << (uint8_t(b) - 3); }

bool Sx1262::wait(uint32_t us) {
  for (uint32_t t = 0; busy_.read(); t += 5) {
    if (t > us) return false;
    vr::delay_us(5);
  }
  return true;
}

bool Sx1262::cmd(const uint8_t* c, size_t n) {
  if (asleep_) {                                 // the falling edge of NSS wakes it (9.3), the command itself is lost
    const uint8_t nop[2] = {kGetStatus, 0};
    asleep_ = false;
    if (dev_.write(nop, 2) != vr::Err::Ok) return false;
    vr::delay_us(1);
  }
  if (!wait() || dev_.write(c, n) != vr::Err::Ok) return false;
  vr::delay_us(1);                               // BUSY rises within 600 ns after NSS (8.3.1)
  return true;
}

bool Sx1262::get(const uint8_t* c, size_t n, uint8_t* r, size_t rn) { return wait() && dev_.write_read(c, n, r, rn) == vr::Err::Ok; }

bool Sx1262::set_register(uint16_t at, uint8_t clear, uint8_t set) {
  const uint8_t c[4] = {kReadRegister, uint8_t(at >> 8), uint8_t(at), 0};
  uint8_t v = 0;
  return get(c, 4, &v, 1) && op(kWriteRegister, at >> 8, at, (v & ~clear) | set);
}

bool Sx1262::ldro() const { return (1000000ull << c_.sf) / bandwidth_hz(c_.bw) >= 16380; }   // symbols of 16.38 ms and more (6.1.1.4)

uint32_t Sx1262::air_time_us(size_t n) const {
  const int32_t sf = c_.sf, bits = int32_t(8 * n) + 16 - 4 * sf + 20 + (sf > 6 ? 8 : 0), per = 4 * (ldro() ? sf - 2 : sf);
  const uint32_t payload = 8 + (bits > 0 ? uint32_t(bits + per - 1) / per : 0) * c_.cr;
  const uint32_t quarters = 4 * (c_.preamble + payload) + (sf > 6 ? 17 : 25);
  return uint32_t((uint64_t(quarters) * 250000ull << sf) / bandwidth_hz(c_.bw));
}

bool Sx1262::packet(uint8_t length) { return op(kPacketParams, c_.preamble >> 8, c_.preamble, 0, length, 1, 0); }   // explicit header, CRC on

bool Sx1262::begin() {
  ready_ = listening_ = false;
  if (c_.sf < 5 || c_.sf > 12 || c_.cr < 5 || c_.cr > 8 || c_.dbm < -9 || c_.dbm > 22 || c_.hz < 150000000 || c_.hz > 960000000) return false;
  if (reset_id_ != vr::kNoPin) {
    reset_.low();
    vr::delay_us(200);                           // 100 us at least (8.1)
    reset_.high();
    vr::delay_us(100);
  }
  asleep_ = reset_id_ == vr::kNoPin && busy_.read();   // no reset line: it may sleep since the program ran last
  const uint8_t sync[2] = {uint8_t(c_.public_network ? 0x34 : 0x14), uint8_t(c_.public_network ? 0x44 : 0x24)};
  if (!op(kStandby, 0) || !op(kWriteRegister, kSyncWord >> 8, kSyncWord & 0xFF, sync[0], sync[1])) return false;
  const uint8_t ask[4] = {kReadRegister, kSyncWord >> 8, kSyncWord & 0xFF, 0};
  uint8_t back[2] = {};
  if (!get(ask, 4, back, 2) || back[0] != sync[0] || back[1] != sync[1]) return false;   // nobody there
  if (c_.tcxo != Tcxo::none && !op(kDio3Tcxo, c_.tcxo, kTcxoSteps >> 16, kTcxoSteps >> 8, kTcxoSteps & 0xFF)) return false;
  // The calibration at power-up fails without the TCXO: clear that error and calibrate everything again (13.3.6, 9.2.1).
  if (!op(kClearErrors, 0, 0) || !op(kCalibrate, 0x7F) || !wait(20000)) return false;
  const uint32_t mhz = c_.hz / 1000000;
  uint8_t band[2] = {0xE1, 0xE9};                // table 9-2: 902 to 928 MHz
  if (mhz < 460) band[0] = 0x6B, band[1] = 0x6F;
  else if (mhz < 600) band[0] = 0x75, band[1] = 0x81;
  else if (mhz < 820) band[0] = 0xC1, band[1] = 0xC5;
  else if (mhz < 890) band[0] = 0xD7, band[1] = 0xDB;
  const uint32_t f = uint32_t(((uint64_t(c_.hz) << 14) + 7812) / 15625);   // hz * 2^25 / 32 MHz
  if (!op(kCalibrateImage, band[0], band[1]) || !op(kPacketType, 1) || !op(kFrequency, f >> 24, f >> 16, f >> 8, f)) return false;
  if (c_.dio2_switch && !op(kDio2Switch, 1)) return false;
  // the DC-DC converter; the SX1262's amplifier; 200 us ramp; one half of the buffer is not enough for 255 bytes: both start at 0
  if (!op(kRegulator, 1) || !op(kPaConfig, 4, 7, 0, 1) || !op(kTxParams, c_.dbm, 4) || !op(kBufferBase, 0, 0)) return false;
  if (!op(kModulation, c_.sf, c_.bw, c_.cr - 4, ldro()) || !packet(255)) return false;
  // chapter 15: transmit quality with 500 kHz, and an antenna that does not fit
  if (!set_register(kTxModulation, 0x04, c_.bw == Bandwidth::khz500 ? 0 : 0x04) || !set_register(kTxClamp, 0, 0x1E)) return false;
  constexpr uint16_t irq = kTxDone | kRxDone | kCrcErr;
  if (!op(kDioIrq, irq >> 8, irq & 0xFF, irq >> 8, irq & 0xFF, 0, 0, 0, 0) || !op(kClearIrq, 0x43, 0xFF)) return false;
  // The clock is needed from here on: a wrong tcxo shows now and not at the first packet.
  if (!op(kStandby, 1)) return false;
  const uint8_t errors[2] = {kGetErrors, 0};
  uint8_t e[2] = {};
  if (!get(errors, 2, e, 2) || ((e[0] << 8 | e[1]) & kClockErr) || !op(kStandby, 0)) return false;
  return ready_ = true;
}

std::optional<uint16_t> Sx1262::flags() {
  const uint8_t c[2] = {kGetIrq, 0};
  uint8_t r[2] = {};
  if (!get(c, 2, r, 2) || !op(kClearIrq, r[0], r[1])) return std::nullopt;
  return uint16_t(r[0] << 8 | r[1]);
}

bool Sx1262::start_send(const void* data, size_t n) {
  if (n == 0 || n > 255) return false;
  const bool again = listening_;
  if (!ready_ && !begin()) return false;
  listening_ = again;                            // begin() forgets it
  uint8_t b[2 + 255] = {kWriteBuffer, 0};
  memcpy(b + 2, data, n);
  return (op(kStandby, 0) && op(kClearIrq, 0x43, 0xFF) && packet(uint8_t(n)) && cmd(b, 2 + n) && op(kTx, 0, 0, 0)) || fail();
}

bool Sx1262::sent() {
  if (!dio1_.read()) return false;
  const auto f = flags();
  if (!f || !(*f & kTxDone)) return false;
  if (listening_) listen();
  return true;
}

bool Sx1262::send(const void* data, size_t n) {
  if (!start_send(data, n)) return false;
  const uint32_t t0 = vr::millis(), limit = air_time_us(n) / 1000 + 20;
  while (!dio1_.read()) {
    if (vr::millis() - t0 > limit) {
      op(kStandby, 0);
      return fail();
    }
    vr::delay_ms(1);
  }
  return sent();
}

bool Sx1262::listen() {
  if (!ready_ && !begin()) return false;
  return listening_ = op(kStandby, 0) && op(kClearIrq, 0x43, 0xFF) && packet(255) && op(kRx, 0xFF, 0xFF, 0xFF);   // until told otherwise
}

std::optional<Sx1262::Packet> Sx1262::receive(void* data, size_t capacity) {
  if (!listening_ || !dio1_.read()) return std::nullopt;
  const auto f = flags();
  if (!f || !(*f & kRxDone)) return std::nullopt;
  if (*f & kCrcErr) {
    ++crc_errors_;
    return std::nullopt;
  }
  const uint8_t where[2] = {kGetRxBuffer, 0}, status[2] = {kGetPacketStatus, 0};
  uint8_t w[2] = {}, s[3] = {};
  if (!get(where, 2, w, 2) || !get(status, 2, s, 3)) return std::nullopt;
  const size_t n = w[0] < capacity ? w[0] : capacity;
  const uint8_t c[3] = {kReadBuffer, w[1], 0};
  if (n > 0 && !get(c, 3, static_cast<uint8_t*>(data), n)) return std::nullopt;
  return Packet{uint8_t(n), int16_t(-(s[0] / 2)), int8_t(s[1]) / 4.0f};
}

bool Sx1262::listening() {
  const uint8_t c = kGetStatus;
  uint8_t s = 0;
  if (listening_ && get(&c, 1, &s, 1) && (s >> 4 & 7) == 5 && !(s & 0x80)) return true;   // table 13-76: chip mode RX
  if (listening_) fail();
  return listening_ = false;
}

bool Sx1262::standby() {
  listening_ = false;
  return ready_ && op(kStandby, 0);
}

bool Sx1262::sleep() { return standby() && (asleep_ = op(kSleep, 4)); }   // warm start: the settings stay
