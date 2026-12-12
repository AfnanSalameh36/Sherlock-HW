# Sherlock project overview

Sherlock is a graduation project to build an autonomous indoor crime-scene investigation assistant. This architecture reflects the owner's hardware and wiring baseline of 2026-12-12. The objectives below describe intended behavior. End-to-end operation and acceptance criteria remain `UNCONFIRMED`.

## Project objectives

- Navigate indoor spaces autonomously, detect obstacles, and avoid collisions.
- Assess environmental hazards using sensor readings. Calibrated hazard thresholds are `UNCONFIRMED`.
- Detect potential evidence with AI, capture images, and record timestamps and approximate locations.
- Collect lightweight 3D-printed demonstration objects with the arm and place them in the evidence drawer.
- Generate an investigator report.

## System architecture

| Subsystem | Responsibility and interfaces |
| --- | --- |
| Arduino Mega 2560 | Low-level hardware control. Two A4950 dual-channel driver modules control four geared DC motors with Hall encoder feedback. The ZK-5AD drives the drawer actuator. The PCA9685 supplies PWM for six arm servos. |
| Mega sensing | Six installed ToF sensors, the infrared temperature sensor, IMU, and PCA9685 share the Mega I2C bus. Each ToF sensor has its own XSHUT line. The MQ-2 analog output goes to A0. |
| Raspberry Pi 4 Model B, 4 GB | High-level processing, computer vision, evidence logging, and application communication. The Pi has a DS3231 RTC on its own I2C bus and a GC9A01 display on SPI. |
| OAK-D | In use for evidence detection development. The exact variant, physical host connection, power, and processing pipeline are `UNCONFIRMED`. |
| Power | 3S LiPo battery, XY-3606T USB buck, external 3.3 V sensor buck, and 6 V servo UBEC. Final distribution and measured capacity under load are `UNCONFIRMED`. |
| Lighting | Magnifying-glass illumination is planned and disconnected. No control pin is assigned. |

## Integration status

**The Mega and Pi are not connected to each other.** Their communication link has not been implemented. No physical interface, protocol, or baud rate is approved. D18 and D19 serve the rear encoders, excluding Serial1 without an approved redesign. USB Serial, Serial2, and Serial3 are candidates for later evaluation only.

Navigation coordination, the approximate location method, evidence data exchange, application interface, and report format are `UNCONFIRMED`. See [progress](PROGRESS.md) for installation and verification status.

## Workspace

- [Movement_Baseline](../Arduino/Movement_Baseline/Movement_Baseline.ino) preserves V4.7.1, the selected four-ToF movement reference. It handles three front sensors and one rear sensor. Six-sensor movement remains unverified.
- [Movement_Development](../Arduino/Movement_Development/README.md) is reserved for incremental work after separate approval. No V4.7.2 firmware has been created.
- `Arduino/Diagnostics/` separates the initial six-ToF diagnostic from the transcription of the historically successful configuration. See [test evidence](TEST_LOG.md#tof-handoff) for the limits of that result.
- `Sherlock_Codex_Handoff/` is a local, untracked reference bundle containing the original sources, history, failed experiments, and logs. Preserve it unchanged. Archived versions are excluded from active development.
- [Tools/Compile-Arduino.ps1](../Tools/Compile-Arduino.ps1) builds individual sketches with the Arduino IDE toolchain. `Build/Arduino/` retains local logs.
- `RaspberryPi/` is the workspace for Raspberry Pi software.
- `Documentation/` contains [hardware specifications](HARDWARE.md), [physical wiring](WIRING.md), [software dependencies](LIBRARIES.md), [progress](PROGRESS.md), and [test evidence](TEST_LOG.md).

See [AGENTS.md](../AGENTS.md) for development rules and approval requirements.
