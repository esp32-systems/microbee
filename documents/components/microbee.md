# The machine : `components/microbee`

| | |
| --- | --- |
| `microbee_machine.c` | Memory, ports, interrupts, reset, and running a frame. The Z80 is built into it |
| `microbee_models.c` | What each model has, and its ROMs |
| `microbee_run.c` | Frames at the right speed, turbo's share, and pausing |
| `microbee_video.c` | Drawing rows of characters, and the colours. On the board this is on core 1 |
| `microbee_sound.c` | The speaker, made into samples on core 1 |
| `microbee_keyboard.c` | Both kinds of keyboard, the joystick, and typing by itself |
| `microbee_disk.c` | `.dsk` and `.img` files |
| `microbee_tape.c` | `.tap` files, to and from the waves that the ROM makes and times |
| `microbee_program.c` | `.mwb`, `.bee`, `.com` and `.bin` files |
| `microbee_printer.c` | What is printed goes in a file |
| `microbee_battery.c` | The clock chip's memory is kept in a file |

**To add a model**, add a line to the table in `microbee_models.c`, and to the list in `microbee_module.h`.

**Time** : `BEENow()` is the time now, even inside a port's function.

**The keyboard** : `CRTCScan()` is told the time whenever a program could see the difference, and asks `seen` about each key that the beam has gone past.
