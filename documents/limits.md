# What it doesn't do

## What it hasn't got

- The Teleterm and the later Premium Plus, whose ROMs are here, and the 68000 machine called Gamma. `gamma` disk images are for that one.
- The serial port. Telcom, Viatel and Videotex start, but there is nothing to talk to.
- The hard disk, the 256TC's speech and network, and the MicroBee mouse.
- Tapes as sound (`.wav`), only as `.tap`.

## Disks that don't start

- **Four games on the HoneySoft Arcade Games Vol 1 disk here crash : Robot Man, Scrambler, Viper and Eureka with the keyboard.** The image is damaged. Somebody copied a CP/M program, `CP.COM`, to the disk, and it went over the games on tracks 10 and 14. That is why Robot Man's high scores say `cp: internal inconsistency`. What was there can't be got back from this file. **Arcade Games 1 has good copies of all four.** `python3 source/scripts/honeysoft.py game.dsk` says if a HoneySoft disk has been damaged like this.
- On Arcade Games 1, Hoards of the Deep Realm and King Tut haven't been got past their titles.
- **The 64K has only been started with a disk that was made to test it.** It says `System unreadable` with all the real ones that were tried, which are for the 128K.
- **The 128K Premium and the 256TC don't start the "PJB" disks** : Alan's Adventures, Adventure Games 1 and Arcade Games 1. The disk asks for its second side in one of two ways, by looking at a byte that the ROM leaves in memory. Version 2.03 of the ROM leaves a 0 there, but only knows the other way. With `bn56.rom` or `bn54.bin` in place of `bn60.rom` they start. It isn't known if a real one did the same.
- **On the 256TC, nothing can be typed in the games disks here.** They look at the old keyboard, which it hasn't got. Use the 128K.
- An `.img` file has to be 400K or 800K. No 800K one has been tried, so the order of its tracks is a guess.

## What differs

- The Z80 never waits for the picture's memory.
- Changes while a row of characters is being drawn are seen in the next frame.
- All of a disk's track is either single or double density, not some of each.
- The colours of the paper are from MAME's understanding of the circuit. On the `pc85b` it is grey, as its ROM adds a little of each colour with port `08`.
- The picture fills the height of the display, so letters may not be the shape that they were.
