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

## V4.7.2-A owner stationary results

The owner accepted the initial stationary sensor-integration pass on 2026-12-13 and physically confirmed D30/0x34 as left and D31/0x35 as right. This supersedes the side-mapping uncertainty in the historical records above.

- Approximately 40 seconds of available measurement at a reported 50 kHz, with motors disabled. Six of six ToFs worked. There were 3,875 valid measurements out of 3,876, one OOR, zero invalid measurements, zero I²C communication errors and zero Wire timeouts.
- Maximum IMU sample gap was 17.12 ms, maximum sensor measurement gap 125 ms, maximum control-loop duration 8.14 ms, and maximum idle PI interval 105.02 ms.
- The startup banner repeated during calibration. No subsequent reset was visible during measurement. The reason for the repeat, long-duration stability, and operation under motor load remain `UNCONFIRMED`.

## V4.7.2-B compile and software checks

On 2026-12-13 both configurations compiled with exit code 0 for `arduino:avr:mega:cpu=atmega2560` using CLI 1.6.0, AVR Boards 1.8.8, AVR GCC 7.3.0, Wire 1.0 and Pololu VL53L0X 1.3.1. The PowerShell wrapper could not start because `pwsh` was unavailable on PATH. The installed CLI was run directly with clean, verbose builds and all warnings enabled.

| Configuration | Flash bytes | Static SRAM bytes | Local log under Build/Arduino |
| --- | ---: | ---: | --- |
| Default, motor output disabled | 24,690 | 1,292 | Sherlock_V4_7_2_B-20261213-091359-default.log |
| Motor-enabled, compile only | 27,002 | 1,400 | Sherlock_V4_7_2_B-20261213-091359-motor-enabled-compile-only.log |

Both builds emitted four unused-parameter warnings in AVR core `new.cpp`. Source comparisons confirmed preserved acquisition, drive functions, pins and movement constants. A host-side JavaScript translation of the planner, with a stub clock, range inputs and drive, exercised the 60° opposite turn, yaw wrap, interrupted turn, rear OOR during reverse, short forward failure, side wall during forward motion, and the stop after both branches failed.

No firmware upload, serial session, or hardware activation was performed. Actual startup output levels, 250 mm lateral threshold, timing under load, pose estimates, and physical recovery remain `UNCONFIRMED`. Pause and resume retention was reviewed in source and requires runtime validation.

## V4.7.2-B owner stationary physical validation

**2026-12-13. Passed, owner-reported.** Motor-disabled B operated all six ToF sensors at a reported I²C rate of 50 kHz. Across approximately 129 seconds, the owner recorded 12,455 valid measurements and zero invalid measurements, OOR measurements, I²C errors or Wire timeouts. No reset was visible during the supplied observation. Motors remained disabled throughout.

| Timing measurement | Maximum |
| --- | ---: |
| IMU sample gap | 17.132 ms |
| ToF measurement gap | 126 ms |
| Control-loop duration | 8.296 ms |
| Idle PI interval | 106.788 ms |

This pass covers stationary sensing and idle timing. Loaded motion, physical recovery, startup pin levels, and extended stability remain `UNCONFIRMED`.

## V4.7.2-B supervised build and regression review

**2026-12-13. Compile and host checks passed.** Arduino CLI 1.6.0, AVR Boards 1.8.8, AVR GCC 7.3.0, Wire 1.0 and Pololu VL53L0X 1.3.1 built both configurations for `arduino:avr:mega:cpu=atmega2560`. The documented PowerShell wrapper could not launch because `pwsh` was unavailable on PATH. Clean direct CLI builds both returned exit code 0, each with four unused-parameter warnings in AVR core `new.cpp`.

| Configuration | Flash | Static SRAM | Local log under Build/Arduino/B-supervised-20261213-092625 |
| --- | ---: | ---: | --- |
| Stationary default | 24,690 B | 1,292 B | stationary/compile.log |
| Supervised motor-enabled | 27,212 B | 1,400 B | motor-enabled/compile.log |

The telemetry-only addition is compiled into the supervised build. The stationary default retains its original telemetry and memory figures. Host checks exercised the translated B planner and serial parser with stubbed input, clock and drive. Cases passed for idle reset, rejection of incomplete start and motor-disabled start, continuous forward entry, opposite turn and yaw wrap, interrupted turn, pause/resume with failure retention, side wall during forward motion, rear OOR during reverse, both branches failing, and rejection of start/resume after a simulated latched fault.

Source review verified the 10 ms AVR Wire timeout with TWI reset, a sticky timeout check across transactions and Pololu calls, and a 200 ms Pololu initialization timeout. Runtime polls check data-ready once and advance to the next sensor even on errors. The Wire limit applies to individual wait phases, and a control-loop pass can involve multiple phases. Hardware fault injection, motor-enabled telemetry timing, and physical stop behavior remain `UNCONFIRMED`. No upload or hardware activation was performed during this preparation.

## V4.7.2-B supervised upload and stationary startup, 2026-12-13

The owner approved the upload and confirmed physical isolation of drive, drawer, and servo power. Exclusive access to COM10 passed before upload. AVRDUDE 8.0-arduino.1 used the Mega 2560 `wiring` bootloader at 115200 baud, read device signature `1E 98 01`, wrote and read back all 27,212 flash bytes, and exited 0. The existing artifact was `Build/Arduino/B-supervised-20261213-092625/motor-enabled/Sherlock_V4_7_2_B.ino.hex` under `D:\Sherlock-HW`. Its SHA-256 was `F4F535BFE3077911DD8D022CF8D799F3B30A7D9E7313631EC29AC1F3ABB643F4`.

**Stationary startup failed.** The receive-only capture at 115200 baud included `FAULT: IMU INIT FAILED` and `FAULT: TOF INIT FAILED`. The firmware reported `en=1 stage=9 imu=0 tof=0 to=2` through the last observed status at `ms=20000`. Stage 9 is `FAULT`. Complete wheel frames showed zero target RPM, measured RPM, and PWM for each of wheels 0–3. Sensor rail voltage, the cause of the two initialization failures, and physical drive-input and D13 levels during reset remain `UNCONFIRMED`.

COM10 was closed after capture. No serial commands were sent. No recompile, firmware source or parameter edits, or actuator activation occurred.

## V4.7.3 progressive recovery

**2026-12-13 · Owner report for B.** The later physical test confirmed operation of the four motors, four encoders, six ToFs, IMU, forward motion, PI speed control and 30° rotation. This report does not establish the cause of the earlier startup failure or validate V4.7.3. Exact test build, logs, calibration accuracy and stopping distances are `UNCONFIRMED`.

**Build checks.** [New sketch](../Arduino/Movement_Development/Sherlock_V4_7_3/Sherlock_V4_7_3.ino) derived from B at `2f09c32`. Final SHA-256 `12fcab3f4238fd8738e68c00c4ba72b39c1e847cb98666dfff768230db552c73`. The preserved B working file remained `09dcb7bbff42a87321b5a11aeb0b62404b84b4d453e091ba452cbd3458906739`. Its source defaults to motor output enabled. V4.7.3 defaults to disabled.

Target `arduino:avr:mega:cpu=atmega2560`, Arduino CLI 1.5.1 bundled with the IDE, AVR Boards 1.8.8, AVR GCC 7.3.0, Wire 1.0 and Pololu VL53L0X 1.3.1. The project script compiled the default builds. The CLI compiled the optional configuration separately using `compiler.cpp.extra_flags=-DSHERLOCK_ENABLE_MOTORS=1`. Clean builds with all warnings enabled exited 0. Each emitted four unused-parameter warnings in AVR core `new.cpp` at 59, 68, 103 and 106. No missing dependencies, sketch warnings or errors.

| Compile only | Flash / 253,952 B | Static SRAM / 8,192 B | Local log under Build/Arduino |
| --- | ---: | ---: | --- |
| Preliminary disabled build before interruption and telemetry refinements | 31,496 B | 2,234 B | Sherlock_V4_7_3-20261213-124657-0704202.log |
| Final disabled default | 31,568 B | 2,234 B | Sherlock_V4_7_3-20261213-125023-0936986.log |
| Final supervised option | 34,004 B | 2,342 B | Sherlock_V4_7_3-option-20261213-125030.log |

**Source checks.** Compared hardware constants, encoder handlers and odometry, drive and PI including stall handling, IMU calibration and integration, Wire and ToF setup, polling and classification, initial direction scores and loop order against B. No pin, PWM, timer, interrupt or bus changes. The sketch retains B's D30/0x34 and D31/0x35 labels per the [owner record](WIRING.md#installed-tof-sensors). Confirm orientation on the assembly before motion. The older generic instructions and early diagnostics disagree about the side mapping.

**Host logic checks.** [Recovery473.cpp](../Tools/Tests/Recovery473/Recovery473.cpp) includes the actual sketch against inert local headers. MSVC x64 ran both configurations using synthetic 100 ms ticks, ranges, headings, positions and commands. All 13 test groups passed. Coverage included disabled start and PWM, front speed/OOR handling, mirrored 30° to 45° turns, both progress criteria, interrupted backoff, H0/P0 return, obstructed return, failure memory, a short forward probe, rear stop, I2C/invalid/stale readings, pause, timeout, a lost corner before refinement, post-stop freshness and the right tie-break.

- With FL/FC/FR = 520/530/170 mm, clear sides and rear, the next target after H0 − 30° was H0 − 45°. The left angle failure bit was set and the whole-direction failure mask stayed zero.
- The first clear-return fixture left FR at 380 mm when the 90 mm step required 390 mm. The planner refused the translation. The clear fixture now supplies 500 mm and a separate regression verifies refusal at 380 mm. Review also caught a possible skipped target after corner OOR. The final sketch resumes TURN and the regression passed.
- To repeat from a Visual Studio Developer PowerShell at the repository root, run the following with the test include directory only for this host build.

```powershell
foreach ($flag in 0,1) {
    $exe = Join-Path $env:TEMP "Sherlock-host-$flag.exe"
    $obj = Join-Path $env:TEMP "Sherlock-host-$flag.obj"
    cl.exe /nologo /std:c++17 /EHsc /I Tools/Tests/Recovery473 /DSHERLOCK_ENABLE_MOTORS=$flag /Fo"$obj" /Fe"$exe" Tools/Tests/Recovery473/Recovery473.cpp
    if ($LASTEXITCODE -ne 0) { throw "Host compilation failed" }
    & $exe
    if ($LASTEXITCODE -ne 0) { throw "Recovery test failed" }
}
```

No upload, serial session or physical activation. The host checks inject pose and do not model wheel dynamics, gyro drift, sensor geometry, AVR execution timing or stopping distance. [Provisional settings and limitations](../Arduino/Movement_Development/README.md#changed-settings-and-limits) require supervised physical validation.

## V4.7.3.1 backoff

**2026-12-13 · Owner observation on V4.7.3.** Both corners initially prevented a turn. Backoff ran from about 27 to 44.5 s despite little movement after 31.5 s, about 3.7 RPM requested and zero measured, with two temporary rear OOR holds. A right 30° turn succeeded. The later FR I2C hold and IMU I2C fault remain separate and unexplained.

**Compile only.** [V4.7.3.1](../Arduino/Movement_Development/Sherlock_V4_7_3_1/Sherlock_V4_7_3_1.ino) SHA-256 `1bff0008de80eec7c82799813643d77c77603c2a0afb0478456698bd1a6ce788`. Existing V4.7.3 at task start and finish was `de4446dbd5575f80251c23e826388a91dd78389edadc2040f62e2f5a0084cca5` with motor default 1. Reviewed the full diff. PI, turn scoring, angles, history, RETRACE, hardware, acquisition and I2C fault logic stayed intact.

Arduino CLI 1.5.1, AVR Boards 1.8.8, AVR GCC 7.3.0, Wire 1.0, Pololu VL53L0X 1.3.1, `arduino:avr:mega:cpu=atmega2560`. Both builds exited 0, each with four unused-parameter warnings in core `new.cpp` only.

| Configuration | Flash | Static SRAM | Log in Build/Arduino |
| --- | ---: | ---: | --- |
| Default disabled, project script | 33,062 B | 2,291 B | Sherlock_V4_7_3_1-20261213-132853-9124871.log |
| Supervised option, CLI compile only | 35,466 B | 2,399 B | Sherlock_V4_7_3_1-option-20261213-132902.log |

**Host simulation.** Ran the MSVC procedure above with [Backoff4731.cpp](../Tools/Tests/Recovery473/Backoff4731.cpp) in place of Recovery473.cpp. Eight groups passed across both flags. Synthetic input starting at 27 s included two rear OOR interruptions, zero progress from 31.5 s and simulated right clearance after the stop. The planner requested +30° at 33.2 s. Intermediate distances and exact hold timings were synthetic. This is not a prediction of floor timing.

Also verified early clearance and post-settle freshness, zero output at the old 3.7 RPM residual, a one-second active no-progress stop, retained travel, distance cutoff, expiry during repeated holds, rear emergency stop and FR hold followed by an IMU fault. All 13 earlier regression groups passed using a temporary copy pointing to the new sketch. No upload or hardware activation. Validate physical braking distance, traction and sensor timing separately.

## V4.7.3.2 rear OOR

**2026-12-13 · Software checks only.** The owner reported intermittent REAR OOR between valid readings around 600–680 mm on the preceding version. [New sketch](../Arduino/Movement_Development/Sherlock_V4_7_3_2/Sherlock_V4_7_3_2.ino) SHA-256 `d1cc17837e4b944874f6d549398b7ad4887b755043c61c250dc63d35b7d36b84`. Local V4.7.3.1 remained `a1e024b2106728993ce3cb1860ba13cebe3066a09796abe938548a3181535450` with motor flag 1. Full diff reviewed. No pin, timer, PI, bus, classifier, scoring, angle, odometry or backoff budget changes.

Arduino CLI 1.5.1, AVR Boards 1.8.8, AVR GCC 7.3.0, Wire 1.0 and Pololu VL53L0X 1.3.1. Both clean builds for `arduino:avr:mega:cpu=atmega2560` exited 0 with four unused-parameter warnings each in AVR core `new.cpp` and zero errors.

| Configuration | Flash | Static SRAM | Local log under Build/Arduino |
| --- | ---: | ---: | --- |
| Default disabled, project script | 33,584 B | 2,297 B | Sherlock_V4_7_3_2-20261213-152101-5465528.log |
| Supervised option, CLI compile only | 35,988 B | 2,405 B | Sherlock_V4_7_3_2-option-20261213-152110.log |

[Rear4732.cpp](../Tools/Tests/Recovery473/Rear4732.cpp) ran against the sketch using the V4.7.3 MSVC host procedure with inert headers and 100 ms synthetic ticks. Eight groups passed across both flags. Covered disabled startup, both branches at 30/45/60°, HOME, opposite turns, intermittent OOR in backoff, reverse retrace, valid 200 mm reverse and 150 mm rotation stops, persistent OOR stopping at 500 ms with valid-return recovery, invalid/stale/I2C holds, forward monitoring and simultaneous side OOR. No upload, serial session or physical activation. Hardware latency, coast, false OOR near obstacles and reliability of the provisional window remain `UNCONFIRMED`.
