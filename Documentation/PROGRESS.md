# Project progress

## Mission and development priorities, 2026-12-13

Recorded the owner's [investigation mission](PROJECT_OVERVIEW.md#investigation-mission) and [navigation memory requirements](PROJECT_OVERVIEW.md#navigation-memory-and-recovery). The movement review is complete. The owner approved V4.7.2-A for stationary acquisition and timing only.

1. **Local movement and recovery.** Preserve V4.7.1. It initializes four ToFs, uses relative turns, and stores only the most recent failed action in `lastFailed`. It can return to the original blocked heading or retry a failed direction. Six-sensor movement and independent memory of both failed directions remain unimplemented. The current supervised reverse policy permits a missing rear return, which cannot establish clearance. These gaps require review before implementation and physical validation.
2. **Navigation and exploration.** Once local movement, sensing, avoidance, and recovery are sufficiently reliable, proceed to Mega–Pi integration. The Pi will manage the map, routes, exploration history, evidence locations, and mission progress. Use RGB perception for camera-assisted navigation without assuming metric stereo depth.
3. **Investigation workflow.** End-to-end detection, evidence approach, image and location logging with timestamps, simulated object collection, drawer deposit, resumed exploration, hazard assessment, and final reporting remain unverified.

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
| [Movement_Development](../Arduino/Movement_Development/README.md) | V4.7.2-A compiled at 50 kHz with six continuous ToFs and MPU6050 sampling. No motion commands. [MEGA-003](TEST_LOG.md#mega-003) records the build and software checks. Physical results are `UNCONFIRMED`. |
| [ToF_6_Initial_Diagnostic](../Arduino/Diagnostics/ToF_6_Initial_Diagnostic/ToF_6_Initial_Diagnostic.ino) | Original diagnostic formerly at the baseline path. [MEGA-001](TEST_LOG.md#mega-001) covers its earlier builds. No physical pass established for these exact bytes. |
| [ToF_6_Validated_Test](../Arduino/Diagnostics/ToF_6_Validated_Test/ToF_6_Validated_Test.ino) | Handoff transcription matches the [historically successful configuration](TEST_LOG.md#tof-handoff). Its exact binary and long-run behavior are `UNCONFIRMED`. |

Keep `Sherlock_Codex_Handoff/` unchanged. The archive holds superseded V4.6 and V4.7, rejected V4.8 and V4.8.1, and unselected V4.9. Keep those versions and their experiment logs for historical comparison only.

| Subsystem | Evidence supplied | Pending verification |
| --- | --- | --- |
| Six GY-530 ToF sensors | Physically installed. Historical standalone test reported six ready | D30/D31 physical sides `UNCONFIRMED`, XSHUT voltages, repeatability, integration |
| OAK-D | Owner reports RGB available. Stereo depth unavailable because `CAM_C` is not detected | Cause of missing `CAM_C`, connection details, RGB detection and capture results |
| Drive | Four JGB37-520 motors, Hall encoders, and two A4950 modules documented | Module identity and ratings, interrupt handling, direction, counts, speed, PID, PWM and timers |
| Environmental sensors and IMU | MQ-2, GY-906 and GY-521 connections documented | MQ-2 DO, calibration, hazard thresholds, IMU orientation and offsets, actual readings |
| Arm and drawer | Six PCA9685 channels and ZK-5AD channel 1 documented | Servo ratings, startup behavior, movement limits, calibration, actuator direction and timeout |
| Raspberry Pi peripherals | DS3231 connected to Pi. GC9A01 SPI wiring and orientation documented | RTC response and timestamps, display operation and orientation |
| Power | Battery, converter settings, and some distribution paths documented | Loaded rail measurements, current budgets, protection, remaining branches |
| Mega–Pi communication | Disconnected and unimplemented | Approved interface, protocol, baud rate if applicable, and integration tests |
| Magnifying-glass lighting | Planned, disconnected, no pin assigned | Actual wiring before control work |

Where only documentation is reported, installation status remains `UNCONFIRMED`. See [TEST_LOG.md](TEST_LOG.md) for build results and prior evidence. No new physical test was performed.

## Open integration risks and next steps

- [ ] After separate upload and activation approvals, run the [stationary characterization](../Arduino/Movement_Development/README.md#stationary-characterization). Record timing, acquisition errors and physical D30/D31 identification. Review successful results with the owner before requesting V4.7.2-B approval. Preserve V4.7.1 and both diagnostic references.
- [ ] Resolve the [wiring review](WIRING.md#integration-checks) items. Prioritize mixed-voltage I2C and XSHUT, power capacity, and startup behavior on D13 and the servo driver. Keep Serial1 unavailable while D18 and D19 serve encoders.
- [ ] Verify the exact A4950 boards, encoder interrupts, PWM and timer use, PCA9685 group addresses, and remaining calibration details. Obtain approval before uploading or activating hardware.
- [ ] Confirm inter-controller communication and evidence workflow requirements before integration. Track build, software, electrical, and physical results separately.
