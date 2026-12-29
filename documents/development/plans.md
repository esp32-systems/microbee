# The plan

The MicroBee, for the Olimex ESP32-P4-PC, Linux and Windows, by `/aux/systems/common/reference.md`.

**Started on 28th December 2026.** A box is ticked the moment that part is done.

## The models, and why

The ROMs that were here decided it. The simplest that starts BASIC was first, then one with disks, then better pictures.

- [x] 32K IC and 16K Standard : BASIC with nothing else.
- [x] PC85, both versions : more ROMs, and a self test to check the rest by.
- [x] 128K Standard : CP/M, and the games disks.
- [x] 64K : it needed only a ROM. There is no real disk to try it with.
- [x] Premium PC85 and 128K Premium : the attribute memory, and more characters.
- [x] 256TC : its keyboard, and 256K.

## The parts

- [x] The framework from `trs-80`, with the Z80 and the WD1793.
- [x] The 6545, the Z80 PIO and the clock chip.
- [x] Memory, ports, the picture, the keyboard and sound.
- [x] Disks : `.dsk` and `.img`, read and written.
- [x] Tapes, and programs.
- [x] The menu, settings, turbo, the debugger, the joystick and the printer.
- [x] `control.py`.
- [x] Tests that run by themselves.
- [x] The documents.
- [x] It compiles for the board.
- [ ] On the board.
- [ ] GitHub, if the owner wants it.

## Put off till later

| | |
| --- | --- |
| The Teleterm | Its ROMs are here |
| The serial port | Nothing here needs it, but for terminals |
| A hard disk | There is no image of one |
| WAV files of tapes | `.tap` is enough to start with |
