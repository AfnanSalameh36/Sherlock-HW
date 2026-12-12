# Sherlock development instructions

These rules apply throughout the Sherlock project, including `Arduino/`, `RaspberryPi/`, and `Documentation/`.

## Before making changes

- Read [the project overview](Documentation/PROJECT_OVERVIEW.md) and [current progress](Documentation/PROGRESS.md). Review the relevant hardware, wiring, dependency, and test records for the task.
- Mark missing or uncertain project information as `UNCONFIRMED`. Never invent a connection or pin assignment. A pin constant in code alone does not establish physical wiring.
- Preserve previously tested functionality. Identify the tested baseline and affected behavior before editing. Keep changes focused and record any regression checks still needed.
- If code and confirmed wiring disagree, report the discrepancy. Never change confirmed wiring or its recorded assignments without the project owner's explicit approval.
- Use the owner's 2026-12-12 hardware and wiring baseline until superseded by confirmed changes. Distinguish documented assignments, physical installation, electrical verification, and observed test results.
- Never repurpose an assigned pin or change confirmed wiring without explicit owner approval. Do not implement canceled or undocumented features without approval. Lighting is disconnected. Do not assign it a pin or implement control until actual wiring is provided.

## Hardware checks and approvals

Before proposing or implementing changes that affect hardware resources, check [WIRING.md](Documentation/WIRING.md) against [HARDWARE.md](Documentation/HARDWARE.md), the code, and [LIBRARIES.md](Documentation/LIBRARIES.md).

- Check for duplicate or reserved pins, PWM capability and channel use, interrupt support and allocation, and timers shared by libraries or peripherals.
- Check I2C bus selection, SDA and SCL assignments, address collisions, logic levels, and pull-ups.
- Record conflicts and unresolved checks. Mark a check `UNCONFIRMED` when evidence is missing. Ask for the specific missing details before relying on an assignment.
- Require explicit owner approval before uploading firmware and before activating any hardware, including DC motors, servos, and the linear actuator. Compilation permission does not authorize uploading. Upload permission does not authorize activation. Review bootloader, reset, and startup behavior for unintended motion before an upload.
- Keep motor and actuator outputs in a verified safe state during initialization. Check the drawer input on Mega D13 for startup and built-in LED activity. Do not assume safe output levels or that an unconnected PCA9685 OE disables the arm.

## Sherlock hardware constraints

- Use the documented A4950 drive modules. Keep D18 and D19 for rear encoders. Serial1 requires an approved hardware redesign. No Mega–Pi link, protocol, or baud rate is approved. USB Serial, Serial2, and Serial3 are candidates only.
- Verify mixed 5 V and 3.3 V I2C logic, pull-ups, possible level shifting, all device and group-call addresses, and XSHUT compatibility. Never drive XSHUT to 5 V. Use low then high-impedance release only if the actual module and its pull-up support it. Initialize each ToF sensor separately at startup and verify each assigned address and position.
- Use the external regulated 3.3 V rail for the six ToF modules, MLX90614, and MPU6050. Never supply this group from the Mega onboard 3.3 V pin. Verify loaded voltages, converter current capacity, fusing, power branches, and 6 V compatibility of every installed servo variant.
- Obtain encoder counts per wheel revolution, motor inversion, PID gains, and calibrated speeds from tested firmware or physical calibration. Verify interrupt configuration. Do not substitute rated RPM for measured speed.
- Verify drawer directions, travel time, limit-switch behavior, and maximum safe activation time against tested code and physical hardware. Obtain servo directions, pulse and angle limits, home positions, and safe sequences from tested firmware and physical calibration. Never start automatic servo motion before calibrated safe positions are established.
- Never invent MQ-2 thresholds or report calibrated concentrations without calibration. Treat IMU mounting orientation and offsets as `UNCONFIRMED` until verified.

## After making changes

- After future Arduino firmware changes, compile each affected sketch from the repository root using `pwsh -NoProfile -File .\Tools\Compile-Arduino.ps1 -SketchPath <main.ino>`. Follow [DEVELOPMENT_ENVIRONMENT.md](Documentation/DEVELOPMENT_ENVIRONMENT.md) for setup and sandbox troubleshooting. Request approval if execution outside the sandbox is required.
- Check the exit code and retained compiler log. Record the target, versions, warnings or errors, flash and SRAM use when available, and any unresolved issues in [TEST_LOG.md](Documentation/TEST_LOG.md). A successful build grants no permission to upload or activate hardware.

- Keep documentation synchronized with confirmed changes. Update the overview, hardware, wiring, and library records as applicable. Record the current state and remaining work in [PROGRESS.md](Documentation/PROGRESS.md).
- Log test outcomes in [TEST_LOG.md](Documentation/TEST_LOG.md), including failures and limitations. Distinguish compilation, software tests, firmware uploads, electrical checks, and physical hardware tests. Never infer a hardware pass from a build or upload.
- Report what changed, what was verified, and what remains `UNCONFIRMED`.
