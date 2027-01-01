# Using it

It is a MicroBee, with four disk drives and a cassette recorder. It needs ROMs : see `roms.md`.

## The models

| `-model` | | It starts with |
| --- | --- | --- |
| `16k` | 16K Standard, the first. It has 32K of memory here. No colour | BASIC 5.10 |
| `32k` | 32K IC | BASIC 5.22e, in colour |
| `pc85` | PC85 | A menu : B is BASIC |
| `pc85b` | PC85, a later one, with other programs in its ROMs | A menu |
| `ppc85` | Premium PC85, with better graphics | A menu |
| `64k` | 64K, with disks. Also called the 56K | A disk |
| `128k` | 128K Standard. **The one for the games disks** | A disk |
| `128p` | 128K Premium | A menu, or the disk in drive A |
| `256tc` | 256TC, with a keyboard of its own | A menu, or the disk in drive A |

It is a 32K IC unless you choose another. Those without disks can't use them : when a disk is started from the menu, or with `-load`, it changes to one that can.

## On a PC

```
make -C source/microbee emulator
build/microbee -load game.dsk
```

It needs a C compiler, CMake and SDL3. `build/microbee --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| `-load <file>` | A disk (`.dsk`, `.img`), a tape (`.tap`) or a program (`.mwb`, `.bee`, `.com`, `.bin`) from the PC. It is started too |
| `-0` `-1` `-2` `-3` `<path>` | A disk in drive A, B, C or D, on the storage |
| `-tape <path>` | A tape, on the storage |
| `-model <name>` | See above |
| `-monitor <name>` | `colour`, `green`, `amber` or `white` |
| `-date <seconds>` | Where the clock starts, in seconds since 1970 |
| `-real` | Disks and tapes take as long as they did |
| `-turbo` | The Z80 as fast as it will go |
| `-speed <n>` | Times real speed, 1 to 16. 0 is flat out |
| `-type <text>` | Type it when it has started. `\n` is RETURN, `\e` is ESC, and `\p` waits a second |
| `-typeat <n>` | Type it at that frame |
| `-frames <n>` | Run for so long, then close, with any of the next four |
| `-screenshot` `-text` `-dump` `-samples` `<file>` | Save the picture, the characters on the screen, the memory, or the sound |
| `-debug` | Start in the debugger |
| `-storage <dir>` `-headless` `-control [port]` | Where the "SD card" is, no window, and `control.py` |

## Keys

Letters, digits and signs are the ones on the PC's keys, but for those over the digits, which are where the MicroBee has them : `"` is over 2, `&` over 6, `'` over 7, `(` over 8 and `)` over 9.

| | |
| --- | --- |
| Escape | ESC |
| End, Pause | BREAK |
| Home | LINE FEED |
| Backspace, Delete | BACKSPACE, DEL |
| Caps Lock | LOCK |
| `` ` `` | `@` |
| `#` | `^`, and `~` with Shift |
| The arrows | CTRL with E, S, D or X, which is what CP/M programs use. The 256TC has real ones |
| F1 to F12 | The 256TC's |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger |
| Ctrl-F12 | Turbo |
| Ctrl-Escape | Restart, as if it was turned off and on |

BASIC starts with small letters. SHIFT makes capitals.

A gamepad is a joystick on the parallel port, for games that have one. Its button is also the space bar.

## Disks

`.dsk` files (CPCEMU's kind, plain or extended) and `.img` files of 400K and 800K can be used. What is written is saved about a second after the last of it.

- **Most of the games disks are for the `128k`.** The 256TC starts some, but they look for the old keyboard, so nothing can be typed. `limits.md` says more.
- HoneySoft's Baboon asks for K, for the keyboard, at its title. Hold it down until the picture changes. Without it the game waits for a joystick.
- Frogger, on Arcade Games 1, is played with the arrow keys, and its Robotman, Scrambler, Viper and Eureka are the ones to use : those on HoneySoft's own disk are damaged.
- "(make an empty one here)", for a drive in the menu, makes an empty disk that CP/M can use at once. 384K of it is free.
- A disk with CP/M on it starts by itself.

## Tapes

`.tap` files, of the kind that start `TAP_DGOS_MBEE`. "Restart, and load it" does it all. By hand :

| | |
| --- | --- |
| `LOAD` or `LOAD "NAME"`, then `RUN` | A BASIC program |
| `SAVE "NAME"` | Save one, at 300 baud |
| `SAVEF "NAME"` | The same, at 1200 |

What is saved goes at the end of the tape. With no tape in, choose "(make an empty one here)" for the tape in the menu first.

## The menu

It chooses the model, disks, tape, speeds, the monitor and the volume. The model changes at the next restart. What you choose is kept in `microbee.cfg`, which on the board is in `/software/microbee` on the SD card.

- **Reset button** : a BASIC program is kept.
- **Start a disk, tape or program** : choose a file, and it does the rest.
- **Disks and tapes** : "Fast" runs everything flat out while something loads.
- **Z80** : "Turbo" gives the processor all the time there is. The picture stays as it was.
- **Monitor** : colour, or a green, amber or white screen. The 16K is always one colour : amber, unless you choose another.

## The printer and the clock

What is printed is added to `printer.txt` on the storage (on the board, in `/software/microbee`). In BASIC, `OUTL#1` sends `LPRINT` and `LLIST` there.

The 128K models and the 256TC have a clock with a battery. It starts at the PC's time, and what is kept in its memory is in `clock-128k.rtc`, and so on, on the storage.

## The debugger

| | |
| --- | --- |
| Scroll Lock | Stop, and run again |
| F5, Escape | Run |
| F7, F8 | One instruction, or over a call |
| F9 | A breakpoint at the top line, or none |
| F2 | Back to where it is |
| F3, then F4 and F6 | The memory is a page of the RAM, and the one before or after |
| F1 | The reset button |
| 0-9, A-F | The code's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab, held | The picture |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, and reads and changes memory. `control.md` has it all.

```
control.py start game.dsk   send it, and start it
control.py type 'list\n'    type
control.py shot             save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
