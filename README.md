# verino-drivers

Sensor and actuator drivers for [Verino](https://github.com/muskec06/verino), the light Arduino-like
C++ layer on ESP-IDF, STM32Cube, the nRF52840, the i.MX RT1064, Nuvoton's M031/M032 and Microchip's SAM D21. Each driver is a small PlatformIO library that
depends only on Verino Core, so the same driver runs on every chip that Verino has and on the host (native tests).
Which boards each driver has run on in Simora is in its `library.json` (`verino.sim`); that list is the current one, the
boards named in the table below are those of the first check. In short: every driver but `ws2812` (ESP32 only) ran on the
ESP32, ESP32-C3, STM32F4, F1, G0, G4, C0, L4, F7, H7, the nRF52840, the i.MX RT1064, the Nuvoton M032 and the SAM D21 (Arduino Zero); all but `hc165` and `hx711` also on
the ESP32-C6. None was compared with a board yet.

| Driver | Chip | Bus | Address | Level | Source |
| --- | --- | --- | --- | --- | --- |
| `bme280` | Bosch BME280 temperature, humidity, pressure | I2C | 0x76, 0x77 | sim | written from the datasheet; readings and OLED page checked in Simora (examples/weather on BlackPill and ESP32) |
| `ssd1306` | SSD1306 128x64 OLED (text) | I2C | 0x3C, 0x3D | sim | written from the datasheet; display contents checked in Simora (BlackPill and ESP32) |
| `lis3dh` | ST LIS3DH accelerometer | I2C | 0x18, 0x19 | sim | ST's C driver + Verino wrapper; readings and interrupt line checked in Simora (BlackPill and ESP32) |
| `lis2dw12` | ST LIS2DW12 low-power accelerometer | I2C | 0x18, 0x19 | sim | ST's C driver + Verino wrapper; checked in Simora (BlackPill and ESP32) |
| `lsm6dso` | ST LSM6DSO accelerometer + gyroscope | I2C | 0x6A, 0x6B | sim | ST's C driver + Verino wrapper; checked in Simora (BlackPill and ESP32) |
| `sht4x` | Sensirion SHT40/41/43/45 temperature, humidity | I2C | 0x44, 0x45, 0x46 | sim | Sensirion's C driver + Verino wrapper; checked in Simora (BlackPill and ESP32) |
| `ads1115` | TI ADS1115 16-bit 4-channel ADC | I2C | 0x48..0x4B | sim | written from the datasheet; readings checked in Simora (BlackPill and ESP32) |
| `aht20` | Aosong AHT20 temperature, humidity | I2C | 0x38 | sim | written from the datasheet; temperature and humidity checked in Simora (BlackPill and ESP32) |
| `drv8830` | TI DRV8830 DC motor driver (1 A, regulated voltage) | I2C | 0x60..0x68 | sim | written from the datasheet; speed, brake, reverse and stall fault checked in Simora (ESP32, C3, C6 and four STM32 families) |
| `ds3231` | Maxim DS3231 real-time clock | I2C | 0x68 | sim | written from the datasheet; pin levels, time and temperature checked in Simora (BlackPill and ESP32) |
| `ina226` | TI INA226 current, voltage, power (36 V) | I2C | 0x40..0x4F | sim | written from the datasheet; checked in Simora (BlackPill and ESP32) |
| `max31855` | Maxim MAX31855 thermocouple converter | SPI | — | sim | written from the datasheet; checked in Simora (BlackPill and ESP32) |
| `max31865` | Maxim MAX31865 converter for PT100 and PT1000 sensors | SPI | — | sim | written from the datasheet; temperatures and the fault bits checked in Simora (13 boards) |
| `ads1220` | TI ADS1220 24-bit 4-channel ADC for bridges | SPI | — | sim | written from the datasheet; codes and gains checked in Simora (13 boards) |
| `max6675` | Maxim MAX6675 thermocouple converter | SPI | — | sim | written from the datasheet; checked in Simora (BlackPill and ESP32) |
| `mcp3008` | Microchip MCP3008 10-bit 8-channel ADC | SPI | — | sim | written from the datasheet; conversions checked in Simora (BlackPill and ESP32) |
| `eeprom24` | Microchip 24LC256 EEPROM, Fujitsu MB85RC256V FRAM (32 KiB) | I2C | 0x50..0x57 | sim | written from the datasheets; write cycle and pages checked in Simora (ESP32, ESP32-C3, four STM32 families) |
| `sx1262` | Semtech SX1262 LoRa radio, point to point packets (not LoRaWAN) | SPI | — | sim | written from the data sheet; time on air, BUSY, sleep and a lost radio checked in Simora against a modelled other end (15 boards) |
| `w25q` | Winbond W25Q serial flash, 1 to 16 MiB | SPI | — | sim | written from the datasheet; pages, sectors and the busy times of a W25Q32 checked in Simora (13 boards) |
| `max17048` | Maxim MAX17048 and MAX17049 battery fuel gauges | I2C | 0x36 | sim | written from the datasheet; values, the alert and a loss of power checked in Simora (13 boards) |
| `mfrc522` | NXP MFRC522 (RC522) 13.56 MHz contactless card reader: UID of type A cards | SPI | — | sim | written from the data sheet; 4 and 7 byte UIDs checked in Simora (ESP32, ESP32-C3, ESP32-C6, four STM32 families) |
| `mcp4725` | Microchip MCP4725 12-bit DAC | I2C | 0x60..0x67 | sim | written from the datasheet; checked in Simora (BlackPill and ESP32) |
| `pca9685` | NXP PCA9685 16-channel PWM / servo | I2C | 0x40..0x7F | sim | written from the datasheet; checked in Simora (BlackPill and ESP32) |
| `sht3x` | Sensirion SHT30/31/35 temperature, humidity | I2C | 0x44, 0x45 | sim | written from the datasheet; temperature and humidity checked in Simora (BlackPill and ESP32) |
| `mcp23008` | Microchip MCP23008 8-bit I/O expander | I2C | 0x20..0x27 | sim | written from the datasheet; outputs checked in Simora (ESP32-C3 and BlackPill), interrupts in the native test |
| `mcp23017` | Microchip MCP23017 16-bit I/O expander | I2C | 0x20..0x27 | sim | written from the datasheet; pin levels, time and temperature checked in Simora (BlackPill and ESP32) |
| `mcp23s17` | Microchip MCP23S17 16-bit I/O expander | SPI | A2..A0 in the opcode | sim | written from the datasheet; pins and INTA checked in Simora (ESP32-C3 and BlackPill) |
| `pca9555` | NXP PCA9555 / TI TCA9555 16-bit I/O expander | I2C | 0x20..0x27 | sim | written from the datasheet; pins and INT checked in Simora (ESP32-C3 and BlackPill) |
| `pcf8574` | NXP PCF8574/A 8-bit I/O expander | I2C | 0x20..0x27, 0x38..0x3F | sim | written from the datasheet; checked in Simora (BlackPill and ESP32) |
| `quectel` | Quectel LTE Cat 1 over AT (EG91xN: EG915N, EC200N/A; EC200U, EG915U), the module's TCP, TLS and MQTT clients | UART | - | sim | written from the AT manual and TCP/IP note; checked in Simora against its modem model (ESP32 and BlackPill), reconnect after coverage loss, MQTT resubscribe |
| `tca9548a` | TI TCA9548A 8-channel I2C switch (multiplexer) | I2C | 0x70..0x77 | sim | written from the datasheet; checked in Simora (two SHT3x at 0x44, ESP32-C3 and BlackPill) |
| `bh1750` | ROHM BH1750 ambient light, lux | I2C | 0x23, 0x5C | sim | written from the datasheet; checked in Simora (BlackPill and ESP32) |
| `ina219` | TI INA219 current, voltage, power | I2C | 0x40..0x4F | sim | written from the datasheet; bus voltage, current and power checked in Simora (BlackPill and ESP32) |
| `scd4x` | Sensirion SCD40/41 CO2, temperature, humidity | I2C | 0x62 | sim | Sensirion's C driver + Verino wrapper; checked in Simora (BlackPill and ESP32) |
| `ws2812` | WS2812 / SK6812 RGB LEDs (on-board LED of ESP32-S3 boards); ESP32 RMT | GPIO | — | sim | written from the datasheet; frames checked from the pin in Simora (QEMU RMT model) |
| `xpt2046` | XPT2046 (ADS7843 pinout) resistive touch controller with three-point calibration | SPI | — | sim | written from the data sheet; checked in Simora against a modelled panel (ESP32, ESP32-C3, ESP32-C6, four STM32 families) |
| `hx711` | Avia HX711 24-bit ADC for load cells | GPIO | — | sim | written from the datasheet; gain 128/64, power-down reset and readings checked in Simora (ESP32, ESP32-C3, BlackPill) |
| `tm1637` | Titan Micro TM1637 4/6-digit 7-segment LED display | GPIO | — | sim | written from the datasheet; display frames and the ACK checked in Simora (ESP32-C3, BlackPill) |
| `keypad` | 4x4 and 4x3 membrane keypads (key matrix) | GPIO | — | sim | written from the matrix wiring; scan and debounce checked in Simora (ESP32, BlackPill) |
| `hc165` | TI 74HC165 parallel-in shift register (8 inputs, chainable) | GPIO | — | sim | written from the datasheet; checked in Simora against the 74HC165 model (ESP32-C3, BlackPill) |
| `dht` | Aosong DHT22 (AM2302) and DHT11 humidity and temperature sensors (single wire) | GPIO | — | sim | written from the Aosong AM2302 and DHT11 datasheets; checked in Simora (BlackPill, ESP32, ESP32-C3) |
| `ds18b20` | Maxim DS18B20 1-Wire temperature sensor (one sensor per pin) | GPIO | — | sim | written from the Maxim DS18B20 datasheet; checked in Simora (BlackPill, ESP32, ESP32-C3) |
| `hcsr04` | HC-SR04 ultrasonic distance sensor (trigger and echo pins) | GPIO | — | sim | written from the Elecfreaks HC-SR04 datasheet; checked in Simora (BlackPill, ESP32, ESP32-C3) |
| `lcd1602` | 16x2 character LCD (HD44780) on a PCF8574 I2C backpack | I2C | 0x27, 0x3F | sim | written from the Hitachi HD44780U datasheet; backpack wiring as in the LiquidCrystal_I2C library; checked in Simora (BlackPill, ESP32, ESP32-C3) |
| `mpu6050` | InvenSense MPU-6050, MPU-6500, MPU-9250 (without its magnetometer): accelerometer, gyroscope, temperature | I2C | 0x68, 0x69 | sim | written from the InvenSense register maps RM-MPU-6000A-00 and RM-MPU-9250A-00; checked in Simora: MPU-6050 on every chip family, MPU-6500 on BlackPill, MPU-9250 on ESP32-C3 |
| `tft` | SPI colour TFTs: Sitronix ST7789 (240x240) and Ilitek ILI9341 (240x320), RGB565 | SPI | — | sim | written from the Sitronix ST7789V and Ilitek ILI9341 datasheets; checked in Simora (BlackPill, ESP32, ESP32-C3) |
| `vl53l0x` | ST VL53L0X time-of-flight distance sensor (I2C); wraps Pololu vl53l0x-arduino through the Verino Arduino layer | I2C | 0x29 | sim | compat: Pololu vl53l0x-arduino (src/pololu, unchanged) on the Verino Arduino layer (custom_verino_arduino = yes); checked in Simora (BlackPill, ESP32, ESP32-C3) |

A part that fails (cable out, power lost) makes `read()` answer `std::nullopt` and a write `false`, never an old or
made-up value. When it is back, the sensor and display drivers set it up again at the next call, and a sensor gives no
value before its first real sample. Port expanders and motor drivers do not guess: call `begin()` and set the modes again.
Every I2C and SPI driver but `tft` (no line back) is checked for this in Simora (spikes/driver-faults).

`sensirion-i2c` is shared code the Sensirion drivers require; `pio run -t drivers` and
`drivers.py fetch` bring it along.

`harvest/PLAN.md` is the port plan for the next chips (one source per chip, licence checked), made by
`tools/harvest.py` in the Verino repository.

`index.json` lists every driver with its chips, bus, addresses, licence, verification level and
flash/RAM size; it is generated from the `library.json` files.

## Use in a project

Projects get a vendored copy in `lib/<name>/` (no network at build time, local fixes possible).
List the drivers in `verino.yaml` and let the build fetch them:

```yaml
drivers: [bme280, ssd1306]
```

```bash
pio run -t drivers          # copies the listed drivers into lib/
```

or by hand with the tool in the Verino repository:

```bash
python tools/drivers.py search accelerometer
python tools/drivers.py fetch lis3dh
```

Each copy carries `.verino-driver.json` (version, commit, file hashes); a later fetch does not
overwrite a copy that was changed locally unless asked to (`--force`).

## Verification levels

`ported` (copied, builds in one project) → `build` (CI builds `examples/basic` for ESP32-DevKitC and
BlackPill F411) → `sim` (emulator test, phase C) → `hardware` (ran on a board, the maintainer
confirms) → `rig` (CI test rig). Every driver here also has a host test against an independent
model of the chip (`tests/models/`, `tests/native/`).

## Adding a driver

Follow the `port-driver` skill in the Verino repository (`.claude/skills/port-driver/SKILL.md`):
the four mandatory rules, the host test with an independent model and a mutation check. Then:

```bash
export VERINO_DIR=/path/to/verino
python $VERINO_DIR/tools/drivers.py check .        # the mandatory rules + index up to date
(cd tests/native && pio test -e native)            # host tests
tests/hw/run.sh --write <name>                     # ESP32 + STM32 builds, sizes into library.json
python $VERINO_DIR/tools/drivers.py needs .        # what each driver uses of Verino, into library.json
python $VERINO_DIR/tools/drivers.py index .
```

Only MIT, BSD, Apache-2.0, zlib and ISC licences; the original notice stays with the code.

## Known issues (to do)

- `ssd1306`: the 5x8 font (`src/font5x8.h`, generated from PIL's default font) loses the right column of many
  glyphs. Tracked as Verino C-12; text is readable but not right.

## Licence

Apache-2.0 for the Verino code; vendored third-party code keeps its own licence (see `NOTICE`
and each driver's `LICENSE`).
