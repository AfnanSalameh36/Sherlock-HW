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

**2026-12-12 · Compilation passed with warnings.** The [six-sensor ToF diagnostic](../Arduino/Movement_Baseline/Movement_Baseline.ino) built twice outside the sandbox. No upload, serial session, electrical measurement, motion, or physical test was performed.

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
