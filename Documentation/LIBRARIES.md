# Software tools and libraries

## Arduino Mega 2560 inventory, 2026-12-12

Arduino IDE 2.3.10 bundles Arduino CLI 1.5.1. The installed Arduino AVR Boards core is `arduino:avr` 1.8.8. See [Development environment](DEVELOPMENT_ENVIRONMENT.md) for the paths, configuration and build command.

The IDE, sketchbook, and AVR core provide 22 libraries reported by `arduino-cli lib list --all --fqbn arduino:avr:mega:cpu=atmega2560` with the IDE directories configured. The last column records the libraries selected in [the diagnostic build](TEST_LOG.md#mega-001). The inventory is a snapshot of this machine. The script does not install or pin versions.

| Library | Installed version | Source | Used by Movement_Baseline |
| --- | --- | --- | --- |
| Adafruit BusIO | 1.17.4 | Sketchbook | No |
| Adafruit GFX Library | 1.13.0 | Sketchbook | No |
| Adafruit MLX90614 Library | 2.1.7 | Sketchbook | No |
| Adafruit PWM Servo Driver Library | 3.0.3 | Sketchbook | No |
| Adafruit SSD1306 | 2.5.17 | Sketchbook | No |
| Adafruit_VL53L0X | 1.2.5 | Sketchbook | Yes |
| VL53L0X | 1.3.1 | Sketchbook | No |
| EEPROM | 2.0 | AVR core | No |
| HID | 1.0 | AVR core | No |
| SoftwareSerial | 1.0 | AVR core | No |
| SPI | 1.0 | AVR core | No |
| Wire | 1.0 | AVR core | Yes |
| Arduino_BuiltIn | 1.0.0 | IDE | No |
| Ethernet | 2.0.2 | IDE | No |
| Firmata | 2.5.9 | IDE | No |
| Keyboard | 1.0.6 | IDE | No |
| LiquidCrystal | 1.0.7 | IDE | No |
| Mouse | 1.0.1 | IDE | No |
| SD | 1.3.0 | IDE | No |
| Servo | 1.3.0 | IDE | No |
| Stepper | 1.1.3 | IDE | No |
| TFT | 1.0.6 | IDE | No |

The six-sensor diagnostic at revision `2f4bbf0` uses `Wire.h` for I2C and `Adafruit_VL53L0X.h` for ranging. The separately installed Pololu VL53L0X library has a different API. The ESP32 core 3.3.12 and its platform-specific libraries are outside the Mega target.

## Remaining dependencies

- Requirements for movement, encoders, the drawer, arm, IMU, environmental sensing and inter-controller communication are `UNCONFIRMED`. No dedicated MPU6050 library appeared in this inventory. Its necessity depends on the implementation.
- Raspberry Pi OS, runtime, RTC and SPI display support, application, logging and OAK-D package versions remain `UNCONFIRMED`.

Record each confirmed dependency with its source, purpose, version and code revision. Review resource use in [WIRING.md](WIRING.md) and record build and hardware results separately in [TEST_LOG.md](TEST_LOG.md).
