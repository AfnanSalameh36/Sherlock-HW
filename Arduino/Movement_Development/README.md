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
4. Save observations in the [test log](../../Documentation/TEST_LOG.md). Investigate failed starts, lost IMU sampling, timeouts, errors, stale channels or inconsistent responses before judging acquisition reliable. V4.7.2-B requires separate approval.
