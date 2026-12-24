#include "mcp3008.h"

// SPI communication with 8-bit segments (datasheet figure 6-1): send 01h (start bit), then
// SGL/DIFF D2 D1 D0 in the top four bits, then a dummy byte. The answer: low two bits of the
// second byte are B9 B8, the third byte is B7..B0. Table 5-2 lists the channel codes.
std::optional<uint16_t> Mcp3008::convert(uint8_t select) {
  const uint8_t tx[3] = {0x01, uint8_t(select << 4), 0x00};
  uint8_t rx[3] = {};
  if (dev_.exchange(tx, rx, 3) != vr::Err::Ok || (rx[1] & 0x04)) return std::nullopt;   // the null bit before B9 is 0
  return uint16_t((rx[1] & 0x03) << 8 | rx[2]);
}

std::optional<uint16_t> Mcp3008::read_raw(uint8_t channel) {
  if (channel > 7) return std::nullopt;
  return convert(uint8_t(0x08 | channel));
}

std::optional<uint16_t> Mcp3008::read_diff_raw(uint8_t pair) {
  if (pair > 7) return std::nullopt;
  return convert(pair);
}

std::optional<float> Mcp3008::read_mv(uint8_t channel) {
  auto r = read_raw(channel);
  if (!r) return std::nullopt;
  return float(*r) * float(vref_mv_) / 1024.0f;
}
