# Project progress

## V4.7.3.2 rear OOR

The owner observed intermittent rear OOR between 600–680 mm measurements. [V4.7.3.2](../Arduino/Movement_Development/README.md#v4732-rear-oor) permits bounded provisional rear clearance. [Build and host checks](TEST_LOG.md#v4732-rear-oor) passed. Physical behavior during dropouts, actual stopping distance and the separate I2C issue remain `UNCONFIRMED`.

## V4.7.3.1 backoff optimization

The owner reported a prolonged V4.7.3 backoff followed by a successful right turn and a separate I2C fault. The [new candidate](../Arduino/Movement_Development/README.md#v4731-backoff-optimization) defaults to motors disabled. [Software checks](TEST_LOG.md#v4731-backoff) passed. Loaded minimum RPM, coast, early turn clearance and interruption timing remain `UNCONFIRMED`. The I2C fault remains unresolved.

## Mission and development priorities, 2026-12-13

Recorded the owner's [investigation mission](PROJECT_OVERVIEW.md#investigation-mission) and [navigation memory requirements](PROJECT_OVERVIEW.md#navigation-memory-and-recovery). The movement review is complete. The owner accepted the initial V4.7.2-A stationary pass and approved development of V4.7.2-B.

1. **Local movement and recovery.** Preserve V4.7.1, V4.7.2-A and V4.7.2-B. The owner reports working B drive, encoders, sensing, PI, forward movement and 30° turns. [V4.7.3](../Arduino/Movement_Development/README.md#v473-progressive-recovery) adds progressive verification and measured return steps. Both build options and host checks passed. Physical V4.7.3 recovery remains `UNCONFIRMED`. See [test evidence](TEST_LOG.md#v473-progressive-recovery).
2. **Navigation and exploration.** Once local movement, sensing, avoidance, and recovery are sufficiently reliable, proceed to Mega–Pi integration. The Pi will manage the map, routes, exploration history, evidence locations, and mission progress. Use RGB perception for camera-assisted navigation without assuming metric stereo depth.
3. **Investigation workflow.** End-to-end detection, evidence approach, image and location logging with timestamps, simulated object collection, drawer deposit, resumed exploration, hazard assessment, and final reporting remain unverified.

## V4.7.2-B stationary validation and supervised preparation, 2026-12-13

The owner reported a stationary pass with motors disabled and all six ToFs operational at 50 kHz. Over approximately 129 seconds there were 12,455 valid measurements, zero invalid or OOR measurements, zero I²C errors or Wire timeouts, and no visible resets. Maximum gaps were 17.132 ms for IMU samples and 126 ms for ToF measurements. Maximum control-loop duration was 8.296 ms and maximum idle PI interval was 106.788 ms. [Stationary evidence](TEST_LOG.md#v472-b-owner-stationary-physical-validation)

The separate motor-enabled build compiled with wheel telemetry and an explicit serial start requirement. Pending supervised tests cover single-obstacle avoidance, failed-direction recovery, and continuous navigation among multiple obstacles. Verify reset behavior, including drive inputs and D13, before hardware activation. Physical clearance, stop response and timing under load remain `UNCONFIRMED`. [Build and regression review](TEST_LOG.md#v472-b-supervised-build-and-regression-review)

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
| [Movement_Development](../Arduino/Movement_Development/README.md) | The owner accepted V4.7.2-A stationary characterization at 50 kHz and approved V4.7.2-B recovery development. [Stationary results](TEST_LOG.md#v472-a-owner-stationary-results) and [V4.7.2-B](../Arduino/Movement_Development/README.md#v472-b-obstacle-recovery) track the evidence and implementation. |
| [ToF_6_Initial_Diagnostic](../Arduino/Diagnostics/ToF_6_Initial_Diagnostic/ToF_6_Initial_Diagnostic.ino) | Original diagnostic formerly at the baseline path. [MEGA-001](TEST_LOG.md#mega-001) covers its earlier builds. No physical pass established for these exact bytes. |
| [ToF_6_Validated_Test](../Arduino/Diagnostics/ToF_6_Validated_Test/ToF_6_Validated_Test.ino) | Handoff transcription matches the [historically successful configuration](TEST_LOG.md#tof-handoff). Its exact binary and long-run behavior are `UNCONFIRMED`. |

Keep `Sherlock_Codex_Handoff/` unchanged. The archive holds superseded V4.6 and V4.7, rejected V4.8 and V4.8.1, and unselected V4.9. Keep those versions and their experiment logs for historical comparison only.

| Subsystem | Evidence supplied | Pending verification |
| --- | --- | --- |
| Six GY-530 ToF sensors | V4.7.2-A reported six working channels. Owner confirmed D30/0x34 left and D31/0x35 right | XSHUT voltages, startup repeatability, long-duration stability, operation under motor load |
| OAK-D | Owner reports RGB available. Stereo depth unavailable because `CAM_C` is not detected | Cause of missing `CAM_C`, connection details, RGB detection and capture results |
| Drive | Four JGB37-520 motors, Hall encoders, and two A4950 modules documented | Module identity and ratings, interrupt handling, direction, counts, speed, PID, PWM and timers |
| Environmental sensors and IMU | MQ-2, GY-906 and GY-521 connections documented | MQ-2 DO, calibration, hazard thresholds, IMU orientation and offsets, actual readings |
| Arm and drawer | Six PCA9685 channels and ZK-5AD channel 1 documented | Servo ratings, startup behavior, movement limits, calibration, actuator direction and timeout |
| Raspberry Pi peripherals | DS3231 connected to Pi. GC9A01 SPI wiring and orientation documented | RTC response and timestamps, display operation and orientation |
| Power | Battery, converter settings, and some distribution paths documented | Loaded rail measurements, current budgets, protection, remaining branches |
| Mega–Pi communication | Disconnected and unimplemented | Approved interface, protocol, baud rate if applicable, and integration tests |
| Magnifying-glass lighting | Planned, disconnected, no pin assigned | Actual wiring before control work |

Where only documentation is reported, installation status remains `UNCONFIRMED`. See [TEST_LOG.md](TEST_LOG.md) for build results and prior evidence. The stationary B result above is owner-reported.

## Open integration risks and next steps

- [ ] After separate upload and activation approvals, verify V4.7.3 startup, both sweep directions, stopping margins, backtracking accuracy, sensor interruptions and timing under motor load. The earlier B initialization failure and repeated A startup banner remain unexplained.
- [ ] Resolve the [wiring review](WIRING.md#integration-checks) items. Prioritize mixed-voltage I2C and XSHUT, power capacity, and startup behavior on D13 and the servo driver. Keep Serial1 unavailable while D18 and D19 serve encoders.
- [ ] Verify the exact A4950 boards, encoder interrupts, PWM and timer use, PCA9685 group addresses, and remaining calibration details. Obtain approval before uploading or activating hardware.
- [ ] Confirm inter-controller communication and evidence workflow requirements before integration. Track build, software, electrical, and physical results separately.
