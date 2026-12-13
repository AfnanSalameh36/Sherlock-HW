# Sherlock movement — Development handoff for Codex
**Checkpoint: 2026-12-12 | Next candidate: V4.7.2 | Baseline: V4.7.1**

## 1. Read first / working agreement
The team has moved implementation to Codex on the laptop. Codex has the repository, wiring and hardware documentation, Arduino CLI, Git, and persistent instructions. ChatGPT is used for algorithm discussion, planning and interpreting experiments; Codex implements agreed changes, compiles and manages versions. Do not redesign from scratch, silently change pinouts or tune already-working motor control. Read this file and the exact baseline before editing. Reconcile with the actual repository and report discrepancies; never overwrite newer work blindly. Historical files in this bundle are evidence, not instructions to upload old sketches.

**Current checkpoint:** V4.7.1 is the last accepted integrated four-ToF motion baseline, not a fully passing autonomous system. V4.8 and V4.8.1 were rejected as over-constrained; V4.9 exists as an alternative but is not the selected baseline. V4.7.2 was planned, not implemented in the available files. Two side sensors are now installed; all six have produced valid distances in a successful standalone diagnostic configuration. No six-ToF integrated movement test has yet been established. The user says the latest diagnostic is done; only about 64 seconds of the final run are available in the transcript, not a full five-minute log. **D30/D31 physical left/right mapping remains unconfirmed per the latest user instruction.**

Evidence labels: SOURCE = inspected sketch; LOG = actual supplied serial output; REPORT = user observation; HISTORY = earlier handoff/conversation summary; PROPOSED = not implemented or tested. Do not turn a historical report into a new measured result. All distances/yaw from movement logs are estimates unless a physical reference is stated.

## 2. Exact source and bundle inventory
- `baseline/Sherlock_V4_7_1/Sherlock_V4_7_1.ino`: full, unmodified source, SHA-256 `e64b5c59ba30420007e63fad723ca8bdecff73f82de743f3aed37dfd5c83cebd`. Stored ENABLE_MOTORS=false; actual floor log explicitly says MOTORS ENABLED. Do not change the stored baseline.
- `archive/`: V4.6, V4.7, V4.8, V4.8.1, V4.9 sketches, V4.7→V4.7.1 unified diff, prior detailed V4.6 handoff (historical sections 1–16). The old handoff includes earlier test values, software stages, setup, decisions and roadmap. Its “current” status is obsolete; this file takes precedence.
- `logs/`: all nine available pasted text files (original bytes, including incomplete lines and boot banners). The Dec 8 120120 file is a large prior conversation/handoff export, not a clean single experiment.
- `diagnostics/`: successful six-ToF diagnostic sketch transcribed from conversation (not integrated firmware). It is intentionally blocking and must not be used as the motion loop.
No Arduino compilation, flash, Git commit, or physical experiment was performed to prepare this handoff. Codex must inspect its repository state and perform these steps locally. Earlier versions V1–V4.5 are documented historically; not all exact originals are available here.

## 3. System and hardware baseline
Sherlock is an indoor crime-scene investigation assistant robot. Arduino Mega 2560 is responsible for motor/encoder feedback, gyro heading, local obstacle safety and immediate movement. Raspberry Pi 4 is intended for high-level planning, localization/mapping and OAK-D vision/depth; camera verification, Pi motion protocol and mapping are not implemented in this motion baseline. Keep arm tucked and drawer closed during movement. Four mecanum wheels, diameter 65 mm. User-confirmed movement-test outer base 35×30 cm (earlier 30×30; other enclosure design dimensions must not replace measured wheel-center geometry). Current motor driver reference in motion handoff: two dual A4950 boards, earlier TB6612 burned; check actual repository/hardware. Motors JGB37-520 family, 12 V; 3S LiPo nominal 11.1 V. No validated loaded stopping distance/current/thermal qualification. Use physical cutoff, supervised clear-floor testing only.

| Wheel (order fixed) | IN1 | IN2 | Enc A | Enc B | Encoder sign | PWM cap |
|---|---:|---:|---:|---:|---:|---:|
| FL | 4 | 5 | 2 | 22 | +1 | 150 |
| FR | 6 | 7 | 3 | 23 | -1 | 90 |
| BL | 8 | 9 | 18 | 24 | +1 | 150 |
| BR | 10 | 11 | 19 | 25 | -1 | 150 |

Positive motor PWM: IN1 LOW, IN2 PWM; negative reverse; zero both LOW (coast, not guaranteed braking). A rising interrupts, B LOW increments raw count; normalize by ES. Preserve FR cap (anomaly documented below). +X forward, +Y right, positive yaw clockwise. No commanded strafe in accepted navigation; rotate→move→rotate instead.

| ToF position | XSHUT | Assigned address | Status |
|---|---:|---|---|
| Front Right | D26 | 0x30 | established |
| Front Center | D27 | 0x31 | established |
| Front Left | D28 | 0x32 | established |
| Rear Center | D29 | 0x33 | established |
| Side A | D30 | 0x34 | provisional left per last user correction; physically verify |
| Side B | D31 | 0x35 | provisional right; physically verify |

Earlier naming was opposite; user corrected D30 to left during five-sensor test, but latest instruction explicitly says mapping still needs confirmation. Do not promote either naming to verified. Side sensors face approximately 90° outward, mounted about 10 cm behind front (historical report). Verify against actual build. Use neutral identifiers until target test confirms. Shared SDA D20/SCL D21; MPU6050 0x68; MLX90614 0x5A (temperature issue deliberately sidelined). All VL53L0X default address 0x29, volatile. Shut all six LOW before initialization, release individually with INPUT and latch LOW (never drive 5 V HIGH into XSHUT), assign unique address and verify. Old four-sensor code must not be flashed unchanged with six active sensors.

Power change: LM2596 adjustable buck fed from battery, calibrated 3.3 V; OUT+ to dedicated ToF 3.3 V distribution, OUT− common GND distribution (Mega ground and battery negative). Remove old Mega 3.3 V feed from that distribution. User measured 3.3 V at all six. Static multimeter measurement does not establish transient stability. Carrier logic-voltage compatibility, pull-up equivalent resistance and wiring integrity need verification; don't raise VIN blindly. Motors disconnected for sensor-only tests.

## 4. Exact baseline parameters (SOURCE: V4.7.1)
| Parameter | Value |
|---|---|
| Wheel PI | KP=1.5, KI=2.0; no derivative term; 100 ms update |
| Heading proportional gain | HKP=1.5; yaw error converted to radians |
| Wheel RPM max | 40, proportional normalization |
| Encoder CPR | 990 x1 A-rising counts/revolution, provisional |
| Wheel radius | 0.0325 m |
| ARM | 0.30 m (L+W wheel-center half-dimensions), provisional |
| Forward speed | 0.12 m/s (12 cm/s) |
| Caution speed | 0.06 m/s (6 cm/s), nearest front <=300 mm |
| Reverse | 10 cm nominal, max 0.04 m/s; taper remaining*0.8 |
| Rotation | 30° relative, max 0.30 rad/s (~17.2°/s) |
| Front warning / planning / critical | 300 / 250 / 150 mm |
| Turn front-side candidate | >=250 mm or supervised OOR |
| Rear reverse start / stop | >=350 mm or supervised OOR / <=200 mm valid |
| Rotation critical rear | <=150 mm valid |
| Tie tolerance | 30 mm, default right unless last failed direction biases |
| Position/angle finish tolerance | 1.5 cm / 2° |
| Still condition | all abs RPM<=2 and abs yaw rate<=2°/s |
| Settle | 500 ms still, timeout 3 s |
| Verify after turn | 500 ms, still/permitted and nearest valid front >250 mm |
| Approach progress | >=2 cm each 3 s |
| History reset | approach x>=20 cm AND net from recovery origin>=10 cm |
| Recovery episode | 45 s, 16 visits, 5 cm pose tolerance, 10° yaw tolerance |
| Blocked recheck / stable | 1 s / 1 s |
| Changed range | >=50 mm, OOR transition, relevant threshold crossings (see source) |
| Supervised OOR turn/reverse limit | 15 s continuous caution; not overall mission limit |
| IMU nominal update / max gap | 10 ms / 50 ms (fault if exceeded) |
| ToF baseline | Pololu VL53L0X, Wire 100 kHz, 33,000 us budget, continuous 60 ms, start stagger 20 ms |
| ToF polling / freshness | one sensor every 10 ms, <=250 ms age |
| Wire timeout baseline | 10,000 us if WIRE_HAS_TIMEOUT |
| Serial | 115200, newline, 500 ms telemetry |

CPR mismatch: earlier hardware reference interpreted 110 RPM / 90:1 and 11 PPR →990; older purchasing context says 76 RPM / 131:1 →1441 if same x1 definition. Actual gearbox/CPR not confirmed by physical wheel-revolution calibration. Do not change arbitrarily. Historical gyro offsets X=-1.6733 Y=1.0577 Z=0.4335 deg/s are historical only. Each boot calibrates 1000 samples at 5 ms delay, rejects >2 deg/s axis peak-to-peak, negates Z for CW positive, trapezoidal integration. IMU WHO_AM_I 0x68, +/-250 deg/s, 131 LSB/(deg/s), DLPF3, divider4. Stationary drift historically -3.86°/257 s. No absolute compass.

## 5. Current movement algorithm (SOURCE)
Modes IDLE, FORWARD, ROTATE, SETTLE, REVERSE. Auto stages OFF, APPROACH, PLAN, TURN, VERIFY, BACKOFF, BLOCKED, SENSOR_RECOVERY, PAUSED, FAULT.
- Startup zeros outputs; configures encoders; shuts sensors; initializes IMU and four ToFs; calibrates gyro stationary. AUTO accepted only if enabled, still, idle/off, IMU OK, sensor policy permits and not all three fronts OOR. Manual F cm (5–100), A deg (abs3–180), T sensor status, D counters idle, C recalibrate idle, Z reset yaw/pose idle, PAUSE/S, RESUME. No manual reverse command in this sketch. Whole-line parser avoids interpreting S in RESUME as stop.
- APPROACH is continuous, no fixed 60 cm destination. Hold current yaw; wheel goals left=(v+ARM*w)*60/(2πR), right=(v−ARM*w)*same; normalize to max40. Encoder local and global pose estimates integrated. PI anti-windup, sign-change stop, wrong-direction and some stall checks retained. Requested velocity is not verified actual velocity.
- Front nearest uses only fresh valid FRONT samples; rear excluded. At <=30 cm reduce requested speed to 6 cm/s; <=25 cm stop/settle and PLAN. <=15 cm critical is also routed through planStop in V4.7.1 (not unconditional latched emergency fault). During turns, front or rear <=15 cm causes stop/replan; reverse stops/replans if rear <=20 cm. Do not weaken safety to force movement.
- PLAN evaluates front right/left candidate >=25 cm or supervised OOR, turn safety and local tried history. If no turn or preferReverse, and rear eligible, reverse 10 cm nominal, settle and replan. If neither safe option, BLOCKED. Both candidate directions: prefer opposite last failed direction first, otherwise compare clearance, right default in tie. Remember action/pose/yaw/ranges; rotate relative +/-30°. VERIFY after settle: if nearest front >25 cm, resume continuous APPROACH; otherwise lastFailed=activeAction and replan. If new obstacle interrupts approach during recovery, record failed turn. Clear history only after estimated progress thresholds above. 45 s recovery budget stops/rechecks after environmental changes; retains only previous lastFailed on replan.
- Sensor health: fresh sample <=250 ms, no I2C errors. Raw Pololu register status `(b[0]>>3)&15`; raw11 and 0<mm<=2000 valid; 8190/8191 or raw11 mm>2000..8190 no-return; otherwise invalid. This is existing firmware convention, not equivalent to Adafruit API status. Any invalid/stale/I2C fault stops, SENSOR_RECOVERY waits for 1 s stable readings then replans; IMU failure aborts. OOR is unknown, temporarily permitted for supervised tests only. V4.7.1 allows one/two front OOR or rear OOR, no special OOR speed reduction, 15 s limit during turns/reverse. All three fresh front OOR: zero outputs, latch PAUSED, explicit RESUME only when permitted and not all three OOR. Do not treat sentinel 65535 as real clearance. Source nuance: permitted() check precedes allFrontOOR() in safetyCheck, and SENSOR_RECOVERY returns early; review edge cases explicitly, not silently change policy.

## 6. Development and experiment chronology
Earlier detailed measurements are in `archive/Historical_Handoff_V4_6.txt` sections 4–15. They remain useful; do not repeat all bench tests unless regression evidence warrants it.

### Motor/encoder/IMU groundwork (HISTORY)
Initial FL/FR failures and dark FL encoder LED; wiring restore worked, root cause unknown. PWM50 FL failed start; PWM80 all ran. PWM100 FR abnormally weak; measured PWM80 RPM FL32.73 FR53.74 BL55.96 BR47.39; PWM100 FL47.72 FR8.44 BL69.74 BR62.46; PWM150 FL74.41 FR88.42 BL89.47 BR86.81. FR near99–101 PWM ~9 RPM, near95 ~65 and110 ~74; swap inconclusive. Cap FR90 retained as workaround. PI single BL then all wheels 30/40/50 RPM, ~3s unloaded settling, FR at50 ~6s. Signed +/-40 RPM and wheel patterns passed raised. Earlier bench kinematics 6/6, max final-second RPM error1.59; four mixed tests 4/4 max1.93; normalization58.76→40 RPM; low FR8.81 RPM startup ~2.1s. These bench labels are earlier test-sketch names, not the later same-number avoidance firmware. Do not confuse them. Full kinematics included strafe, but actual lateral motion ineffective; user accepted deferring R/L. Integrated A30/A−30/A90/A−90 tests had ~1–2° endpoint errors (see archive); F20 estimated18.78cm, B20 −18.71cm, R20 lateral18.69cm encoder estimate despite poor real strafe. Physical calibration still incomplete.

### V2–V4.6 (HISTORY and older handoff evidence)
- V2 init failures, mistaken setAddress before reset; sequential XSHUT addressed in V3. V3 nonblocking three-ToF, strict validity, F50 stopped at estimated12.66cm. V4 one-cycle approach60cm, thresholds25/40/35/45 cm stop/warn/plan/side; turned left then stopped ~−27° on OOR. V4.1 required two valid and center valid, slow4cm/s, 4s OOR; blocked on 45cm side threshold. V4.2 thresholds15/30/25/25, right turn ~29.29° then stopped after right OOR despite other readings. User disliked waiting indefinitely for OOR to clear. V4.3 loosened supervised OOR, still blocked when both side readings <25cm; user proposed reverse then turn. Earlier flat target45cm readings41.6/42.7/42.5; separate 48cm trial54/50.7/50.6; no fixed offsets established. Rear-only minimum~5.9cm vs front center~2.9cm; not proof faulty. See archived handoff for exact trial references.
- V4.4 added rear ToF, reverse10cm, rear35/20cm, three attempts. V4.5 allowed rear OOR for supervised reverse per user; fixed60cm approach completed ~58.69cm without obstacle. V4.6 normal speed8→12cm/s, unlimited approach, progress monitor, repeat after departure. Reduced speed4cm/s. User physical report: forward→detect→stop→reverse→rotate→forward succeeded once; second obstacle detected and stopped but no rotation. No exact failing tail for this V4.6 event; attempt counter exhaustion plausible, not proven.

### V4.7 through V4.7.1 (SOURCE + LOG)
V4.7 changed to continuous reactive recovery, local history/pose, 45s episode, 6cm/s caution, removed OOR-specific slowing, pause/resume parser, no fixed departure travel. `20261208-141203` early log includes startup/reset-like behavior. `20261209-085845` floor log: estimated approach147.76cm, left turn/blocked, reverse segments ~8.6cm, relative right turn returned toward original heading; repeated left/blocked/reverse; recovery time limit, environment change replan; later progress reset, critical front, manual pause. This is not fully solved obstacle avoidance.

V4.8 (`20261209-094903`): introduced stricter OOR/failure-memory policy, 50cm recovery-clear progress, additional checks. Forward segment124.97cm, reverse8.73cm, right turn interrupted at yaw~7.68°, repeated `UNKNOWN FRONT - NEED VERIFIED READINGS` despite usable other distances. User rejected excessive restrictions. V4.8.1 (`20261209-111235`): partial-turn retry and unknown mask, continued OOR hold, left/right attempts achieved nearly zero turn, several reverse segments ~8.5–8.7cm, repeated `NO UNFAILED PERMITTED MANEUVER`, final 45s block requiring RESUME. User dissatisfied robot remained stopped instead of useful avoidance. V4.9 simplified variant exists, no confirmed passing floor test, not chosen. Do not restore these policies wholesale.

User explicitly reverted to V4.7 with only two logical changes: all-three-front OOR must pause; failed direction should not repeat when an alternative exists. V4.7.1 exact diff confirms added allFrontOOR guards (start/resume/runtime), preserve prior turn failure on reverse failure and blocked replan, mark interrupted departure/progress as failed, prioritize opposite lastFailed when both candidates. This improved decision priority but did not fix the relative-heading bug or independent failure memory.

**Latest accepted floor log: `20261209-113951`** (LOG, exact events available):
1. Initial forward segment ~96.24cm. At obstacle left30° → yaw −29.54°, path verification blocked.
2. Reverse twice, −8.80 and −8.68 cm estimated (nominal10cm). Right30° → yaw −1.04°, essentially original direction, NOT an alternative +30° heading.
3. Forward11.13cm, obstacle again, reverse8.75cm, left turn yaw−30.99°, forward1.18cm and blocked again.
4. Further left turn yaw−60.78°, then forward ~49.67cm; history reset after estimated progress. Front right OOR throughout much of that segment, center/left valid ~45–52cm; heading drifted to −51.22°; fourth PWM near145 and rear reading as low as10.8cm reported in that segment. When front right valid20.4cm, it stopped/replanned. Another left turn then user paused; terminal yaw around−85.6°. No evidence of full autonomous multi-obstacle success. Odometry/heading are estimates.
5. Root logic: rotate(dir*30) uses current yaw; opposite relative turn cancels previous turn rather than exploring opposite side of original obstacle. lastFailed is one integer, not two independent branch outcomes; history compares current pose/yaw and can permit repeats after moving/turning. Clear history after progress may also be relevant. Do not claim hardware was sole cause.

## 7. Six-ToF installation and troubleshooting (Dec 8–10)
Two side ToFs installed (about 10cm behind front, outward). Early six-sensor tests suffered hang/reset at front-right init; I2C scan ERROR5, sometimes SDA/SCL LOW. Arduino standalone counter normal; with external SDA/SCL disconnected HIGH/HIGH and no devices/errors. Reconnecting caused errors. Original four ToF VIN measured 1.6V while Mega 3.3 pin measured3.3. Removing extra distribution boxes restored3.3 at four sensors; adding wires later dropped to2.9, then3.1. Distribution boxes are passive, not intentional voltage dividers. Mega 3.3 rail current limit / contact resistance / shared wiring suspected, not proven. New LM2596 independent supply installed; initially output stuck11.37V while adjusting, later user confirmed 3.3V at all six. No direct evidence that sensors were exposed to11.37V; do not infer damage.

| Test | Recorded result | Interpretation |
|---|---|---|
| Early six ToF `20261210-085406` | All initialized, valid counts FR2/334 FC11/334 FL5/334 Rear1/333 side labels16/333 and16/332; majority invalid/OOR | poor usable measurements; target conditions unspecified; labels historical |
| Idle line test | SDA/SCL HIGH | no stuck LOW during sample, not full signal-integrity proof |
| Scanner `20261210-133801`, `134056` | 47 consecutive scans, 8 addresses 0x30–35,5A,68, zero reported errors, uptime138s | ACK stable during scan only |
| Six diagnostic standard mode | 6/6 ready; first10 rounds3/60 valid; after70 rounds12 valid,345 invalid,63 errors (420 attempts) | status2 dominant, some status4; front right NACK at206s, all6 fail at216s; uptime continued |
| Scan after failure | 0x30–34 and68; 35 and5A absent; intermittent29; repeated boot banners and garbled serial | possible reset/address loss/wiring; cannot identify 29 definitively; scanner upload itself resets Mega |
| Side sensor isolation | disconnected suspect side branch SDA/SCL; scanner 29,30–34,68; inconsistent with only five ToFs if truly isolated, verify physical wiring rather than infer identity | temperature sensor deferred at user's request |
| Five ToF default mode | mostly status2; reads hand only at ~3–4cm, e.g.3.4/3.5cm | delay1s did not resolve measurement sensitivity |
| Five ToF High Accuracy at100kHz | all five valid first3 rounds (e.g.30.8,22.3,29.8,10.2,24.7cm); fourth round front-left API−7 then rear and side NACK2 persist | improved range, electrical/communication instability remained |
| Five ToF High Accuracy at50kHz | after last banner13 complete rounds63/65 valid, two invalid (status4/status1), no I2C errors; rear10.8cm stable | improved communication in captured interval; earlier repeated banners still concern |
| Six ToF High Accuracy at50kHz | 6/6 READY; 7 complete rounds+5 readings of round8, 44/47 valid (93.6%),3 invalid,0 I2C errors,0 visible resets, uptime64s | best sensor-only result; user subsequently said done, no longer log provided |

Latest six test per channel (historical provisional labels): front right7/8, center6/8, left8/8, rear8/8, side D30 8/8, side D31 7/7. Rear10.5–11cm, D30 21.3–21.5cm, D31 23.1–31.1cm. Front readings vary; target positions not recorded. Valid reading fraction is not accuracy and tests differ. Status0 valid, status1 sigma fail, status2 signal fail, status4 phase fail (not automatically verified open space). I2C2 address NACK; 5 timeout in Mega Wire. API−7 was reported as timeout in prior discussion. Reset-like banners/corrupted text observed in earlier tests, cause not established. Latest settings: Adafruit_VL53L0X HIGH_ACCURACY, 50kHz, 3.3V external, 1s delay between sensors +1s round delay. ~8s/sweep, unacceptable for navigation. Retain as diagnostic reference only.

## 8. Unresolved issues and user constraints
- User dislikes redundant testing, over-complicated rules, repeated waiting/blocked loops, returning to original direction, repeating failed directions, fixed 60cm movement, unnecessary strafe, and restarting development. Keep algorithm understandable; do not add restrictive gates without rationale and agreement.
- Six sensor role mapping D30/D31 physical confirmation pending. No confirmed final side clearance threshold, swept footprint geometry or corner coverage. Side readings are not interchangeable with front readings; do not include side/rear in front nearest.
- Existing movement firmware Pololu/raw nonblocking polling vs successful diagnostic Adafruit/blocking mode: libraries/configurations differ. High Accuracy nominal 200ms budget (per prior discussion), but verify installed library implementation. Do not simply increase budget while keeping continuous interval60ms, copy blocking rangingTest into loop, or apply Adafruit RangeStatus to raw registers. Need actual worst-case loop/IMU/PI/freshness latency. At 12cm/s robot travels ~96cm in 8s; diagnostic timing cannot protect movement.
- 50kHz improved observed stability but might alter transaction timings. Existing IMU aborts on sample gap>50ms, PI100ms, freshness250ms. Six sequential long blocking reads can violate all. Investigate a scheduled asynchronous acquisition strategy, appropriate timing budget and bus health; do not just relax timeout/freshness or disable IMU safety. Validate hardware pull-ups/logic levels and electrical robustness if errors return.
- FR motor anomaly, CPR/ARM calibration, floor slip, heading drift, actual braking/coast and body clearance remain open. Side sensors do not guarantee complete obstacle coverage. Camera depth corroboration, Pi mapping and watchdog/heartbeat pending. No unsupervised operation.

## 9. Next agreed development direction: V4.7.2 (PROPOSED, NOT implemented)
1. Locate exact V4.7.1 in local repository; compare with supplied hash/diff. Preserve baseline in Git; use separate branch/candidate commit. Read AGENTS.md/WIRING.md and resolve conflicting pin labels with physical target test: motors disabled, place a board only in front of physical left then right; record which D30/0x34 or D31/0x35 responds. Update docs only once verified. Do not guess.
2. Make the two planned algorithm corrections independently of sensor-driver changes where possible. At beginning of an obstacle recovery episode capture a reference yaw (e.g. H0). Candidate left target H0−30°, right H0+30°. Compute relative turn request from current measured yaw to target; when at −30° relative to H0 and switching right, request approximately +60°, NOT +30°. Preserve reference across reverse and retries; log origin/current/absolute target/relative request. A second obstacle after genuinely clearing episode may create a new reference. Confirm exact policy for changing reference after significant backing before implementation.
3. Replace single lastFailed with independent leftFailed/rightFailed flags for that recovery episode. Mark branch failure after blocked verification or interrupted progress/unsafe turn as agreed; reverse failure must not erase turn flags. Prefer unfailed safe candidate. If both fail, reverse/reassess if rear permits, otherwise stop; don't immediately repeat a failed branch or clear flags just because yaw changed. Decide evidence-based reset after meaningful progress/environment change with user; preserve existing thresholds until agreement. No elaborate masks/partial-turn retry policies copied from V4.8.1. Handle case where only previously failed candidate is available explicitly; do not silently loop. Keep all-front OOR latch/RESUME behavior.
4. Add side sensors into the sensing layer; define front/rear/side roles separately. Disable all six before address reassignment. Use side distance as extra evidence when choosing and checking turn direction (including rotation sweep); no fixed side threshold approved yet. Need agree geometry and whether side OOR blocks that turn; never treat missing side measurement as clear. Preserve direction-specific checks; distinguish invalid/stale/I2C from no-return. Do not use side-only readings to declare forward clearance. Preserve low-level control constants and pinout.
5. Stage integration: first compile exact baseline locally with actual board/library versions, then compile each focused patch with Arduino CLI (Mega FQBN `arduino:avr:mega` if installed configuration matches). Report warnings, flash/SRAM usage, diff, tests. Use Git checkpoints and no automatic motor enable/upload without user authorization. Sensor-only test six addresses and stable sampling; measure maximum sample age, IMU gap, PI interval, loop duration, errors and reset evidence. Decide measurement architecture before moving. Use nonblocking acquisition / appropriate sensor timing; avoid wholesale rewrite. Keep baseline 50kHz target as evidence-backed experiment, not blindly final.
6. After stationary tests pass, supervised low-risk floor trials with hardware cutoff and clear swept area. Reproduce left blocked→right alternative (absolute headings), right blocked→left, both blocked, rear insufficient, all-front OOR pause, individual OOR/invalid/stale/I2C faults, repeated obstacles, progress reset, PAUSE/RESUME. Test a known target at 10/20/30/50cm and validate stopping distance before normal travel. Do not claim pass without log/physical observation. User did not yet approve a final side clearance value or faster sampling profile.

## 10. Recommended Codex first response / implementation contract
Start with a repository inventory (git status, baseline match, relevant files, wiring discrepancy, installed libraries) and an incremental implementation proposal, not a new firmware. Explain what will be preserved, which exact functions change (`startRecovery`, `clearRecovery`, `planStop`, `updateAuto`, turn target, sensor arrays/roles, acquisition), test plan and open assumptions. After user agreement, make focused diffs, compile automatically, report exact command/output, commit only per project workflow. Keep a concise decision log. Separate verified results from proposed changes. Do not flash/drive autonomously from Codex. If asked to implement only logic first, leave sensor-driver redesign as a separately reviewed change. Final objective is robust local movement feeding later Pi/OAK-D mapping, not endless reactive wandering or prematurely claiming finished navigation.

## 11. Source index / limitations
Raw logs bundled with original filenames; chronology in filename is local project capture time. Earlier archived handoff carries prior references not all mounted in this session. Final successful five/six-sensor serial excerpts are transcribed in section 7 from this conversation (not separate raw uploads). The 13-round count excludes earlier startup and partial rounds. Prior chat gave exact proposed algorithm changes, not completed V4.7.2. This document supersedes outdated 'current' claims inside historical handoff. Hardware reference docs already reside with Codex; use local verified wiring over any old generic component list. No attempt to certify full accuracy, electrical safety, or autonomous operation. No fabricated results.
