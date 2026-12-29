# What it was checked with

All on the PC, on 28th and 29th December 2026, by looking at pictures of the screen. On the board, the owner has started it, and found that the keyboard works and that HoneySoft Arcade 1's games crash. That is the disk : see below. On 29th December all nine models started there at full speed, and so did Arcade Games 1, HoneySoft Arcade 3, ChickenMan's Games and Alan's Adventures 2. Robot Man got into its maze. The owner then tried the games there, and okayed it. **The sound hasn't been measured there.** What is tested by itself is in `development/tests.md`.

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
| 128K Premium | The menu, the monitor, the self test (as the PC85's), CP/M, disk BASIC, ChickenMan's Quads and Gendom, Space Lanes from HoneySoft Arcade 3, and the first screens of Adventures 3 and the Colour Sampler |
| 256TC | The menu, the clock, the monitor, **every key in its own keyboard test**, and the self test, but for the serial port. The games disks draw their first screens, but nothing can be typed |

## Disks, on the 128K Standard

"Starts" means that its first screen was right, and no more. "Played" means that keys were pressed for a minute or more, and it moved, scored or ended as it should. MAME 0.289 (`mbee128`) was given the same disk and keys where it says so.

| | |
| --- | --- |
| CP/M | `DIR`, `STAT`, BASIC. What is saved is there after a restart. A new disk from the menu works |
| Arcade Games 1 | 48 of its 52 entries start, and 46 of them were played : the list is below. Space Invaders II, Space Lanes and Depth Charge don't, as their files on this disk have been renamed, with `-` for `/` : with the names put right, all three were played. Ladder doesn't, as part of it is missing from the disk's directory |
| ChickenMan's Games | All 7 answer their keys. In Dragon no pair was taken away, and in Gendom no tile was placed |
| HoneySoft Arcade 1 | Target, Destroyer, Hustle and Eureka with the joystick (8) were played. **Robot Man, Scrambler, Viper and Eureka with the keyboard (4) crash, as the image is damaged.** MAME does the same with each of the four. `limits.md` has why |
| HoneySoft Arcade 3 | Space Invaders, Chilly Willy, Chopper Pilot, Lazer Blazer, Space Lanes and Depth Charge were played. Baboon was only taken to its choice of game here, but was played from Arcade Games 1 |
| HoneySoft Adventures 3 | All 4 answer `NORTH`, `INVENTORY` and `EAST` |
| Colour Sampler | 1 to 8 work, and 9, a test picture |
| Adventure Games 1 | All 26 start. Eye of Min and Survival answer commands, and Maths Adventure gets to its first question |
| Alan's Adventures 2 | Zork I, II and III, Deadline, Enchanter, Planetfall and Sorcerer all answer `look`, `inventory`, `north`, `examine all`, `west` and `wait` |
| Alan's Adventures 3 and 4 | On 3, Colossal Caves answers commands, and Citadel of Chaos gets to its menu. On 4, Leather Goddesses, Dogstar and Elgon answer commands, and The Hitchhiker's Guide and the Grotnik adventure start. **The others weren't tried** |
| Gamma v1.1 | It is for another machine, with a 68000. Version 1.2 is only 5K long |

### Arcade Games 1

| | |
| --- | --- |
| Played, first menu | Defender (three of them), Meteor Rescue, Galaxy, Minedrop, Asteroid Plus, Munch, Chopper Pilot, Scrambler, Chopper, Robotman, Space Invaders, Reef Runner, Emu Joust, Space Patrol, Frogger, Froghop, Star Striker, Survivor, Kilopede, King Kong, Viper, Brick-Ball, Penetrator |
| Played, second menu | Grotnik Wars, Target, Pinball, Eureka, Reeler, Break Out, Apple Panic, Bomber Raider, Asteroids (from the joystick menu, whose items 3 to 8 weren't tried), Cosmic Fighter, Gridfire, Chilly Willy, Baboon, Lazer Blazer, Scavenger, Leaping Lunar Limmo, Subatomic, Grooble Grab, Trains, Halloween Harry, Capture |
| Not got into play | Hoards of the Deep Realm stays at its title, and K for the keyboard does nothing. King Tut goes from its title to a nearly empty screen. MAME shows the same of King Tut, and the same title for Deep Realm, but then MAME stopped answering, so **it isn't known if Deep Realm is a fault here** |

## The rest

- Tapes : saved at 300 and 1200 baud on the 16K and 32K, and loaded again, by hand and by "Restart, and load it".
- Programs : `.bee`, `.com` and `.bin` ones made here. A `.mwb` hasn't been tried.
- The menu, choosing files, changing the model, and the settings after a restart. All four monitors.
- The debugger : code, registers, single steps, and going on.
- Loading CP/M took 1.2 seconds with "Fast", and 12.1 with "Real".
- Turbo : a loop that took more than 1200 frames had ended before 700.
