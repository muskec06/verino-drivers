// SPI colour TFTs with the MIPI DCS command set for Verino: Sitronix ST7789V (240 x 240 IPS modules) and Ilitek
// ILI9341 (240 x 320), written from their datasheets. 16-bit RGB565 pixels, MSB first. The driver drives CS
// itself so a memory write stays one transaction; D/C low = command, high = data; RST optional.
#pragma once
#include <verino.h>

class Tft {
 public:
  static constexpr const char* kName = "TFT";
  enum class Model : uint8_t { st7789_240x240, ili9341_240x320 };
  static constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return uint16_t((r & 0xF8) << 8 | (g & 0xFC) << 3 | b >> 3);
  }

  Tft(vr::Spi& bus, vr::PinId cs, vr::PinId dc, Model model, vr::PinId rst = vr::kNoPin, uint32_t hz = 20000000)
      : dev_(bus, vr::kNoPin, hz, vr::SpiMode0), cs_(cs, vr::Output), dc_(dc, vr::Output), rst_(rst),
        rst_pin_(rst == vr::kNoPin ? cs : rst, vr::Output), model_(model) {}
  bool begin();                                                  // reset, wake, 16-bit colour, display on, black
  uint16_t width() const { return 240; }
  uint16_t height() const { return model_ == Model::ili9341_240x320 ? 320 : 240; }
  bool fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
  bool fill_screen(uint16_t color) { return fill_rect(0, 0, width(), height(), color); }
  bool draw_pixel(uint16_t x, uint16_t y, uint16_t color) { return fill_rect(x, y, 1, 1, color); }
  bool draw_rgb565(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t* pixels);   // w * h pixels
  bool display(bool on);

 private:
  bool command(uint8_t c, const uint8_t* args = nullptr, size_t n = 0);
  bool window(uint16_t x, uint16_t y, uint16_t w, uint16_t h);   // CASET, RASET, RAMWR; leaves CS low
  bool data(const uint8_t* d, size_t n);
  vr::SpiDevice dev_;
  vr::Pin cs_, dc_;
  vr::PinId rst_;
  vr::Pin rst_pin_;
  Model model_;
};
