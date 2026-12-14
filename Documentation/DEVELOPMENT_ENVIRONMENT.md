# Arduino Mega 2560 development environment

## Compile a sketch

From the Sherlock repository root on Windows, run the [PowerShell script](../Tools/Compile-Arduino.ps1) with PowerShell 7.2 or newer. The verified shell was PowerShell 7.7.0. Choose one command for the relevant sketch and check its exit code before running another.

```powershell
pwsh -NoProfile -File .\Tools\Compile-Arduino.ps1 -SketchPath .\Arduino\Movement_Baseline\Movement_Baseline.ino
pwsh -NoProfile -File .\Tools\Compile-Arduino.ps1 -SketchPath .\Arduino\Movement_Development\Sherlock_V4_7_2_A\Sherlock_V4_7_2_A.ino
pwsh -NoProfile -File .\Tools\Compile-Arduino.ps1 -SketchPath .\Arduino\Movement_Development\Sherlock_V4_7_2_B\Sherlock_V4_7_2_B.ino
pwsh -NoProfile -File .\Tools\Compile-Arduino.ps1 -SketchPath .\Arduino\Movement_Development\Sherlock_V4_7_3\Sherlock_V4_7_3.ino
pwsh -NoProfile -File .\Tools\Compile-Arduino.ps1 -SketchPath .\Arduino\Diagnostics\ToF_6_Initial_Diagnostic\ToF_6_Initial_Diagnostic.ino
pwsh -NoProfile -File .\Tools\Compile-Arduino.ps1 -SketchPath .\Arduino\Diagnostics\ToF_6_Validated_Test\ToF_6_Validated_Test.ino
```

Use the main `.ino` file or its containing sketch folder. The names must match. The script resolves relative paths from the caller's working directory and accepts absolute paths. No Arduino IDE window, USB connection, or serial port is required.

The script runs a clean, verbose CLI compilation with all compiler warnings enabled. It streams output to the console and saves both output streams in a timestamped `Build/Arduino/<sketch>-*.log` under the repository root. Git ignores these local logs. The CLI manages intermediate files outside the sketch folder. The script never requests upload, serial monitoring, or device activation.

Check `$LASTEXITCODE` immediately after the command. Zero indicates successful compilation. A nonzero result means setup or compilation failed. Review the error and any compiler log before retrying. Record results in [TEST_LOG.md](TEST_LOG.md).

## Verified installation on 2026-12-12

| Item | Installed value |
| --- | --- |
| Arduino IDE | 2.3.10 |
| IDE executable | `C:\Users\asus\AppData\Local\Programs\Arduino IDE\Arduino IDE.exe` |
| Bundled Arduino CLI | 1.5.1, commit `01f3d4f2b` |
| CLI executable | `C:\Users\asus\AppData\Local\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe` |
| IDE CLI configuration | `C:\Users\asus\.arduinoIDE\arduino-cli.yaml` |
| Arduino AVR Boards | `arduino:avr` 1.8.8 |
| Processor | ATmega2560 |
| Board FQBN | `arduino:avr:mega` |
| Explicit build target | `arduino:avr:mega:cpu=atmega2560` |
| AVR GCC and G++ | 7.3.0, package `7.3.0-atmel3.6.1-arduino7` |
| Compiler directory | `C:\Users\asus\AppData\Local\Arduino15\packages\arduino\tools\avr-gcc\7.3.0-atmel3.6.1-arduino7\bin` |
| Sketchbook libraries | `C:\Users\asus\Documents\Arduino\libraries` |
| AVR core libraries | `C:\Users\asus\AppData\Local\Arduino15\packages\arduino\hardware\avr\1.8.8\libraries` |

## Configuration used during compilation

The CLI is bundled with the IDE and was absent from PATH during inspection. The script derives paths from `USERPROFILE`, calls the executable directly, and supplies the IDE YAML with `--config-file`. It sets these process variables for the build and restores previous values on exit. No persistent PATH or configuration edits are needed.

| Process variable | Value on this machine |
| --- | --- |
| ARDUINO_DIRECTORIES_DATA | `C:\Users\asus\AppData\Local\Arduino15` |
| ARDUINO_DIRECTORIES_DOWNLOADS | `C:\Users\asus\AppData\Local\Arduino15\staging` |
| ARDUINO_DIRECTORIES_USER | `C:\Users\asus\Documents\Arduino` (sketchbook) |
| ARDUINO_DIRECTORIES_BUILTIN_LIBRARIES | `C:\Users\asus\AppData\Local\Arduino15\libraries` (IDE libraries) |
| ARDUINO_UPDATER_ENABLE_NOTIFICATION | `false` |

If the installation changes, compare the CLI's selected core and libraries in the build log against [LIBRARIES.md](LIBRARIES.md). The script uses installed versions and performs no package management.

## Sandbox troubleshooting

- The Codex sandbox can redirect `LOCALAPPDATA` to an isolated directory without the installed core. The explicit paths above point the CLI to the existing installation.
- Even with the correct paths, Windows blocked `avr-g++.exe` inside the sandbox with `Illegal System DLL Relocation` during library discovery. If this recurs, request approval to run the same compile-only command outside the sandbox. The script does not elevate itself. The approved run and repeat both succeeded on this machine.

## Identifying older logs

The [baseline path](../Arduino/Movement_Baseline/Movement_Baseline.ino) now holds four-ToF movement V4.7.1. [MEGA-001](TEST_LOG.md#mega-001) used this filename for the initial six-ToF diagnostic before reorganization. Use the [source hashes and build records](TEST_LOG.md#mega-002) to identify each sketch. Compilation cannot verify [D30/D31 orientation](WIRING.md#installed-tof-sensors), sensor readings, movement, or electrical safety.
