// MFRC522 basic example: prints the UID of a card when it is put on the reader, and when it is gone.
#include <verino.h>
#include <mfrc522.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Mfrc522 reader{spi, pins::SPI_CS};

VR_APP() {
  if (!vr::begin(reader)) vr::log::fatal("drivers missing");
  std::optional<Mfrc522::Card> on;
  char hex[21];
  for (;;) {
    const auto card = reader.read();
    if (card && (!on || *card != *on)) vr::log::info("card %s", card->hex(hex));
    if (!card && on && reader.result() == Mfrc522::Result::NoCard) vr::log::info("card gone");
    if (card || reader.result() == Mfrc522::Result::NoCard) on = card;   // a damaged answer changes nothing
    vr::delay_ms(100);
  }
}
