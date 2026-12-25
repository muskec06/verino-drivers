// W25Q basic example: a boot counter that survives a loss of power, in the first sector of the flash.
#include <verino.h>
#include <w25q.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
W25q flash{spi, pins::SPI_CS};

VR_APP() {
  if (!vr::begin(flash)) vr::log::fatal("W25Q missing");
  vr::log::info("%u KiB", unsigned(flash.size() / 1024));
  uint32_t boots = 0;
  if (!flash.read(0, boots)) vr::log::error("read failed");
  boots = boots == 0xFFFFFFFF ? 1 : boots + 1;   // FFFFFFFFh: erased
  if (flash.erase(0, W25q::kSector) && flash.write(0, boots)) vr::log::info("boot %u", unsigned(boots));
  else vr::log::error("write failed");
  for (;;) vr::delay_ms(1000);
}
