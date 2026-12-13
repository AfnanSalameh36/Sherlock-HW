# Movement development

## V4.7.2-A stationary characterization candidate

[Sherlock_V4_7_2_A.ino](Sherlock_V4_7_2_A/Sherlock_V4_7_2_A.ino) derives from the preserved [V4.7.1 baseline](../Movement_Baseline/Movement_Baseline.ino). It measures six-channel acquisition alongside the MPU6050 and idle encoder/PI updates. A compile-time assertion requires `ENABLE_MOTORS=false`. There is no command input or navigation dispatch. Recovery logic is unchanged and inactive. See [MEGA-003](../../Documentation/TEST_LOG.md#mega-003) for software evidence.

| Role | Telemetry | XSHUT | Address |
| --- | --- | --- | --- |
| Front right | FR | D26 | 0x30 |
| Front center | FC | D27 | 0x31 |
| Front left | FL | D28 | 0x32 |
| Rear | REAR | D29 | 0x33 |
| Side A | SIDE_A | D30 | 0x34 |
| Side B | SIDE_B | D31 | 0x35 |

Physical side orientation is **UNCONFIRMED**. Only FR, FC and FL participate in the retained front minimum. Side readings are diagnostic only.

### Acquisition and timing

- The sketch holds all six XSHUT pins low and releases one at a time as a high-impedance input. It checks that 0x29 and each destination are free before use, then checks the new address and disappearance of 0x29. A ToF setup failure shuts down the entire bank. Keep the robot still through startup settling and the original 1,000-sample gyro calibration. Continuous ranging starts after calibration to avoid reading buffered pre-calibration data.
- `I2C_HZ` selects `50000UL` (initial build) or `100000UL` (comparison build). Recompile using the [project script](../../Documentation/DEVELOPMENT_ENVIRONMENT.md#compile-a-sketch) after an approved change. The sketch sets SCL after Wire startup, sensor initialization, continuous start and timeout handling. Verify actual SCL electrically.
- Each Pololu sensor requests a 33 ms budget and 60 ms continuous period. Every 10 ms at most one channel gets a ready check. The index advances even on errors. Expect roughly 60 ms between visits per channel. Missed readiness or a delayed loop can extend the interval between results to 120 ms or more. There is no sensor-ready wait in the loop.
- A ready poll transfers 4 bytes for status, 15 for the result and 3 for clear, including addresses. At nine clocks per byte that is about 3.96 ms at 50 kHz or 1.98 ms at 100 kHz. A gyro read adds about 1.62 or 0.81 ms respectively. These estimates exclude start/stop overhead, software, interrupts, retries on later visits and clock stretching.
- IMU service runs before and after polling, with a 10 ms minimum since the previous completed sample. A failed read or gap over 50 ms stops IMU updates. ToF reporting continues. Idle PI scheduling uses the original 100 ms threshold. Actual timing under motion remains `UNCONFIRMED`.

### Reading the 115200 baud output

The sketch sends a group approximately once per second. It formats one line at a time and queues only available TX space. Rows are sampled individually. Counters and maxima accumulate until reset.

| Field | Interpretation |
| --- | --- |
| `up_ms`, `Hz`, `imu_init`, `imu_live`, `tof`, `wire_to` | Uptime, requested SCL, IMU configuration success, current IMU sampling, whole-bank startup success and observed Wire timeout flags. |
| `imu_max`, `loop_max`, `pi`, `pi_max` | Microseconds. Maximum completed IMU interval, maximum loop start interval, latest and maximum PI call intervals. `dt_ms` is the latest scheduler interval supplied to PI after conversion to seconds. Zero before measurement. |
| First letter after channel | Startup stage. N unattempted, F failed, C configured, R continuous start accepted. If `tof=0` the whole bank is off regardless of earlier stages. |
| Next letter and `*` | U unseen, V valid, I invalid, O out of range, E communication error. An asterisk means unseen or older than 250 ms. OOR does not establish clearance. |
| `mm`, `raw`, `age`, `gap` | Last received distance and raw device status, milliseconds since successful read and clear, and maximum interval between such results. Age includes invalid/OOR samples and measures time since receipt. E retains previous data. Before first receipt, zero fields are placeholders. |
| `V/I/O/E` | Counts of valid, invalid, OOR and failed runtime polls per channel. A not-ready poll leaves the sample and counts unchanged. |

### Stationary characterization

1. Obtain separate upload and hardware approvals first. Verify the [electrical and startup checks](../../Documentation/WIRING.md#integration-checks), external regulated 3.3 V sensor supply and XSHUT levels. Keep drive, drawer and servo power isolated. Secure the chassis and leave it still through calibration.
2. Capture 115200 baud telemetry at 50 kHz for at least one minute. Check `imu_init=1 imu_live=1 tof=1`, six R states, advancing counts, ages and maximum gaps. Record timeouts, errors, stale flags, IMU and loop maxima and PI intervals.
3. Place a flat target about 30 cm in front of each sensor in turn, holding it still for several reports. Remove it between positions. Repeat both physical sides from the robot's perspective. Record which side consistently changes SIDE_A and which changes SIDE_B. If ambiguous, keep both `UNCONFIRMED`.
4. Save observations in the [test log](../../Documentation/TEST_LOG.md). Investigate failed starts, lost IMU sampling, timeouts, errors, stale channels or inconsistent responses before judging acquisition reliable. The owner subsequently accepted the initial stationary pass and approved V4.7.2-B development.

## V4.7.2-B obstacle recovery

[Sherlock_V4_7_2_B.ino](Sherlock_V4_7_2_B/Sherlock_V4_7_2_B.ino) uses the accepted V4.7.2-A acquisition and the V4.7.1 drive controller. The owner confirmed SIDE_LEFT on D30/0x34 and SIDE_RIGHT on D31/0x35. V4.7.2-A's Side A/Side B labels above describe the preserved stationary sketch.

- The default build disables motor output. An explicitly authorized movement build requires the compiler definition `SHERLOCK_ENABLE_MOTORS=1`. Startup remains idle pending a complete `AUTO` command over USB serial at 115200 baud. `PAUSE` or `S` stops motion and preserves the encounter. `RESUME` reassesses current conditions. `STOP` ends the run and clears the encounter. This candidate exposes autonomous run controls over USB serial.
- During recovery, the first blocked heading anchors targets at −30° and +30°. Fresh measured corner and lateral ranges determine the score. Both side sensors and the rear sensor need fresh measurements for rotation. Side readings are excluded from forward obstacle decisions.
- A failed branch stays excluded through reversals, brief motion and interruptions. A reverse is allowed only with fresh measured rear clearance of at least 350 mm, and stops at 200 mm or loss of a fresh valid rear return. Nominal reverse is 10 cm at a 4 cm/s speed cap. Both failed branches can trigger a final safe backoff followed by a stop. There is no automatic retry of failed branches.
- Recovery history clears after at least 20 cm of forward segment progress and 10 cm of net displacement from the encounter origin, or when the operator ends the run. A recovery that exceeds 45 seconds stops when idle. While the encounter is within that limit, a deliberate pause and resume can reassess clearance while retaining failed branches.
- The 250 mm lateral threshold is provisional. Source notes describe a nominal 35 × 30 cm chassis. Actual outer dimensions, side sensor offsets and axes, corner sweep, and projections from the arm and drawer remain `UNCONFIRMED`. The threshold needs physical validation for both 30° and larger encounter-relative turns.
- Telemetry reports stage, branch, failure bits and headings alongside sensor and timing status. A failure mask of 1 denotes left, 2 denotes right, and 3 denotes both. See the [test log](../../Documentation/TEST_LOG.md) for verification scope.


### Supervised B movement configuration

From the repository root, compile to a separate build directory. The default sketch build keeps motor output disabled.

```powershell
arduino-cli compile --fqbn arduino:avr:mega:cpu=atmega2560 --clean --warnings all --build-path .\Build\Arduino\B-supervised\motor-enabled --build-property 'compiler.cpp.extra_flags=-DSHERLOCK_ENABLE_MOTORS=1' .\Arduino\Movement_Development\Sherlock_V4_7_2_B\Sherlock_V4_7_2_B.ino
```

1. Before an approved upload or reset check, keep the drive, drawer and servo power isolated. Verify drive-driver inputs through reset and bootloader handoff and check the drawer input on Mega D13. The packaged Mega bootloader source uses the PB7 progress LED, which maps to D13. The installed bootloader and actual output behavior remain `UNCONFIRMED`.
2. After separate upload approval, use the motor-enabled build artifact for the Mega on COM10. Open USB serial at 115200 baud with newline enabled and automatic command sending disabled. Wait for `en=1 stage=0`, `imu=1 tof=1`, fresh front readings and zero wheel targets and PWM. Confirm idle behavior after reset while drive power is isolated.
3. After separate motor activation approval, restore drive power for the supervised test and explicitly send `AUTO` followed by newline. The start checks require idle stage, healthy IMU, usable front data and stillness. `PAUSE` or `S` zeros drive and preserves encounter state. `RESUME` requires a paused run with usable sensors and stillness. `STOP` ends the run and clears the encounter. Keep physical drive-power cutoff available.
4. Log single-obstacle avoidance, failed-direction recovery, and multi-obstacle navigation separately. Capture `yaw`, `H0`, `target`, `encounter`, `fail`, `branch` and `stage`. Headings are in tenths of a degree and wrapped to ±180°. H0 applies when `encounter=1`. Each supervised frame includes signed `target_0.1rpm`, `measured_0.1rpm` and `pwm` for wheels 0 front left, 1 front right, 2 rear left, 3 rear right. Stage values are 0 OFF, 1 APPROACH, 2 PLAN, 3 TURN, 4 VERIFY, 5 BACKOFF, 6 BLOCKED, 7 SENSOR_RECOVERY, 8 PAUSED and 9 FAULT. The frame runs about once a second and is sent in TX-buffer-sized chunks.
