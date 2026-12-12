# Test log

## Baseline on 2026-12-12

No test results were supplied at initialization. Earlier results are `UNCONFIRMED`. The table describes activity during documentation setup only.

| Activity | Status |
| --- | --- |
| Compilation | Not run |
| Software tests | Not run |
| Firmware upload | Not performed |
| Physical hardware tests | Not run |

## Hardware and wiring baseline review on 2026-12-12

**Documentation only.** The owner supplied [connections and assignments](WIRING.md), reported physical installation of six ToF sensors, and described ongoing OAK-D development. The prior code and test results are pending. No pass or failure has been established from the wiring record.

| Evidence category | Status for this update |
| --- | --- |
| Compilation and software tests | Not run |
| Firmware upload | Not performed |
| Electrical safety, supply measurements, and I2C responses | Not measured |
| Sensor, drive, drawer, arm, camera, RTC, and display operation | Not tested |
| Earlier results and tested code revisions | UNCONFIRMED |

## MEGA-001

**2026-12-12 · Compilation passed with warnings.** The [initial six-sensor ToF diagnostic](../Arduino/Diagnostics/ToF_6_Initial_Diagnostic/ToF_6_Initial_Diagnostic.ino) built twice outside the sandbox. It occupied the `Movement_Baseline.ino` path at the time. The logs below predate the V4.7.1 import. No upload, serial session, electrical measurement, motion, or physical test was performed.

| Build input | Recorded value |
| --- | --- |
| Source revision | `2f4bbf01682c7907bdd1aff99107d0f54a2d3476` |
| Sketch SHA-256 before and after | `6E4A7896DC203029F0FCB57C52F4CF3F547FF50DBA1DBD787D6381D8E02CCA13` |
| Target | `arduino:avr:mega:cpu=atmega2560` |
| Toolchain | Arduino CLI 1.5.1, Arduino AVR Boards 1.8.8, AVR GCC 7.3.0 |
| Libraries reported by CLI | Wire 1.0 and Adafruit_VL53L0X 1.2.5 |
| Procedure | [Compile-Arduino.ps1](../Tools/Compile-Arduino.ps1) with the [documented settings](DEVELOPMENT_ENVIRONMENT.md), clean build, all warnings enabled |

### Observed runs

The local logs below are under `Build/Arduino/` and excluded from Git.

| Run | Outcome | Log filename |
| --- | --- | --- |
| Sandbox | Exit 1. Windows blocked `avr-g++.exe` with `Illegal System DLL Relocation` during library discovery. No memory report | `Movement_Baseline-20261212-232757-0350662.log` |
| Approved outside sandbox | Exit 0. Compiled and linked | `Movement_Baseline-20261212-232828-9768420.log` |
| Approved repeat after environment restoration fix | Exit 0. Same warning set and memory totals. Arduino process variables matched before and after | `Movement_Baseline-20261212-232924-4788802.log` |

### Results per successful build

- Flash used 22,716 of 253,952 bytes (CLI reports 8%).
- Global variables used 4,118 of 8,192 bytes of SRAM (CLI reports 50%). The remaining 4,074 bytes must accommodate runtime allocations and the stack. Peak usage is `UNCONFIRMED`.
- Zero errors and 50 warnings. Adafruit_VL53L0X produced 35 unused-parameter warnings, nine shift-count overflows, one signed/unsigned comparison, and one possibly uninitialized `PalRangeStatus`. The AVR core's `new.cpp` produced four unused-parameter warnings. None were attributed to the sketch.

Review the library shift and initialization warnings before relying on ranging results. Physical operation and the [D30/D31 side mapping](WIRING.md#installed-tof-sensors) remain `UNCONFIRMED`. This diagnostic contains no drive algorithm.

## ToF handoff

**Historical physical evidence reviewed on 2026-12-12.** The source for these observations is the local `Sherlock_Codex_Handoff/` bundle. No physical test was repeated during repository organization.

- **Initial diagnostic.** The original repository file selects 100 kHz, Adafruit default ranging, 200 ms between normal readings and 2 s between rounds. The historical standard-mode run in `logs/Pasted text(20261210-134056).txt` ended with 12 valid, 345 invalid and 63 errors across 420 attempts. The exact flashed source is `UNCONFIRMED`. Do not assign it a physical pass.
- **Validated configuration.** Compared `diagnostics/Sherlock_6_ToF_Test/Sherlock_6_ToF_Test.ino` with `diagnostics/README.md` and `DEVELOPMENT_HANDOFF.md` sections 7 and 11. The source sets Wire to 50 kHz, selects Adafruit HIGH_ACCURACY and takes one measurement at a time with 1 s after each reading and another 1 s between rounds. The reported external 3.3 V supply and disconnected motors are historical test conditions. Source inspection cannot establish them.
- **Reported result.** All six sensors initialized. The supplied summary covers seven rounds and five readings of round eight over about 64 seconds. It reports 44 of 47 valid, three invalid, no I2C errors and no visible resets. This is a validity count, not a distance accuracy measurement. There is no separate final raw capture or five-minute result. The sketch is a later transcription. “Validated” applies only to the reported standalone configuration. Physical validation of these exact bytes, sustained operation and use during movement remain `UNCONFIRMED`.
- **Side labels.** Both sketches use D26–D31 and addresses 0x30–0x35. They disagree on left and right. [D30/0x34 and D31/0x35 physical sides](WIRING.md#installed-tof-sensors) remain `UNCONFIRMED`.
- **Movement history.** The V4.7.1 floor log `logs/Pasted text(20261209-113951).txt` reports motors enabled. The selected source has `ENABLE_MOTORS=false`. This historical run does not validate the stored build or demonstrate integrated six-ToF navigation.

## MEGA-002

**2026-12-12 · Repository organization, compile only.** Ran [Compile-Arduino.ps1](../Tools/Compile-Arduino.ps1) separately for each preserved sketch outside the sandbox with approval. Target `arduino:avr:mega:cpu=atmega2560`, Arduino CLI 1.5.1, AVR Boards 1.8.8, AVR GCC 7.3.0, clean builds with all warnings enabled. Each exited 0 with zero errors and no missing dependencies. No upload, serial monitor or hardware activation.

| Sketch | Flash / 253,952 B | Global SRAM / 8,192 B | SRAM remaining | Warnings | CLI libraries |
| --- | ---: | ---: | ---: | ---: | --- |
| [V4.7.1](../Arduino/Movement_Baseline/Movement_Baseline.ino) | 27,564 (10%) | 1,837 (22%) | 6,355 B | 4 | Wire 1.0, Pololu VL53L0X 1.3.1 |
| [Initial diagnostic](../Arduino/Diagnostics/ToF_6_Initial_Diagnostic/ToF_6_Initial_Diagnostic.ino) | 22,716 (8%) | 4,118 (50%) | 4,074 B | 50 | Wire 1.0, Adafruit_VL53L0X 1.2.5 |
| [Validated configuration](../Arduino/Diagnostics/ToF_6_Validated_Test/ToF_6_Validated_Test.ino) | 21,024 (8%) | 3,614 (44%) | 4,578 B | 50 | Wire 1.0, Adafruit_VL53L0X 1.2.5 |

Percentages are CLI output. All builds produced four unused-parameter warnings in AVR core `new.cpp`. Each diagnostic also produced 46 Adafruit warnings with the same breakdown as MEGA-001, including shift-count and possible uninitialized-value warnings. No sketch warnings were reported. Runtime memory use is `UNCONFIRMED`.

| Source verification | SHA-256 | Local log under `Build/Arduino/` |
| --- | --- | --- |
| V4.7.1 matches the original handoff file and published hash | `e64b5c59ba30420007e63fad723ca8bdecff73f82de743f3aed37dfd5c83cebd` | `Movement_Baseline-20261212-235223-9350961.log` |
| Initial diagnostic matches the previous baseline path at Git revision `8358728` | `6e4a7896dc203029f0fcb57c52f4cf3f547ff50dba1dbd787d6381d8e02cca13` | `ToF_6_Initial_Diagnostic-20261212-235230-0772163.log` |
| Validated configuration matches the handoff transcription | `6e9ce09db94397330ea7a5a570c63d3a96053a476a64fc6d661023fbed00179d` | `ToF_6_Validated_Test-20261212-235236-6331178.log` |

## MEGA-003

**2026-12-13 · V4.7.2-A stationary candidate · Compilation and software checks passed.** No upload, serial session, hardware activation, physical timing measurement or fault injection. See the [candidate and stationary procedure](../Arduino/Movement_Development/README.md).

| Item | Observed result |
| --- | --- |
| Source | [Sherlock_V4_7_2_A.ino](../Arduino/Movement_Development/Sherlock_V4_7_2_A/Sherlock_V4_7_2_A.ino), SHA-256 `964ff843b308f0ae14d09a2d168ecbb8a61729a03a2d3aca77471fadb6861d7c` |
| Build | [Compile-Arduino.ps1](../Tools/Compile-Arduino.ps1) outside the sandbox with approval, `arduino:avr:mega:cpu=atmega2560`, 50 kHz selection, exit 0. Local log `Build/Arduino/Sherlock_V4_7_2_A-20261213-003749-6858698.log` |
| Toolchain | Arduino CLI 1.5.1, AVR Boards 1.8.8, AVR GCC 7.3.0, Wire 1.0, Pololu VL53L0X 1.3.1. No missing dependencies |
| Flash and SRAM | Flash 18,872 / 253,952 B (7%). Globals 1,110 / 8,192 B (13%). 7,082 B left for stack and other runtime use. Peak usage `UNCONFIRMED` |
| Diagnostics | Zero errors. Four unused `tag` parameter warnings from AVR core `new.cpp` lines 59, 68, 103 and 106. None in the sketch or sensor library |

### Source and binary review

- Reviewed the complete diff against V4.7.1. Drive, signs, pin definitions for motors and encoders, speed, geometry, gains, limits, odometry, heading controller, PI and recovery functions match the baseline. The loop omits movement and planning, and the serial command parser is absent. The disabled PI branch still writes zero. AVR symbol and disassembly inspection found low drive writes and no linked `analogWrite` symbol.
- Compared the baseline and candidate range classification expressions in software across all 16 raw statuses and 65,536 possible distances. All 1,048,576 combinations agreed. This checks classification logic only.
- Installed Wire sources expose timeout functions without the feature macro. AVR `twi.c` checks busy, repeated-start, read, write and STOP waits. Disassembly shows `twi_timeout_us=10000`, reset enabled and TWBR 152 for 50 kHz at 16 MHz. Each wait has its own bound. A transaction sequence can exceed 10 ms. Pololu startup polling uses a separate 200 ms timeout. Its internal transfers expose only the last write status and a sticky Wire flag, so multiple timeouts within one library call can count once and intermediate errors may go undetected.
- D26–D31 use GPIO. No changes to D4–D11 drive channels, D2/D3/D18/D19 encoder interrupts, D22–D25 secondary inputs or timer allocation. The six assigned addresses are distinct from the documented MPU6050, MLX90614 and PCA9685 addresses on D20/D21. Actual responders, group addresses, mixed-voltage pull-ups including AVR Wire, XSHUT compatibility and safe reset behavior remain `UNCONFIRMED`.

### Four-channel loop review

| V4.7.1 lines | Decision for this candidate |
| --- | --- |
| 70, 92–94, 171, 191 motor setup | Keep four wheels in zeroDrive, still, both IK loops, both encoder loops, PI and drive setup. The PWM print loop at 196 is replaced by stationary telemetry. |
| 81–82, 191 XSHUT, 195 failure shutdown | Handle all six in shutdown, sequential release, addressing, continuous start, round-robin polling and failure shutdown. |
| 84, 88, 108, 113, 115 | Keep healthy, permitted, changed, remember and blocked on the original front trio and rear. The minimum remains front-only. Side channels have no decision role. |
| 89, 172, 181 | Replace both sensor reports with six-channel telemetry. The command-only recalibration reset loop is absent along with command input. |

Actual rates, cross-talk, stability, fault behavior, D30/D31 physical orientation and loaded PI timing remain `UNCONFIRMED`. The 100 kHz option was not built or tested. Stationary results and owner approval are pending before V4.7.2-B.

## Recording results

Append a dated entry for each activity. Identify owner-reported results and direct observations separately. Use `UNCONFIRMED` for missing details. Keep earlier entries when recording a retest.

A successful build establishes compilation for the recorded configuration. An upload establishes transfer only. A physical pass requires observed behavior on hardware against the stated expectation. Uploads and hardware activation each require explicit owner approval. Record electrical measurements and operating conditions separately from functional observations.

### Entry template

| Field | Value |
| --- | --- |
| Test ID and date | UNCONFIRMED |
| Activity and feature | UNCONFIRMED |
| Operator or evidence source | UNCONFIRMED |
| Code revision and tool or library versions | UNCONFIRMED |
| Board, hardware setup, and wiring reference | UNCONFIRMED |
| Approval for upload or hardware activation, if applicable | UNCONFIRMED |
| Procedure and conditions | UNCONFIRMED |
| Expected behavior | UNCONFIRMED |
| Observed behavior and supporting evidence | UNCONFIRMED |
| Result, limitations, and follow-up | UNCONFIRMED |
