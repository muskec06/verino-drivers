// XPT2046 resistive touch controller on SPI for Verino, written from the Xptek XPT2046 data sheet (2007.5). It sits on
// most ILI9341 display modules and shares the display's SPI bus with a chip select of its own (T_CS).
// SPI mode 0, 2 MHz: the input is sampled in 3 clocks and needs 1.5 us (tACQ).
// PENIRQ (T_IRQ) is low while the screen is touched, but also during every measurement: ignore its edges while read() runs.
#pragma once
#include <verino.h>

class Xpt2046 {
 public:
  static constexpr const char* kName = "XPT2046";
  struct Point { int16_t x, y; };
  struct Raw { uint16_t x, y; };                // 0..4095 along the plates, not along the screen's edges
  struct Touch {
    int16_t x, y;                               // screen coordinates with a calibration, else the raw values
    Raw raw;
    uint16_t ohm;                               // contact resistance: a firm touch has less (for a 400 ohm X plate)
  };
  // Raw to screen: x = ax * raw.x + bx * raw.y + cx, y likewise. Covers swapped, mirrored and slightly turned panels.
  struct Calibration {
    float ax = 1, bx = 0, cx = 0, ay = 0, by = 1, cy = 0;
    // From three touches on known points that are not on one line; nothing when they are.
    static std::optional<Calibration> from(const Raw (&raw)[3], const Point (&screen)[3]);
    Point map(Raw r) const;
  };

  // penirq: an input the caller owns (it may carry an interrupt of the caller's), or nothing.
  Xpt2046(vr::Spi& bus, vr::PinId cs, const vr::Pin* penirq = nullptr)
      : dev_(bus, cs, vr::mhz(2), vr::SpiMode0), penirq_(penirq) {}
  bool begin();                                 // one measurement; leaves PENIRQ enabled
  void calibrate(const Calibration& c) { cal_ = c; }
  bool pressed();                               // PENIRQ when it is wired, else one read()
  // The touch, or nothing. Each axis: 5 conversions after one that lets the panel settle, the middle 3 averaged. The
  // pressure is measured before and after, so a pen that leaves in between gives no position. 0.13 ms on the bus.
  std::optional<Touch> read();

 private:
  bool convert(const uint8_t* control, uint16_t* value, uint8_t n);
  vr::SpiDevice dev_;
  const vr::Pin* penirq_;
  Calibration cal_;
};
