# The tests

| | Against | |
| --- | --- | --- |
| `make -C source/components/crtc6545/test test` | Worked out | The picture's shape, the light pen, and sharing its memory |
| `make -C source/components/z80pio/test test` | Worked out | Modes 0 and 3, and interrupts |
| `make -C source/components/mc146818/test test` | Worked out | The clock |
| `make -C source/shared/parts/wd1793/test test` | Worked out | The disk controller |
| `python3 source/tests/machine/run.py [word ...]` | Worked out | The whole machine : 33 tests, in about ten seconds. With words, only the tests that have one of them in their name |

The first four need no ROM, and GitHub would run them. The last needs `build/microbee` and the ROMs. It has BASIC and every key on five models, colours, the printer, tapes at both speeds, programs, starting from and writing to a disk on four models, a disk with two sizes of sector, finding a damaged HoneySoft disk, the self tests of the PC85 and 128K Premium, and the 256TC's clock. Its disks and tapes are its own.

**All of them passed on 29th December 2026.**

The Z80 is tested in `flare-one` and `amstrad-cpc`, not here.

A run that ends by itself, and leaves a picture to look at :

```
build/microbee -headless -speed 0 -model 32k -frames 700 -type 'print 6*7\n' -screenshot out.ppm
```
