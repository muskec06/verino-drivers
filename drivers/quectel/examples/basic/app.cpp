// Quectel basic example: register, open a TCP connection, send an HTTP request and log the first line of the
// answer. The modem's UART on pins::UART_MODEM; the APN of your SIM in kApn.
#include <verino.h>
#include <quectel.h>
#include "pins.h"

vr::Uart uart{pins::UART_MODEM, 115200};
Quectel modem{uart};
constexpr const char* kApn = "internet";

VR_APP() {
  if (!modem.begin()) vr::log::fatal("modem does not answer");
  if (modem.sim() != Quectel::Status::Ok) vr::log::fatal("SIM not ready");
  if (modem.wait_registered(60000) != Quectel::Status::Ok) vr::log::fatal("not registered");
  modem.set_apn(kApn);
  if (modem.activate() != Quectel::Status::Ok) vr::log::fatal("PDP context failed");
  if (modem.open(0, "example.com", 80) != Quectel::Status::Ok) vr::log::fatal("connect failed");
  modem.send(0, "GET / HTTP/1.0\r\nHost: example.com\r\n\r\n");
  uint8_t buf[128];
  int n = modem.read(0, buf, sizeof buf - 1, 10000);
  if (n > 0) {
    buf[n] = 0;
    char* end = reinterpret_cast<char*>(buf);
    while (*end && *end != '\r') end++;
    *end = 0;
    vr::log::info("%s", reinterpret_cast<char*>(buf));
  }
  modem.close(0);
}
