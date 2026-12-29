# Sources

**No code was copied from any source in the first table** : they were read for facts, or run to compare with.

| Source | What was taken from it |
| --- | --- |
| MAME's MicroBee driver, by its authors, and its floppy list | Ports, maps, clocks, colours, keys, tapes. `hardware.md` marks these M |
| The ROMs | What they expect. Parts were disassembled |
| The games disks | The joystick, the clock, and how `.img` files are arranged |

What the ROMs are is in `../roms.md`. They are not free to publish, and aren't in the repository.

## Code from the owner's other projects

| | From | |
| --- | --- | --- |
| `common` `display` `usb` `hid` `keyboard` `sound` `storage` `roms` `network`, `control.py` | `/aux/systems/components` | As it is, but `roms` can list more that are missing |
| `runtime`, `environment`, `z80`, `wd1793`, `testdisplay` | `trs-80` | Names changed |
| `control`, the menu, settings, and `microbee_run.c` | `trs-80` | The commands and items are the MicroBee's |

`microbee`, `crtc6545`, `z80pio` and `mc146818` are new.

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | The font, from the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
