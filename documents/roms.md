# The ROMs

They aren't included, as they are copyright.

**Put them in `/systems/roms/microbee` on the SD card.** On a PC that is `roms/microbee`, in the directory that the program is in, or `build/roms/microbee` if you built it yourself.

Only the files of the model that you use have to be there. A file that is listed again is the same one. The names are those that MAME uses, in its sets `mbee`, `mbeeic`, `mbeepc85`, `mbeepc85b`, `mbeeppc`, `mbee56`, `mbee128`, `mbee128p` and `mbee256`. There is no official place to download them. They can be read from the chips of a machine that you have.

| File | Size | | SHA-256 of the one that was tried |
| --- | --- | --- | --- |
| | | **The 16K Standard** | |
| `bas510a.ic25` | 4K | BASIC 5.10, in four parts | `2e45a215fc9fa5af109dbc2af4ac67eef5e6b3517d4ad3c7273cd5b2aba49ecf` |
| `bas510b.ic27` | 4K |  | `684672600de7bfde7e14ecc2e1e24a3aa99dcfae463c6177c3ebde271897d234` |
| `bas510c.ic28` | 4K |  | `c7618b160c08369b33aa55a8dc06b5b3050ad6fb5d7ac073df5de7c7abee1b19` |
| `bas510d.ic30` | 4K |  | `96c0f48043609ae7823d21a280a9683c20a84134ea51dd7cea4b01b9c16cab52` |
| `charrom.ic13` | 2K | The letters | `0903483961eec624431914ace5834a09cc2ceb9d95a28001625972d56a545cb0` |
| `telcom10.rom` | 4K | Can do without. Telcom 1.0, a terminal | `7a39077d52112dd4db09dfcc4dbc0cb08a0959fc30873053e394a18d597ace49` |
| `edasm.rom` | 8K | Can do without. EDASM, an assembler | `470fc6a5722fb649ab21f87d5b4cd2ce18a37f7288bcd90c1294a9f60586f303` |
| | | **The 32K IC** | |
| `bas522a.rom` | 8K | BASIC 5.22e, in two parts | `a3aa1ce0e1895dd8e8b9e61d6d6a592546981177455ee3a8b08fb202e91a750c` |
| `bas522b.rom` | 8K |  | `59d5d5e8f000ca3cd2aa8388ef28cdc56ed464d7b463676d42d3812e7c960210` |
| `charrom.bin` | 4K | The letters, for all but the 16K and 256TC | `21cd6f6159d625e3bf11bcf82449ba6d7c3cfeecb716dd4883a433ae21a2b890` |
| `82s123.ic7` | 32 bytes | The colours, for all but the 16K, the Premiums and the 256TC | `47eccbedce57dda1255e243355dfde3314ac5e2ec84e7385aa4862fad0d7080b` |
| `telcom12.rom` | 4K | Can do without | `dafe44a4f2378adcc142225d0f7a4d0eb88297a2696ad65749be631c11869e25` |
| `wbee12.rom` | 8K | Can do without. Wordbee 1.2 | `cbf2d0c56f53e98b69c96c5a8e116eead38bc27fb1f5b0d7befcc2255cf13920` |
| `mwbhelp.rom` | 8K | Can do without. Help | `5fddfa13e1a64392dd7e14414e308b706b5ecb2048c712a8eaaf11ceb5393930` |
| `edasm.rom` | 8K | Can do without |  |
| `forth.rom` | 8K | Can do without | `6dd347d2d73abd39b3d43b1c59fafa3e932a7252caa79647f54bd1d7e1215d47` |
| | | **The PC85s** | |
| `bas525a.rom` | 8K | BASIC 5.25, in two parts | `24e13385479693e7fb51a22af4bbb6f18f762647adbd3d21d2e4d49ff04c6393` |
| `bas525b.rom` | 8K |  | `d81ee95f5e50260b5265f831736f7e379be828b7b76a0ce23d33e0eab0319dce` |
| `charrom.bin` | 4K |  |  |
| `82s123.ic7` | 32 bytes |  |  |
| `telco321.rom` | 8K | Telcom 3.21 | `2fb65a6ac6d2338c5fe7bb5adcca90cb741ad1a7f8aea4bc7c4196b2eaacf647` |
| `wbee13.rom` | 8K | Wordbee 1.3 | `cc001ae6c95230f0efe6824e3de0fe4a20ff5dd90ce002e1a5df8266291067e3` |
| `shell.rom` | 8K | The menu of the `pc85` | `a4a07b708ea58a1647aa52f8baa8bd53e1ad50229539f5979c8be6a6a111286e` |
| `shell-b.rom` | 8K | The menu of the `pc85b` | `5974c2af8386785bb4eb060ceaa7a6fb9c9414449d546a7bb5625fd92619d867` |
| `cmdhelp.rom` | 8K | Can do without, as can the rest. Help | `aabf7bd0e36e58e460ab5fbaf9d2f79897b7b6718980cb9a5db30205e95d1fcb` |
| `ozlogo.rom` | 8K | `pc85` : Logo | `707d4d870cb2db8c5d8273352213d1e8214e07dbf20e59e587b01dba4dc5f3de` |
| `forth.rom` | 8K | `pc85` : Forth |  |
| `chess.rom` | 8K | `pc85` : chess | `319aa253addb0e2980fa54972ba32d0dc5718892a6d37ad06c781047ac8a272e` |
| `busy.rom` | 16K | `pc85b` : the spreadsheet and the database | `c2077e1cdcef6646a20d083b9569f77567b1284acc9d2d16059e2b2720d2aea5` |
| `graphics.rom` | 16K | `pc85b` : the graphics program | `0e49601b34fee5ed284547e9dfdb42b695c28493b5bee6a077055329f5156d12` |
| `viatel.rom` | 8K | `pc85b` : Viatel | `e62df2cf1206c14ef49032ec4bf62177aff1e483fe1ed7e85925498ffbb487fa` |
| | | **The Premium PC85** | |
| `bas529a.rom` | 16K | BASIC 5.29, in two parts | `dcccccc639e5c8da3a2828bc61c17a4600ed3beeecd602ec0fec3cfe1352d761` |
| `bas529b.rom` | 8K |  | `55560374d5952bc91cf5e33b5ec1416e126cf413343061aa45358a7312e2a6c8` |
| `charrom.bin` | 4K |  |  |
| `telco321.rom` | 8K |  |  |
| `wbee13.rom` | 8K |  |  |
| `ppcshell.rom` | 8K | The menu | `4dc776293ab1bf06ab7ac5357fca16746180c85751fb92fe376f49705f9fa539` |
| `cmdhelp.rom` | 8K | Can do without, as can the rest |  |
| `busy-p.rom` | 16K |  | `557d5ebde8e091c008b336beff926eccd10c10323a1d25f0cabce3755b74b2ff` |
| `graphics.rom` | 16K |  |  |
| `vtex235.rom` | 8K | Videotex | `96831b1c0cebe97e8a67cc84f305886e19b1151834fed2e6aeff36b4be8fb1dd` |
| | | **The 64K** | |
| `56kb.rom` | 4K | Starts a disk | `1a5cf3981a7f24485a08dbc6d79e9c6b07789655d1f6480e4bc48fae3203ec5e` |
| `charrom.bin` | 4K |  |  |
| `82s123.ic7` | 32 bytes |  |  |
| | | **The 128K Standard** | |
| `bn54.bin` | 8K | Starts a disk | `0bb2d7d421e0b159c0ec6da1b9fd0c234da5af591cf8976580e1817c26ec7ec4` |
| `charrom.bin` | 4K |  |  |
| `82s123.ic7` | 32 bytes |  |  |
| `silver.u39` | 16K | How the memory's banks are chosen, for this and the next two | `1348414b3e57e181c5d5279e0df40ca8edade0ecc0f7076c9fca44841c636eef` |
| | | **The 128K Premium** | |
| `bn60.rom` | 8K | The menu, version 2.03 | `4415e8760eed06c0fa5fc9380fa97b121afeb61dde50b037325b2cb3509050dd` |
| `charrom.bin` | 4K |  |  |
| `silver.u39` | 16K |  |  |
| | | **The 256TC** | |
| `256tc_boot_1.20.u38` | 16K | The menu, version 1.20 | `db45088f0fd0144b7126739cda82f31f8a9c42068b6bcadb51906976eb3dbbb5` |
| `char256.u53` | 8K | The letters | `ff7699f8912a3855d6080df2f6b0c69760431c891e4d30918ce4d509fbc45a5f` |
| `silver.u39` | 16K |  |  |

Other versions of a file may work, under the same name. `bn56.rom`, renamed to `bn60.rom`, makes the 128K Premium start the disks that its own ROM can't (`limits.md`).

## Disks

There are none with it. CP/M is needed to use them, and games disks have it on them already.
