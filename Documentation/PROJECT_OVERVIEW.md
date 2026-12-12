# Sherlock project overview

Sherlock is a graduation project to build an autonomous indoor crime-scene investigation robot. The mission and architecture below reflect the owner's 2026-12-13 objectives and the 2026-12-12 hardware and wiring baseline. End-to-end operation and acceptance criteria remain `UNCONFIRMED`.

## Investigation mission

Sherlock must carry out the following tasks without manual navigation. Environmental hazard assessment applies throughout the investigation.

1. Enter an indoor environment such as a hall or workshop.
2. Explore the space autonomously.
3. Detect and avoid obstacles.
4. Select alternative routes using available clearance and spatial information.
5. Remember failed routes and avoid repeating unsuccessful decisions.
6. Maintain spatial awareness and prioritize unexplored regions.
7. Detect trained evidence classes using AI and camera imagery.
8. Navigate toward detected evidence.
9. Record images, timestamps, and estimated evidence locations.
10. Use the robotic arm to collect designated lightweight simulated evidence, including 3D-printed demonstration objects.
11. Open the evidence drawer and deposit collected objects.
12. Resume exploration using the existing exploration record.
13. Assess environmental hazards using sensor readings. Calibrated hazard thresholds remain `UNCONFIRMED`.
14. Produce a final investigation report for the investigator.

## Navigation memory and recovery

| Scope | Information to retain | How Sherlock should use it |
| --- | --- | --- |
| Short-term recovery on the Mega | Original blocked heading, directions attempted, and which attempts failed for insufficient clearance during the current encounter | Select a genuinely different maneuver. Keep failure information through a brief reverse or change of heading. |
| Long-term spatial memory on the Pi | Visited areas, unexplored regions, obstacles, failed routes, and evidence locations | Prioritize new coverage and minimize repeated searches. Revisit areas when needed for transit, backtracking, or access to unexplored regions. |

Reverse only when necessary and when rear clearance permits. If a left turn fails, turning right by the same angle from that new heading simply faces the original obstacle again. Evaluate the alternative relative to the encounter heading. Apply the same rule when the right side fails first.

If both directions fail, reassess for another safe strategy or stop safely. Avoid cycling between failed decisions. Ending a local recovery episode must preserve the mission's spatial record.

## System architecture

| Subsystem | Responsibility and interfaces |
| --- | --- |
| Arduino Mega 2560 | Low-level motor control, encoder processing, local obstacle avoidance, recovery, and immediate safety. Two A4950 dual-channel modules control four geared DC motors with Hall encoders. The ZK-5AD drives the drawer actuator. The PCA9685 supplies PWM for six arm servos. |
| Mega sensing | Six installed ToF sensors provide local obstacle and clearance information. The IMU and wheel encoders support motion and pose estimation. The ToFs, infrared temperature sensor, IMU, and PCA9685 share I2C. Each ToF has its own XSHUT line. The MQ-2 analog output goes to A0. |
| Raspberry Pi 4 Model B, 4 GB | High-level navigation, mapping, exploration memory, mission management, computer vision, evidence logging, reporting, and application communication. The Pi has a DS3231 RTC on its own I2C bus and a GC9A01 display on SPI. |
| OAK-D | Visual perception, detection of trained evidence classes, and camera-assisted navigation. RGB is available. Stereo depth is unavailable because `CAM_C` is not detected. The exact variant, physical host connection, power, and processing pipeline are `UNCONFIRMED`. |
| Power | 3S LiPo battery, XY-3606T USB buck, external 3.3 V sensor buck, and 6 V servo UBEC. Final distribution and measured capacity under load are `UNCONFIRMED`. |
| Lighting | Magnifying-glass illumination is planned and disconnected. No control pin is assigned. |

## Integration status

**The Mega and Pi are not connected to each other.** Their communication link has not been implemented. No physical interface, protocol, or baud rate is approved. D18 and D19 serve the rear encoders, excluding Serial1 without an approved redesign. USB Serial, Serial2, and Serial3 are candidates for later evaluation only.

**Camera constraint.** Plan around available RGB imagery. Do not assume metric stereo depth for obstacle clearance, evidence approach, or location estimates. Navigation coordination, the location estimation method, evidence data exchange, application interface, and report format are `UNCONFIRMED`.

**Development sequence.** Preserve V4.7.1 and improve low-level movement, sensor acquisition, avoidance, and recovery in small approved steps. Once these functions are sufficiently reliable, proceed to Raspberry Pi integration, mapping, exploration memory, and camera-assisted navigation. Leave broader route planning to the Pi and avoid unnecessary restrictions in local ToF decisions. See [progress](PROGRESS.md) for current verification status.

## Workspace

- [Movement_Baseline](../Arduino/Movement_Baseline/Movement_Baseline.ino) preserves V4.7.1, the selected four-ToF movement reference. It handles three front sensors and one rear sensor. Six-sensor movement remains unverified.
- [Movement_Development](../Arduino/Movement_Development/README.md) contains V4.7.2-A for stationary six-ToF and MPU6050 timing tests. Movement is disabled. Recovery changes await stationary characterization and separate approval.
- `Arduino/Diagnostics/` separates the initial six-ToF diagnostic from the transcription of the historically successful configuration. See [test evidence](TEST_LOG.md#tof-handoff) for the limits of that result.
- `Sherlock_Codex_Handoff/` is a local, untracked reference bundle containing the original sources, history, failed experiments, and logs. Preserve it unchanged. Archived versions are excluded from active development.
- [Tools/Compile-Arduino.ps1](../Tools/Compile-Arduino.ps1) builds individual sketches with the Arduino IDE toolchain. `Build/Arduino/` retains local logs.
- `RaspberryPi/` is the workspace for Raspberry Pi software.
- `Documentation/` contains [hardware specifications](HARDWARE.md), [physical wiring](WIRING.md), [software dependencies](LIBRARIES.md), [progress](PROGRESS.md), and [test evidence](TEST_LOG.md).

See [AGENTS.md](../AGENTS.md) for development rules and approval requirements.
