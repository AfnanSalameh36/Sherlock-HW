# Software tools and libraries

Arduino IDE is the owner-specified development environment. Its version and the required dependency versions are `UNCONFIRMED`. No dependencies were installed during documentation setup or the hardware baseline update. The previously tested Arduino and Raspberry Pi sources have not yet been supplied.

| Scope | Tool or dependency | Version | Evidence |
| --- | --- | --- | --- |
| Arduino development | Arduino IDE | UNCONFIRMED | Owner statement, 2026-12-12 |
| Arduino Mega 2560 board package and core | UNCONFIRMED | UNCONFIRMED | UNCONFIRMED |
| Arduino drive, encoder, and drawer control | UNCONFIRMED | UNCONFIRMED | UNCONFIRMED |
| Arduino I2C, ToF, environmental sensors, IMU, and PCA9685 | UNCONFIRMED | UNCONFIRMED | UNCONFIRMED |
| Raspberry Pi operating system and runtime | UNCONFIRMED | UNCONFIRMED | UNCONFIRMED |
| Raspberry Pi RTC and SPI display support | UNCONFIRMED | UNCONFIRMED | UNCONFIRMED |
| Raspberry Pi applications, logging, and OAK-D vision software | UNCONFIRMED | UNCONFIRMED | UNCONFIRMED |

These rows describe review areas. A module name or a reference to upstream source in the wiring review does not establish an installed library or version. The Mega–Pi communication method is undecided.

When the tested code and environment details arrive, record each dependency separately. Include its exact name, version, purpose, source, and the code revision that used it. Distinguish a declared requirement from a version verified by a build or physical test.

Record library use of pins, PWM, interrupts, timers, and I2C in [WIRING.md](WIRING.md). Link verified results in [TEST_LOG.md](TEST_LOG.md).
