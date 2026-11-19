# verino-drivers

Sensor and actuator drivers for [Verino](https://github.com/muskec06/verino), the light Arduino-like
C++ layer on ESP-IDF and STM32Cube. Each driver is a small PlatformIO library that depends only on
Verino Core, so the same driver runs on ESP32, STM32 and the host (native tests).

| Driver | Chip | Bus | Address | Level | Source |
| --- | --- | --- | --- | --- | --- |
| `bme280` | Bosch BME280 temperature, humidity, pressure | I2C | 0x76, 0x77 | build | written from the datasheet |
| `ssd1306` | SSD1306 128x64 OLED (text) | I2C | 0x3C, 0x3D | build | written from the datasheet |
| `lis3dh` | ST LIS3DH accelerometer | I2C | 0x18, 0x19 | build | ST's C driver + Verino wrapper |
| `lis2dw12` | ST LIS2DW12 low-power accelerometer | I2C | 0x18, 0x19 | build | ST's C driver + Verino wrapper |
| `lsm6dso` | ST LSM6DSO accelerometer + gyroscope | I2C | 0x6A, 0x6B | build | ST's C driver + Verino wrapper |
| `sht4x` | Sensirion SHT40/41/43/45 temperature, humidity | I2C | 0x44, 0x45, 0x46 | build | Sensirion's C driver + Verino wrapper |
| `bh1750` | ROHM BH1750 ambient light, lux | I2C | 0x23, 0x5C | build | written from the datasheet |
| `ina219` | TI INA219 current, voltage, power | I2C | 0x40..0x4F | build | written from the datasheet |
| `scd4x` | Sensirion SCD40/41 CO2, temperature, humidity | I2C | 0x62 | build | Sensirion's C driver + Verino wrapper |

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
python $VERINO_DIR/tools/drivers.py index .
```

Only MIT, BSD, Apache-2.0, zlib and ISC licences; the original notice stays with the code.

## Licence

Apache-2.0 for the Verino code; vendored third-party code keeps its own licence (see `NOTICE`
and each driver's `LICENSE`).
