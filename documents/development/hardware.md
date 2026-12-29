# How it works

Where each fact is from : **M** is MAME's source (`mbee.cpp`, `mbee_m.cpp`, `mbee_v.cpp`, `mbee_cas.cpp`, `mc6845.cpp` and its floppy list), which was read for facts only. **R** is the ROMs, by what they do or by reading their code. **S** is other software here that was run. **F** is the files themselves. Where M and R disagree, R was believed.

## Clocks

| | Crystal | Z80 | A character | |
| --- | --- | --- | --- | --- |
| 16K | 12MHz | 2MHz | 1.5MHz | M |
| The others | 13.5MHz | 3.375MHz | 1.6875MHz | M |
| 256TC | 13.5MHz | 3.375 or 6.75MHz | 1.6875MHz | M |

- The 256TC changes speed with `IN` from port 9 : 6.75MHz if address bits 8 or 9 are set. (M)
- `PLAY 13` is 440Hz, as it should be, so the Z80's speed is right. (R)
- A frame is what the 6545 is told : usually 108 characters by 312 or 313 lines, about 50 each second. (R)

## Memory

| | 0000 | 8000 | C000 | E000 | F000 | F800 |
| --- | --- | --- | --- | --- | --- | --- |
| With ROMs | RAM | BASIC | A PAK | NET | Screen | Characters or colours |
| 64K | RAM | RAM | RAM | ROM | Screen | The same |
| 128K, 256TC | Banks of RAM, ROM and the picture | | | | | |

All from M, and the ROMs run with it :

- The 64K starts at `E000`, and all the others at `8000`.
- **PAKs** : port `0A` bits 0 to 2 choose one. Bit 3 is the second half of a 16K one.
- **NET** : `IN` from port `0A` chooses which half of an 8K one, by address bit 8.
- **Premium PC85** : port `1C` bit 5 chooses which 8K of `bas529a.rom` is at `8000`. `bas529b.rom` is at `A000`.
- **Banks** : ports `50` to `57`. `silver.u39` is a PAL, read as a ROM : for each 4K, and each value of port `50`, it says what is read and what is written.

## Ports

| | | |
| --- | --- | --- |
| `00`-`03` | The PIO : A, its control, B, its control | M |
| `04` `06` `07` | The clock : its address, and its data | M |
| `08` | Colours : bit 6 is the colour memory, not characters, at `F800`. Bits 1 to 3 add a little red, green and blue to all the paper | M |
| `09` | The 256TC's speed | M |
| `0A` | PAKs and NET | M |
| `0B` | Bit 0 : the letters' ROM is read at `F000`, and the keyboard isn't looked at | M, R |
| `0C` `0D` | The 6545 | M |
| `18`-`1B` | The 256TC's keyboard | M |
| `1C` | Premium : bits 0 to 3 are the bank of characters, 4 the attributes at `F000`, 5 BASIC's bank, 7 use them all | M |
| `44`-`47` | The disk controller, a WD2793 | M |
| `48` | Write : bits 0 and 1 the drive, 2 the side, 3 double density. Read : bit 7 is a byte or an interrupt waiting | M |
| `50`-`57` | Banks | M |

Models with ROMs have them all again 16 higher.

**The PIO's port B** : bit 0 tape in, 1 tape out (on the 256TC, a key is waiting), 2 to 5 the serial port, 6 the speaker, 7 the picture's sync on models with ROMs. (M)

**Port A** is the printer, or a joystick : bit 0 up, 1 down, 2 left, 3 right, 7 fire, each 0 when it is on. (S : from Survivor's code, then by playing it). With no joystick it reads `FF`. MAME gives 0 there, so Baboon behaves differently in it.

**HoneySoft's disks** have 40 tracks on one side : 10 sectors of 512 on the first five, then 5 of 1024. They have their own loader, and no directory. (S : from the images)

## The picture

- The 6545 gives an address and a line. The screen's byte chooses a character : below `80` is the letters' ROM, the rest are the characters that a program can make. (M)
- **Attributes** (Premium) : bits 0 to 3 are the bank of characters, 6 turns it over (light for dark), and 7 flashes. (M)
- **Colours, the first models** : a byte for each character. The low 5 bits choose the ink from the PROM `82s123.ic7`, and the rest, with port `08`, the paper. Each of red, green and blue has two levels that are added. (M)
- **Premium** : the low 4 bits are the ink and the high 4 the paper, as red, green, blue and bright. (M)

## The keyboard

- **It has no port.** The 6545's address bits 4 to 9 choose a key, and one that is down is the light pen. So a program reads the pen's address, or asks about one key with register 31. (M)
- It is looked at as the beam goes, and only while port `0B` is 0. The Premium PC85's ROM switches that in step with the picture, so it has to be exact. (R)
- **The 256TC** has a queue of codes : 7 bits of key, and bit 7 for down. The keys' numbers are from M, and its own keyboard test agrees with all of them. **When the queue is empty the port still gives the last code** : its self test reads 256 times and uses the last. M gives 0. (R)

## The clock

An MC146818. It has to be in 24-hour mode the first time, as the clock on Alan's Adventures doesn't set it. (S)

## Tapes

- 300 baud : a 1 is 8 waves of 2400Hz, and a 0 is 4 of 1200Hz. At 1200, a quarter as many. (M, R)
- `.tap` : `TAP_DGOS_MBEE` and a 0, then zeros, a 1, a header of 16 bytes and its checksum : name (6), type, length, where it goes, where it starts (2 each), speed, if it starts itself, a spare. Then blocks of 256 bytes, each with a checksum. The header is always at 300 baud. (M)
- The 16K's ROM starts each wave low, and the 32K's high, so after a pause the first half can't be seen. (R)

## Disks

- 5.25" and 3.5", with ten sectors of 512 bytes on each side of a track. (F)
- **A 400K `.img`** is 40 tracks of side 0, then 40 of side 1, with sectors 1 to 10. CP/M counts the second side's tracks downwards, from 79. (F, and it starts)
- **The second side** is asked for as track 79 less the one wanted. The ROM does that for tracks from 40 up (`FE 28 38 06 3E 4F`). `bn55.rom` has 80 and 159. The PJB disks look at `EF00` to see which ROM it is : not 0 is the first kind. (R)
- The boot sector goes to `0080`, and is started there. (R)

## Programs

`.mwb` goes to `08C0`, `.bee` to `0900` and `.com` to `0100`. `.bin` has a name, `1A`, where it goes, where it starts, and where it ends. (M)
