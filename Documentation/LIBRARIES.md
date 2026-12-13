# Software tools and libraries

## Arduino Mega 2560 inventory, 2026-12-12

Arduino IDE 2.3.10 bundles Arduino CLI 1.5.1. The installed Arduino AVR Boards core is `arduino:avr` 1.8.8. See [Development environment](DEVELOPMENT_ENVIRONMENT.md) for the paths, configuration and build command.

The IDE, sketchbook, and AVR core provide 22 libraries reported by `arduino-cli lib list --all --fqbn arduino:avr:mega:cpu=atmega2560` with the IDE directories configured. The last column identifies the sketches that selected each library in [MEGA-002](TEST_LOG.md#mega-002). The script does not install or pin versions.

| Library | Installed version | Source | Used in these builds |
| --- | --- | --- | --- |
| Adafruit BusIO | 1.17.4 | Sketchbook | No |
| Adafruit GFX Library | 1.13.0 | Sketchbook | No |
| Adafruit MLX90614 Library | 2.1.7 | Sketchbook | No |
| Adafruit PWM Servo Driver Library | 3.0.3 | Sketchbook | No |
| Adafruit SSD1306 | 2.5.17 | Sketchbook | No |
| Adafruit_VL53L0X | 1.2.5 | Sketchbook | Both six-ToF diagnostics |
| VL53L0X | 1.3.1 | Sketchbook | V4.7.1 only (Pololu) |
| EEPROM | 2.0 | AVR core | No |
| HID | 1.0 | AVR core | No |
| SoftwareSerial | 1.0 | AVR core | No |
| SPI | 1.0 | AVR core | No |
| Wire | 1.0 | AVR core | All three |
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

V4.7.1 uses Pololu continuous ranging and reads MPU6050 registers directly through Wire. No separate IMU, encoder or motor library was required for this build. The diagnostic sketches use Adafruit single measurements. Preserve their distinct APIs, status conventions and timing. The ESP32 core 3.3.12 and its platform-specific libraries are outside the Mega target.

## V4.7.2-A, 2026-12-13

[MEGA-003](TEST_LOG.md#mega-003) used the same Pololu VL53L0X 1.3.1 and AVR Wire 1.0 as V4.7.1. AVR Boards 1.8.8 exposes `setWireTimeout`, `getWireTimeoutFlag` and `clearWireTimeoutFlag` directly without defining `WIRE_HAS_TIMEOUT`. The candidate requires these APIs at compile time. No new dependency was installed.

## Remaining dependencies

- Any additional requirements for future six-sensor movement, drawer, arm, environmental sensing and inter-controller communication are `UNCONFIRMED`.
- Raspberry Pi OS, runtime, RTC and SPI display support, application, logging and OAK-D package versions remain `UNCONFIRMED`.

Record each confirmed dependency with its source, purpose, version and code revision. Review resource use in [WIRING.md](WIRING.md) and record build and hardware results separately in [TEST_LOG.md](TEST_LOG.md).

## V4.7.2-B

V4.7.2-B retains the V4.7.2-A dependencies and Wire timeout APIs. Its local builds use Arduino CLI 1.6.0, AVR Boards 1.8.8, Wire 1.0 and Pololu VL53L0X 1.3.1.
