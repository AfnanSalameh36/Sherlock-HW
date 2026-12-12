# Project progress

## Completed on 2026-12-12

- Inspected the local project. The `Arduino/`, `RaspberryPi/`, and `Documentation/` directories were empty at intake.
- Initialized [development instructions](../AGENTS.md) and the six project reference documents.
- Recorded the project objective, owner-supplied hardware list, and Arduino IDE as the development environment.
- Updated the [inventory](HARDWARE.md), [wiring and master pin map](WIRING.md), [architecture](PROJECT_OVERVIEW.md), and development rules from the owner's hardware and wiring baseline.

## Installation and verification status

The [Arduino CLI workflow](DEVELOPMENT_ENVIRONMENT.md) compiled all three preserved sketches for the Mega 2560. See [MEGA-002](TEST_LOG.md#mega-002) for results and source hashes. No firmware was uploaded or hardware activated.

| Location under Arduino | Purpose and status |
| --- | --- |
| [Movement_Baseline](../Arduino/Movement_Baseline/Movement_Baseline.ino) | Selected V4.7.1, copied unchanged from the handoff. Four ToFs, motors disabled in source. Historical movement trials were partial. Six-sensor movement has not been validated. |
| [Movement_Development](../Arduino/Movement_Development/README.md) | Reserved for approved incremental changes. README only. No V4.7.2 implementation. |
| [ToF_6_Initial_Diagnostic](../Arduino/Diagnostics/ToF_6_Initial_Diagnostic/ToF_6_Initial_Diagnostic.ino) | Original diagnostic formerly at the baseline path. [MEGA-001](TEST_LOG.md#mega-001) covers its earlier builds. No physical pass established for these exact bytes. |
| [ToF_6_Validated_Test](../Arduino/Diagnostics/ToF_6_Validated_Test/ToF_6_Validated_Test.ino) | Handoff transcription matches the [historically successful configuration](TEST_LOG.md#tof-handoff). Its exact binary and long-run behavior are `UNCONFIRMED`. |

Keep `Sherlock_Codex_Handoff/` unchanged. The archive holds superseded V4.6 and V4.7, rejected V4.8 and V4.8.1, and unselected V4.9. Keep those versions and their experiment logs for historical comparison only.

| Subsystem | Evidence supplied | Pending verification |
| --- | --- | --- |
| Six GY-530 ToF sensors | Physically installed. Historical standalone test reported six ready | D30/D31 physical sides `UNCONFIRMED`, XSHUT voltages, repeatability, integration |
| OAK-D | In use for evidence detection development | Camera connection, processing pipeline, detection and capture results |
| Drive | Four JGB37-520 motors, Hall encoders, and two A4950 modules documented | Module identity and ratings, interrupt handling, direction, counts, speed, PID, PWM and timers |
| Environmental sensors and IMU | MQ-2, GY-906 and GY-521 connections documented | MQ-2 DO, calibration, hazard thresholds, IMU orientation and offsets, actual readings |
| Arm and drawer | Six PCA9685 channels and ZK-5AD channel 1 documented | Servo ratings, startup behavior, movement limits, calibration, actuator direction and timeout |
| Raspberry Pi peripherals | DS3231 connected to Pi. GC9A01 SPI wiring and orientation documented | RTC response and timestamps, display operation and orientation |
| Power | Battery, converter settings, and some distribution paths documented | Loaded rail measurements, current budgets, protection, remaining branches |
| Mega–Pi communication | Disconnected and unimplemented | Approved interface, protocol, baud rate if applicable, and integration tests |
| Magnifying-glass lighting | Planned, disconnected, no pin assigned | Actual wiring before control work |

Where only documentation is reported, installation status remains `UNCONFIRMED`. Electrical safety and functional test outcomes for all subsystems remain `UNCONFIRMED`. See [TEST_LOG.md](TEST_LOG.md).

## Open integration risks and next steps

- [ ] Obtain a separate review and approval before movement development. Preserve V4.7.1, its PI settings, and both diagnostic references. The blocking diagnostic loop is unsuitable for movement.
- [ ] Resolve the [wiring review](WIRING.md#integration-checks) items. Prioritize mixed-voltage I2C and XSHUT, power capacity, and startup behavior on D13 and the servo driver. Keep Serial1 unavailable while D18 and D19 serve encoders.
- [ ] Verify the exact A4950 boards, encoder interrupts, PWM and timer use, PCA9685 group addresses, and remaining calibration details. Obtain approval before uploading or activating hardware.
- [ ] Confirm inter-controller communication and evidence workflow requirements before integration. Track build, software, electrical, and physical results separately.
