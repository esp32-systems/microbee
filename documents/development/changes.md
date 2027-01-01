# Changes

Version 1.0 is the first release.

## 1st January 2027 : version 1.3

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.2

- **On the SD card, everything but the ROMs is in `/software/microbee`**, which was `/microbee`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/microbee`.
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.1

- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.

## 29th December 2026 : version 1.0

- The crashes in HoneySoft Arcade Games Vol 1 are from a damaged image, and MAME has them too. The emulator wasn't changed. `limits.md` has the games.
- `source/scripts/honeysoft.py` says if a HoneySoft disk is damaged like that.
- Two more tests : a disk with two sizes of sector, and that script.
- Most of the games were played, not only started : `validation.md`.
- On the board, all nine models start at full speed. The owner tried the games there, and okayed it.

## 28th December 2026

The first that works : nine models, disks, tapes, sound, the joystick, the printer and the clock.
