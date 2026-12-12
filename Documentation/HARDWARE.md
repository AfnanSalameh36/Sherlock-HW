# Hardware inventory

The owner supplied this baseline on 2026-12-12. Specifications and settings below are reported values. Installation, electrical safety, and physical test results are tracked separately in [PROGRESS.md](PROGRESS.md) and [TEST_LOG.md](TEST_LOG.md). See [WIRING.md](WIRING.md) for connections and channel assignments.

## Computing, vision, and Pi peripherals

| Component | Documented specification or use |
| --- | --- |
| Arduino Mega 2560 | Low-level control, developed with Arduino IDE |
| Raspberry Pi 4 Model B | 4 GB RAM, high-level processing, vision, logging, and application communication |
| OAK-D camera | RGB perception available for evidence detection development. Stereo depth unavailable because `CAM_C` is not detected (owner report, 2026-12-13). |
| DS3231 | Real-time clock on Raspberry Pi I2C |
| GC9A01 | Round 1.28-inch TFT, 240 × 240 pixels, SPI, 180° orientation |

The cause of the `CAM_C` detection failure is `UNCONFIRMED`. Do not assume metric stereo depth is available. Board revisions, controller power paths, OAK-D variant, camera interface, and camera power requirements are `UNCONFIRMED`.

## Drive and sensing

| Component | Documented specification or use |
| --- | --- |
| 4 × JGB37-520 DC gear motors | Hall encoders, 12 V DC, listed 90:1 reduction, selected no-load speed of 110 RPM at 12 V per owner's hardware reference |
| Wheels | 65 mm diameter, 26 mm width |
| 2 × A4950 dual-channel driver modules | Driver 1 serves the front pair and Driver 2 the rear pair. These supersede any TB6612 references. |
| 6 × VL53L0X-V2 GY-530 | Physically installed time-of-flight distance sensors, each with a dedicated shutdown line |
| MQ-2 | Gas/smoke sensor with analog output |
| MLX90614 GY-906 | Infrared temperature sensor |
| MPU6050 GY-521 | Inertial measurement unit (IMU) |

**UNCONFIRMED** — motor stall current, driver module revisions and ratings, encoder output characteristics and counts per wheel revolution, inversion, PID gains, and calibrated speeds. The reference RPM is a no-load specification. Sensor ranges, MQ-2 calibration and thresholds, IMU orientation, and calibration offsets also remain `UNCONFIRMED`.

## Drawer and arm

| Component | Documented specification or use |
| --- | --- |
| ZK-5AD | Dual-channel DC motor driver, channel 1 only |
| Mini linear actuator | 12 V, 125 mm stroke, evidence drawer |
| PCA9685 | 16-channel PWM servo driver, 5 V logic and separate 6 V servo supply |
| 2 × DS3235 | Base rotation and shoulder |
| 1 × MG996R | Elbow |
| 3 × MG90S | Wrist rotation, wrist vertical, and gripper |

**UNCONFIRMED** — actuator model, load, current, opening and closing directions, travel time, limit-switch behavior, and maximum safe activation duration. Verify each installed servo variant's voltage rating, current, torque, travel, pulse limits, direction, home position, and safe movement sequence.

## Power and planned lighting

| Component | Documented specification or setting |
| --- | --- |
| Main battery | 3S LiPo, 11.1 V nominal, 12.6 V fully charged, 5200 mAh, 60C, XT60 connector |
| XY-3606T | DC-DC USB buck converter, nominal 5.2 V output |
| HENGE adjustable UBEC | Configured for 6 V servo power |
| External adjustable buck | 3.3 V sensor supply. Visually identified as LM2596-type, exact model `UNCONFIRMED` |
| White 5 V COB LED strip and XY-MOS MOSFET switch module | Planned magnifying-glass illumination, not connected |

Converter current capacities, actual loaded voltages, fuse ratings, and final distribution branches are `UNCONFIRMED`. Verify the nominal 12 V motor and actuator supply paths against the battery voltage range. The XY-3606T load and source of regulated 5 V are `UNCONFIRMED`.

Record remaining quantities, exact part identifiers, revisions, and specification sources as they become available. Unlisted details remain `UNCONFIRMED`.
