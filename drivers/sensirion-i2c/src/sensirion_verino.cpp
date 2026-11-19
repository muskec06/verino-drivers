#include "sensirion_verino.h"
extern "C" {
#include "sensirion/sensirion_i2c_hal.h"
}

static vr::I2c* g_bus = nullptr;

void sensirion_verino_use(vr::I2c& bus) { g_bus = &bus; }

// The HAL contract (sensirion_i2c_hal.h): 0 on success, any other value is an error.
extern "C" {
int16_t sensirion_i2c_hal_select_bus(uint8_t) { return 0; }
void sensirion_i2c_hal_init(void) {}
void sensirion_i2c_hal_free(void) {}

int8_t sensirion_i2c_hal_read(uint8_t address, uint8_t* data, uint8_t count) {
  if (!g_bus) return -1;
  return g_bus->read(address, data, count) == vr::Err::Ok ? 0 : -1;
}

int8_t sensirion_i2c_hal_write(uint8_t address, const uint8_t* data, uint8_t count) {
  if (!g_bus) return -1;
  return g_bus->write(address, data, count) == vr::Err::Ok ? 0 : -1;
}

void sensirion_i2c_hal_sleep_usec(uint32_t useconds) {
  if (useconds >= 1000) vr::delay_ms((useconds + 999) / 1000);   // lets other tasks run under an RTOS
  else vr::delay_us(useconds);
}
}
