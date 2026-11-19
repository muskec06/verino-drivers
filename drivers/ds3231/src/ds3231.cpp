#include "ds3231.h"

// Timekeeping registers 00h..06h (datasheet figure 1): seconds, minutes, hours (bit 6 = 12-hour
// mode), day of week, date, month (bit 7 = century), year; all BCD. Status 0Fh: OSF bit 7.
// Temperature 11h (signed integer part) and 12h (bits 7-6: quarter degrees).
static constexpr uint8_t kTime = 0x00, kStatus = 0x0F, kTemp = 0x11;
static uint8_t bcd(uint8_t v) { return uint8_t((v / 10) << 4 | v % 10); }
static uint8_t bin(uint8_t v) { return uint8_t((v >> 4) * 10 + (v & 0x0F)); }

bool Ds3231::begin() {
  uint8_t s = 0;
  if (dev_.read_reg(kStatus, &s, 1) != vr::Err::Ok) return false;
  lost_power_ = s & 0x80;
  return true;
}

std::optional<Ds3231::DateTime> Ds3231::now() {
  uint8_t r[7];
  if (dev_.read_reg(kTime, r, 7) != vr::Err::Ok) return std::nullopt;
  uint8_t hour;
  if (r[2] & 0x40) {   // 12-hour mode, set by someone else: bit 5 = PM
    hour = uint8_t(bin(r[2] & 0x1F) % 12 + (r[2] & 0x20 ? 12 : 0));
  } else {
    hour = bin(r[2] & 0x3F);
  }
  uint16_t year = uint16_t(2000 + (r[5] & 0x80 ? 100 : 0) + bin(r[6]));
  return DateTime{year, bin(r[5] & 0x1F), bin(r[4] & 0x3F), hour, bin(r[1] & 0x7F), bin(r[0] & 0x7F), uint8_t(r[3] & 0x07)};
}

bool Ds3231::set(const DateTime& t) {
  if (t.year < 2000 || t.year > 2199 || t.month < 1 || t.month > 12 || t.day < 1 || t.day > 31 ||
      t.hour > 23 || t.minute > 59 || t.second > 59 || t.weekday < 1 || t.weekday > 7)
    return false;
  uint8_t y = uint8_t(t.year - 2000);
  const uint8_t w[8] = {kTime, bcd(t.second), bcd(t.minute), bcd(t.hour), t.weekday, bcd(t.day),
                        uint8_t(bcd(t.month) | (y >= 100 ? 0x80 : 0)), bcd(uint8_t(y % 100))};
  if (dev_.write(w, 8) != vr::Err::Ok) return false;
  uint8_t s = 0;
  if (dev_.read_reg(kStatus, &s, 1) != vr::Err::Ok || dev_.write_reg(kStatus, uint8_t(s & ~0x80)) != vr::Err::Ok)
    return false;
  lost_power_ = false;
  return true;
}

std::optional<float> Ds3231::temperature_c() {
  uint8_t t[2];
  if (dev_.read_reg(kTemp, t, 2) != vr::Err::Ok) return std::nullopt;
  return float(int8_t(t[0])) + float(t[1] >> 6) * 0.25f;
}
