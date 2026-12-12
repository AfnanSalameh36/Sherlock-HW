# Wiring and Arduino Mega master pin map

**Owner-documented baseline, 2026-12-12.** This record establishes assignments. Electrical compatibility, continuity, measured voltages, actual I2C responses, and successful operation are `UNCONFIRMED`. No wiring changes are authorized.

Mega D and A numbers are Arduino pin labels. Raspberry Pi GPIO numbers use BCM numbering, with physical header positions listed separately. All I2C addresses are 7-bit. “Not connected” is an explicit wiring statement. `UNCONFIRMED` means the connection or value is unknown.

## Arduino Mega 2560 master pin map

| Pin | Function |
|---|---|
| D0-D1 | Hardware Serial0 / USB serial interface |
| D2 | Front Left encoder yellow |
| D3 | Front Right encoder yellow |
| D4 | Driver 1 AIN1 |
| D5 | Driver 1 AIN2 |
| D6 | Driver 1 BIN1 |
| D7 | Driver 1 BIN2 |
| D8 | Driver 2 AIN1 |
| D9 | Driver 2 AIN2 |
| D10 | Driver 2 BIN1 |
| D11 | Driver 2 BIN2 |
| D12 | ZK-5AD D0 |
| D13 | ZK-5AD D1 |
| D14-D17 | Unassigned in current documentation |
| D18 | Back Left encoder yellow |
| D19 | Back Right encoder yellow |
| D20 | Shared I2C SDA |
| D21 | Shared I2C SCL |
| D22 | Front Left encoder green |
| D23 | Front Right encoder green |
| D24 | Back Left encoder green |
| D25 | Back Right encoder green |
| D26 | Front Right ToF XSHUT |
| D27 | Front Center ToF XSHUT |
| D28 | Front Left ToF XSHUT |
| D29 | Rear ToF XSHUT |
| D30 | Side Left ToF XSHUT per wiring record. Physical side `UNCONFIRMED` |
| D31 | Side Right ToF XSHUT per wiring record. Physical side `UNCONFIRMED` |
| D32-D53 | Unassigned in current documentation |
| A0 | MQ-2 analog output |
| A1-A15 | Unassigned in current documentation |

An unassigned range describes the available documentation only. Never reuse a pin without explicit approval. D0 and D1 describe the Serial0 interface only. No Mega-to-Pi link is connected, implemented, or approved. D18 and D19 exclude Serial1 without an approved hardware redesign. USB Serial, Serial2, and Serial3 may be evaluated later. Physical link, protocol, and baud rate are `UNCONFIRMED`.

## Drive motors and Hall encoders

Both driver modules are A4950 dual-channel boards. IN1 and IN2 below belong to the indicated channel. All four signal columns use Mega pin labels.

| Motor | Driver | IN1 | IN2 | Yellow Encoder | Green Encoder |
|---|---|---|---|---|---|
| Front Left (FL) | Driver 1, Channel A | D4 | D5 | D2 | D22 |
| Front Right (FR) | Driver 1, Channel B | D6 | D7 | D3 | D23 |
| Back Left (BL) | Driver 2, Channel A | D8 | D9 | D18 | D24 |
| Back Right (BR) | Driver 2, Channel B | D10 | D11 | D19 | D25 |

| Endpoint | Connection on each applicable module or channel |
| --- | --- |
| Driver VM | Nominal 12 V motor supply |
| Driver VCC | Regulated 5 V |
| Driver GND | Common ground |
| Motor red wire | Corresponding channel OUT1 |
| Motor white wire | Corresponding channel OUT2 |
| Encoder blue | 5 V |
| Encoder black | GND |
| Encoder yellow | External interrupt input shown above |
| Encoder green | Secondary signal input shown above |

Wire colors do not establish forward direction or encoder polarity. Counts per wheel revolution, inversion, speed calibration, and PID gains are `UNCONFIRMED`.

## Mega shared I2C bus and environmental sensing

Every device in the next table uses Mega D20 for SDA, D21 for SCL, and common GND. Supply labels refer to the individual modules.

| Device | Supply | Other pins | Assigned or expected address |
| --- | --- | --- | --- |
| All six VL53L0X-V2 GY-530 modules | VIN to external regulated 3.3 V | GPIO1 not connected on each module | Assigned individually below |
| MLX90614 GY-906 | VCC to external 3.3 V | — | Expected default 0x5A |
| MPU6050 GY-521 | VCC to external 3.3 V | AD0 to GND. XDA, XCL, and INT not connected | Expected 0x68 |
| PCA9685 | VCC to Mega 5 V | OE not connected. V+ to external UBEC 6 V | Expected default 0x40 |

**MQ-2** uses regulated 5 V on VCC, common GND, and AO to Mega A0. DO is `UNCONFIRMED`.

### Installed ToF sensors

**D30/D31 physical orientation is `UNCONFIRMED`.** The table retains the owner's documented assignments. The [initial diagnostic](../Arduino/Diagnostics/ToF_6_Initial_Diagnostic/ToF_6_Initial_Diagnostic.ino) labels D30/0x34 right and D31/0x35 left. The [handoff transcription](../Arduino/Diagnostics/ToF_6_Validated_Test/ToF_6_Validated_Test.ino) labels them left and right respectively. Neither naming convention establishes physical orientation. Refer to pin/address pairs until an approved physical check identifies each side.

[V4.7.1](../Arduino/Movement_Baseline/Movement_Baseline.ino) only initializes D26–D29 at 0x30–0x33. It leaves both side XSHUT lines unmanaged, so the additional sensors could interfere at the default address 0x29. Preserve the baseline for comparison only. Do not upload it unchanged to the six-sensor assembly.

[V4.7.2-A](../Arduino/Movement_Development/README.md) uses **Side A** for D30/0x34 and **Side B** for D31/0x35. The table below preserves the owner's original wiring labels. Physical left/right remains `UNCONFIRMED`. No pins or connections changed.

| Sensor | XSHUT Pin | Assigned 7-bit I2C Address |
|---|---|---|
| Front Right | D26 | 0x30 |
| Front Center | D27 | 0x31 |
| Front Left | D28 | 0x32 |
| Rear | D29 | 0x33 |
| Side Left | D30 | 0x34 |
| Side Right | D31 | 0x35 |

At each startup, firmware must use XSHUT to initialize one sensor at a time and assign its unique address before releasing the next sensor. Verify address and position together after startup. Actual initialization is `UNCONFIRMED`.

Never drive XSHUT to 5 V. Use a low output followed by high-impedance release only after verifying the actual module's pull-up, voltage, and compatibility. Do not enable a 5 V pull-up on release. See the [ST VL53L0X electrical reference](https://www.st.com/resource/en/datasheet/vl53l0x.pdf) and check the installed breakout separately.

## Evidence drawer

The ZK-5AD uses motor channel 1 only. Its D0 and D1 labels are local to the driver. Mega D0 and D1 are unrelated.

| ZK-5AD Pin | Connection |
|---|---|
| D0 | Mega D12 |
| D1 | Mega D13 |
| GND | Common GND |
| Motor Power + | Nominal 12V supply |
| Motor Power - | GND |
| Motor 1 OUT1 | Actuator Wire 1 |
| Motor 1 OUT2 | Actuator Wire 2 |
| Driver D2 | Not connected |
| Driver D3 | Not connected |

Actuator wire numbers identify endpoints only. Opening and closing directions, travel time, limit-switch behavior, and maximum safe activation duration are `UNCONFIRMED`.

## Arm servos

The PCA9685 logic supply and I2C connections are listed above. The separate V+ supply and ground are listed under power. Channel numbers refer to PCA9685 outputs.

| Function | Model | PCA9685 Channel |
|---|---|---|
| Base Rotation | DS3235 | CH12 |
| Shoulder | DS3235 | CH13 |
| Elbow | MG996R | CH14 |
| Wrist Rotation | MG90S | CH15 |
| Wrist Vertical | MG90S | CH11 |
| Gripper | MG90S | CH10 |

No angle, pulse range, home position, direction, or safe sequence has been established in this record.

## Raspberry Pi 4 Model B

### DS3231 real-time clock

| RTC Pin | Raspberry Pi Connection | Physical Pin |
|---|---|---|
| VCC (+) | 3.3V | 1 |
| SDA (D) | GPIO2 | 3 |
| SCL (C) | GPIO3 | 5 |
| GND (-) | Ground | 6 |
| NC | Not connected | — |

Expected address 0x68 on the Pi I2C bus. The Mega MPU6050 uses a different bus, so the matching address creates no documented collision.

### GC9A01 round TFT

| Display Pin | Raspberry Pi Connection | Physical Pin |
|---|---|---|
| VCC | 3.3V | 17 |
| GND | Ground | 20 |
| SCL | GPIO11 / SPI SCLK | 23 |
| SDA | GPIO10 / SPI MOSI | 19 |
| DC | GPIO25 | 22 |
| CS | GPIO8 / SPI CE0 | 24 |
| RST | GPIO27 | 13 |

The display uses SPI. Its SDA label means MOSI and SCL means SCLK. Display orientation is 180°. OAK-D physical connections remain `UNCONFIRMED`.

## Power distribution

| Source | Destination |
| --- | --- |
| 3S LiPo positive | HENGE UBEC IN+ |
| 3S LiPo negative | HENGE UBEC IN- |
| UBEC 6 V output | PCA9685 V+ |
| UBEC output ground | PCA9685 servo power ground |
| External adjustable 3.3 V buck | Six GY-530 VIN pins, GY-906 VCC, and GY-521 VCC |
| Mega 5 V | PCA9685 logic VCC |
| Regulated 5 V | Both A4950 VCC terminals and MQ-2 VCC |
| Nominal 12 V motor supply | Both A4950 VM terminals and ZK-5AD Motor Power + |

Do not power the eight external 3.3 V sensor modules from the Mega onboard 3.3 V pin. Exact sources of the encoder 5 V and regulated 5 V, XY-3606T 5.2 V output destination, controller supplies, and remaining branches are `UNCONFIRMED`. Do not assume a direct battery connection to the nominal 12 V terminals.

**Lighting** is disconnected. No pin or wiring is assigned for the planned white 5 V COB strip and XY-MOS module.

## Integration checks

This is a review of documented assignments against reference designs. The installed board revisions, software configuration, and physical results are `UNCONFIRMED`.

### Pins, interrupts, PWM, and startup

- No duplicate exclusive assignments appear in the master map. D20 and D21 are intentionally shared. The [Arduino Mega AVR pin definitions](https://github.com/arduino/ArduinoCore-avr/blob/master/variants/mega/pins_arduino.h) support external interrupts on D2, D3, D18, and D19. The other two external interrupt pins serve I2C. Verify yellow signal handlers, edge selection, green input sampling, and counts against the tested firmware and hardware.
- The same reference maps D4–D13 to PWM-capable pins. The table shows potential timer sharing only. Actual PWM usage, frequencies, enabled channels, timer changes, and library conflicts are `UNCONFIRMED`.

| AVR timer | Relevant Mega pins and documented roles |
| --- | --- |
| Timer0 | D4 (FL) and D13 (drawer) |
| Timer1 | D11 (BR) and D12 (drawer) |
| Timer2 | D9 (BL) and D10 (BR) |
| Timer3 | D5 (FL). D2 and D3 are encoder inputs |
| Timer4 | D6 and D7 (FR), D8 (BL) |

- Review any Timer0 changes against [Arduino AVR timekeeping](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/wiring.c). D13 also has the built-in LED function. Check bootloader, reset, and LED activity for unintended drawer commands. Keep drive and drawer outputs safe throughout startup. Verify PCA9685 startup behavior with OE disconnected before allowing servo power or motion.
- The [A4950 IC schematic](https://www.allegromicro.com/~/media/Files/Datasheets/A4950-Datasheet.ashx?la=en) describes a single bridge. The owner's dual-channel and VM/VCC labels describe modules. Confirm the exact board layout, terminal functions, and current ratings before using IC specifications for the assembled boards.

### Bus and supply checks

- The nine listed Mega device addresses are distinct after successful ToF initialization. Check all actual responses, including enabled PCA9685 group addresses. The [NXP PCA9685 data sheet, section 7.1](https://www.nxp.com/docs/en/data-sheet/PCA9685.pdf) gives a default All Call address of 0x70 in 7-bit notation. Its actual configuration is `UNCONFIRMED`. Verify the Pi RTC separately.
- Verify SDA/SCL idle voltages, effective parallel pull-ups and their supply rails, input limits, and any level-shifting requirements. The PCA9685 logic supply is 5 V while the sensor modules use 3.3 V. Include Mega and breakout pull-ups and review the [AVR Wire initialization](https://github.com/arduino/ArduinoCore-avr/blob/master/libraries/Wire/src/utility/twi.c) for internal pull-ups. Check XSHUT separately for each module.
- Verify the external 3.3 V rail with all eight sensors under load. Confirm each servo variant's 6 V rating, converter capacity, loaded voltages, fuse ratings, common returns, and power branches. Reconcile the 11.1 V nominal, 12.6 V fully charged pack with the nominal 12 V loads. A nominal setting alone does not establish compatibility.

Recheck after any relevant software, library, or hardware change. For future connections, record both endpoints, signal, voltage, confirmation source, and date. Record physical findings in [TEST_LOG.md](TEST_LOG.md).
