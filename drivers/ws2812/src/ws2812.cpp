// WS2812 transport per platform. Apache-2.0.
#include "ws2812.h"

#if defined(ESP_PLATFORM)
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "rom/ets_sys.h"

namespace ws2812_detail {
// 10 MHz RMT clock: a 0 bit is 0.3 us high + 0.9 us low, a 1 bit 0.9 us + 0.3 us (datasheet: 0.4 / 0.8 us
// +-0.15 us, 1.25 us per bit), most significant bit first.
bool open(Channel& ch, vr::PinId pin) {
  if (ch.tx) return true;
  rmt_tx_channel_config_t c = {};
  c.gpio_num = gpio_num_t(pin);
  c.clk_src = RMT_CLK_SRC_DEFAULT;
  c.resolution_hz = 10000000;
  c.mem_block_symbols = 64;
  c.trans_queue_depth = 2;
  rmt_channel_handle_t tx = nullptr;
  if (rmt_new_tx_channel(&c, &tx) != ESP_OK) {
    vr::log::error("WS2812 on GPIO%u: no free RMT channel", unsigned(pin));
    return false;
  }
  rmt_bytes_encoder_config_t e = {};
  e.bit0.level0 = 1; e.bit0.duration0 = 3; e.bit0.level1 = 0; e.bit0.duration1 = 9;
  e.bit1.level0 = 1; e.bit1.duration0 = 9; e.bit1.level1 = 0; e.bit1.duration1 = 3;
  e.flags.msb_first = 1;
  rmt_encoder_handle_t enc = nullptr;
  if (rmt_new_bytes_encoder(&e, &enc) != ESP_OK || rmt_enable(tx) != ESP_OK) {
    vr::log::error("WS2812 on GPIO%u: RMT setup failed", unsigned(pin));
    return false;
  }
  ch.tx = tx;
  ch.enc = enc;
  return true;
}
bool send(Channel& ch, const uint8_t* data, size_t n) {
  if (!ch.tx) return false;
  rmt_transmit_config_t t = {};
  auto tx = static_cast<rmt_channel_handle_t>(ch.tx);
  if (rmt_transmit(tx, static_cast<rmt_encoder_handle_t>(ch.enc), data, n, &t) != ESP_OK) return false;
  bool ok = rmt_tx_wait_all_done(tx, 100) == ESP_OK;
  ets_delay_us(60);   // reset / latch: line low >= 50 us
  return ok;
}
}  // namespace ws2812_detail

#elif !defined(USE_HAL_DRIVER) && !defined(VR_MODE_IOC)
#include <cstring>

namespace {
struct Frame { vr::PinId pin; uint8_t data[3 * 256]; size_t n; };
Frame g_frames[4];
unsigned g_count = 0;
}  // namespace

namespace ws2812_detail {
bool open(Channel& ch, vr::PinId pin) {
  ch.tx = reinterpret_cast<void*>(uintptr_t(pin) + 1);
  return true;
}
bool send(Channel& ch, const uint8_t* data, size_t n) {
  if (!ch.tx) return false;
  vr::PinId pin = vr::PinId(reinterpret_cast<uintptr_t>(ch.tx) - 1);
  Frame* f = nullptr;
  for (unsigned i = 0; i < g_count && !f; ++i) if (g_frames[i].pin == pin) f = &g_frames[i];
  if (!f && g_count < 4) { f = &g_frames[g_count++]; f->pin = pin; }
  if (!f) return false;
  f->n = n < sizeof f->data ? n : sizeof f->data;
  memcpy(f->data, data, f->n);
  return true;
}
}  // namespace ws2812_detail

const uint8_t* ws2812_native_frame(vr::PinId pin, size_t* n) {
  for (unsigned i = 0; i < g_count; ++i)
    if (g_frames[i].pin == pin) { if (n) *n = g_frames[i].n; return g_frames[i].data; }
  if (n) *n = 0;
  return nullptr;
}

#else
#error "WS2812 is not on STM32 yet (Verino C-17: timer + DMA)"
#endif
