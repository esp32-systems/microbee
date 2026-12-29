# Where it has got to

**It works on the PC. The owner has run it on the board** (by 29th December 2026) : the keyboard works, but games on HoneySoft Arcade Games Vol 1 crashed. That was a damaged disk image, not the emulator, and `../limits.md` says which games. The owner then tried it on the board again with Arcade Games 1, and okayed it, on 29th December. It is at https://github.com/esp32-systems/microbee.

For whoever picks this up. Read it first, then `plans.md`, and `../todo.md` for what is left.

- `../validation.md` has what was tried and what was seen. `hardware.md` has how the machine works, and where each fact is from.
- The ROMs are in `build/roms/microbee` : `../roms.md`. They came from the owner's `~/Downloads`, which is read only.
- `build/card` is a pretend SD card, with the disks in `microbee/disks`. Start one with `build/microbee -storage build/card -load build/card/microbee/disks/chicken.dsk`.
- `build/tools` has small scripts for taking pictures of many runs. They aren't kept by git, and nothing depends on them.

## What is easily broken

- **The keyboard is the 6545's light pen.** ROMs switch the scan on and off in step with the picture, so `CRTCScan()` has to follow the beam exactly. If it doesn't, keys are lost on the Premium PC85 and in disk BASIC.
- **The 256TC's keyboard port keeps its last code** when it has nothing new. Its self test depends on it.
- A 400K `.img` has all of side 0, then all of side 1, and its sectors are numbered from 1.
- Typing by itself waits for the disk to stop, or keys are lost.

## The rules

- `/aux/systems/common/reference.md` is how everything is done here.
- **The board isn't yours.** The owner has to say, each time, and `/aux/systems/board.md` says who has it.
- **Never commit ROMs or games.** They go in `build/`, which git ignores.
