// SX1262 basic example: sends a line every five seconds and prints what arrives in between.
#include <verino.h>
#include <sx1262.h>
#include "pins.h"

vr::Spi spi{pins::SPI_MAIN};
Sx1262 radio{spi, pins::SPI_CS, pins::BUSY, pins::DIO1, pins::RESET};

VR_APP() {
  if (!vr::begin(radio)) vr::log::fatal("SX1262 missing");
  radio.listen();
  vr::Every tx{5000};
  for (unsigned n = 0;;) {
    if (tx) {
      char text[24];
      vr::format(text, sizeof text, "hello %u", ++n);
      vr::log::info(radio.send(text) ? "sent %s" : "could not send %s", text);
    }
    char in[64];
    if (auto p = radio.receive(in, sizeof in - 1)) {
      in[p->size] = 0;
      vr::log::info("%s (%d dBm, %.1f dB)", in, p->rssi_dbm, p->snr_db);
    }
    vr::delay_ms(5);
  }
}
