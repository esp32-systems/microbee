# What it was checked with

All on the PC, on 28th December 2026, by looking at pictures of the screen. **It hasn't been run on the board.** What is tested by itself is in `development/tests.md`.

## The models

| | |
| --- | --- |
| 16K Standard | BASIC 5.10 : typing, programs, tapes |
| 32K IC | BASIC 5.22e : the same, colours, the printer, the reset button. `PLAY` 1, 5, 10 and 13 are 220, 277, 370 and 440Hz |
| PC85 | The menu, BASIC, Wordbee, Telcom, the calculator, the monitor, setting it up. **Its self test passes** : ROMs, memory, picture and colours. The keyboard's was left out, and the serial and cassette ones need plugs |
| PC85, later | The menu, BASIC, Wordbee, the database, graphics, spreadsheet, and Viatel |
| Premium PC85 | The menu, BASIC, Wordbee, the database, graphics, spreadsheet, Videotex, Telcom, the calculator |
| 64K | Only a test disk made here |
| 128K Standard | CP/M 2.20, disk BASIC 6.23e, and all the disks below |
| 128K Premium | The menu, the monitor, the self test (as the PC85's), CP/M, disk BASIC, ChickenMan's Quads and Gendom, and the first screens of HoneySoft Arcade 3, Adventures 3 and the Colour Sampler |
| 256TC | The menu, the clock, the monitor, **every key in its own keyboard test**, and the self test, but for the serial port. The games disks draw their first screens, but nothing can be typed |

## Disks, on the 128K Standard

"Starts" means that its first screen was right, and no more.

| | |
| --- | --- |
| CP/M | `DIR`, `STAT`, BASIC. What is saved is there after a restart. A new disk from the menu works |
| Arcade Games 1 | 48 of its 52 entries start. Survivor was played, with the joystick. Space Invaders II, Space Lanes and Depth Charge don't, as their files on this disk have been renamed, with `-` for `/` : with the names put right, they do. Ladder doesn't, as part of it is missing from the disk's directory |
| ChickenMan's Games | All 7 start |
| HoneySoft Arcade 1 | Target, Destroyer and Hustle start. Robot Man, Scrambler, Viper and Eureka don't : track 10 of this image has part of another file in it |
| HoneySoft Arcade 3 | All 7 start, and their instructions |
| HoneySoft Adventures 3 | All 4 start |
| Colour Sampler | 1 to 8 work. 9 wasn't tried |
| Adventure Games 1 | All 26 start |
| Alan's Adventures 2, 3 and 4 | The menus. On 2, Zork I was played for two moves, and Zork II and Sorcerer start. On 4, The Hitchhiker's Guide, the Grotnik adventure and The Treasure of Elgon start. **The other games weren't tried** |
| Gamma v1.1 | It is for another machine, with a 68000. Version 1.2 is only 5K long |

## The rest

- Tapes : saved at 300 and 1200 baud on the 16K and 32K, and loaded again, by hand and by "Restart, and load it".
- Programs : `.bee`, `.com` and `.bin` ones made here. A `.mwb` hasn't been tried.
- The menu, choosing files, changing the model, and the settings after a restart. All four monitors.
- The debugger : code, registers, single steps, and going on.
- Loading CP/M took 1.2 seconds with "Fast", and 12.1 with "Real".
- Turbo : a loop that took more than 1200 frames had ended before 700.
