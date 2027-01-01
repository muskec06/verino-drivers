#include "tft.h"

// DCS commands (ST7789V and ILI9341 datasheets): 01h software reset (wait 5 ms; 120 ms before sleep out),
// 11h sleep out (wait 5 ms before the next command, 120 ms before sleep in), 3Ah pixel format (55h: 16 bit),
// 36h memory access control, 21h inversion on, 13h normal mode, 29h/28h display on/off, 2Ah/2Bh column/row
// window (start, end), 2Ch memory write. Module conventions (as in the Adafruit libraries): ST7789 240 x 240
// IPS modules need inversion on for true colours; ILI9341 modules are BGR-wired and their glass runs
// from right to left (MADCTL 48h: MX and BGR, as Adafruit's library, TFT_eSPI and ESP-IDF's example set it).
static constexpr size_t kChunk = 64;   // pixels per SPI write

bool Tft::data(const uint8_t* d, size_t n) { return dev_.write(d, n) == vr::Err::Ok; }

bool Tft::command(uint8_t c, const uint8_t* args, size_t n) {
  cs_.low();
  dc_.low();
  bool ok = data(&c, 1);
  dc_.high();
  if (ok && n) ok = data(args, n);
  cs_.high();
  return ok;
}

bool Tft::window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  const uint16_t x1 = uint16_t(x + w - 1), y1 = uint16_t(y + h - 1);
  const uint8_t ca[4] = {uint8_t(x >> 8), uint8_t(x), uint8_t(x1 >> 8), uint8_t(x1)};
  const uint8_t ra[4] = {uint8_t(y >> 8), uint8_t(y), uint8_t(y1 >> 8), uint8_t(y1)};
  if (!command(0x2A, ca, 4) || !command(0x2B, ra, 4)) return false;
  cs_.low();
  dc_.low();
  const uint8_t wr = 0x2C;
  bool ok = data(&wr, 1);
  dc_.high();
  return ok;   // CS stays low: the pixels follow
}

bool Tft::begin() {
  if (cs_.begin() != vr::Err::Ok || dc_.begin() != vr::Err::Ok) return false;
  cs_.high();
  if (rst_ != vr::kNoPin) {
    if (rst_pin_.begin() != vr::Err::Ok) return false;
    rst_pin_.low();
    vr::delay_ms(1);
    rst_pin_.high();
    vr::delay_ms(120);
  }
  const bool ili = model_ == Model::ili9341_240x320;
  const uint8_t colmod = 0x55, madctl = ili ? 0x48 : 0x00;
  if (!command(0x01)) return false;
  vr::delay_ms(150);
  if (!command(0x11)) return false;
  vr::delay_ms(120);
  if (!command(0x3A, &colmod, 1) || !command(0x36, &madctl, 1)) return false;
  if (!ili && !command(0x21)) return false;
  if (!command(0x13) || !fill_screen(0)) return false;
  return display(true);
}

bool Tft::display(bool on) { return command(on ? 0x29 : 0x28); }

bool Tft::fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  if (x >= width() || y >= height() || !w || !h) return true;
  if (x + w > width()) w = uint16_t(width() - x);
  if (y + h > height()) h = uint16_t(height() - y);
  static uint8_t buf[kChunk * 2];
  for (size_t i = 0; i < kChunk; ++i) buf[2 * i] = uint8_t(color >> 8), buf[2 * i + 1] = uint8_t(color);
  bool ok = window(x, y, w, h);
  for (uint32_t left = uint32_t(w) * h; ok && left;) {
    const uint32_t n = left < kChunk ? left : kChunk;
    ok = data(buf, n * 2);
    left -= n;
  }
  cs_.high();
  return ok;
}

bool Tft::draw_rgb565(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* px) {
  static uint8_t buf[kChunk * 2];
  bool ok = window(x, y, w, h);
  for (uint32_t i = 0, total = uint32_t(w) * h; ok && i < total;) {
    size_t n = 0;
    for (; n < kChunk && i < total; ++n, ++i) buf[2 * n] = uint8_t(px[i] >> 8), buf[2 * n + 1] = uint8_t(px[i]);
    ok = data(buf, n * 2);
  }
  cs_.high();
  return ok;
}
