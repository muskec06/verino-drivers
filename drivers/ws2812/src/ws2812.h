// WS2812 / SK6812 RGB LEDs (one-wire, 800 kHz): a chain or the single LED on many ESP32 boards
// (ESP32-S3-DevKitC-1: GPIO48 or GPIO38 by board revision). Apache-2.0.
//
//   Ws2812<8> strip{pins::LEDS};
//   strip.fill({0, 0, 40});  strip.set(0, {255, 0, 0});  strip.show();
//
// ESP32: the RMT peripheral sends the frame (no CPU timing, interrupts stay on). Native: the frame is kept
// for tests (ws2812_native_frame). STM32: not yet. Colours are given as RGB; the order on the wire is GRB
// (WS2812B, SK6812) unless the constructor says RGB. brightness() scales at show() and keeps the colours.
#pragma once
#include <verino.h>

namespace ws2812_detail {
struct Channel { void* tx = nullptr; void* enc = nullptr; };
bool open(Channel& ch, vr::PinId pin);
bool send(Channel& ch, const uint8_t* data, size_t n);   // waits until sent and latched (>= 50 us low)
}  // namespace ws2812_detail

#if !defined(ESP_PLATFORM) && !defined(USE_HAL_DRIVER) && !defined(VR_MODE_IOC)
// Native: the last frame sent on a pin (wire order, brightness applied), for tests.
const uint8_t* ws2812_native_frame(vr::PinId pin, size_t* n);
#endif

struct Rgb { uint8_t r, g, b; };

template <uint16_t N>
class Ws2812 {
  static_assert(N > 0, "at least one LED");
 public:
  static constexpr const char* kName = "WS2812";
  enum Order : uint8_t { GRB, RGB };
  explicit Ws2812(vr::PinId pin, Order order = GRB) : pin_(pin), order_(order) {}

  bool begin() { return ws2812_detail::open(ch_, pin_) && (clear(), show()); }
  void set(uint16_t i, Rgb c) { if (i < N) px_[i] = c; }
  Rgb get(uint16_t i) const { return i < N ? px_[i] : Rgb{0, 0, 0}; }
  void fill(Rgb c) { for (auto& p : px_) p = c; }
  void clear() { fill({0, 0, 0}); }
  void brightness(uint8_t b) { bright_ = b; }   // 255 = as set
  static constexpr uint16_t size() { return N; }

  bool show() {   // ~30 us per LED; blocks the calling task only
    for (uint16_t i = 0; i < N; ++i) {
      uint8_t r = scale(px_[i].r), g = scale(px_[i].g), b = scale(px_[i].b);
      uint8_t* o = wire_ + 3 * i;
      o[0] = order_ == GRB ? g : r;
      o[1] = order_ == GRB ? r : g;
      o[2] = b;
    }
    return ws2812_detail::send(ch_, wire_, sizeof wire_);
  }

 private:
  uint8_t scale(uint8_t v) const { return uint8_t((uint16_t(v) * bright_ + 127) / 255); }
  vr::PinId pin_;
  Order order_;
  uint8_t bright_ = 255;
  Rgb px_[N] = {};
  uint8_t wire_[3 * N] = {};
  ws2812_detail::Channel ch_;
};
