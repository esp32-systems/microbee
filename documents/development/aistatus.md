# Where it has got to

**It works on the PC and on the board, where its owner has tried it and passed it** (28th December 2026). It is at https://github.com/esp32-systems/microbee, and version 1.0 is its first release.

For whoever picks this up. Read it first, then `plans.md`.

- `../validation.md` has what was tried. LDOS, LS-DOS and three programs by others have been, and no more.
- The ROMs are in `build/roms/microbee` : `../roms.md`. They came from the owner's `~/Downloads`, `microbeem3.zip`, `microbeel2.zip` and `microbee(1).zip`.


## To compare with MAME

`mame microbeem4` or `microbeel2`, with `-rompath` where the owner's zip files are, and its other directories somewhere else. BREAK has to be held as it starts : a Lua script with `-autoboot_script` can do that.

## The rules

- `/aux/systems/common/reference.md` is how everything is done here.
- **The board isn't yours.** The owner has to say, each time, and `/aux/systems/board.md` says who has it.
- **Never commit ROMs or games.** They go in `build/` and `disks/`, which git ignores.
