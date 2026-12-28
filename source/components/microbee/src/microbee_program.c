// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_program.c
//      Purpose :   Loading a program without a disk or a tape
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      These files are what others' emulators use. All but .bin are only memory :
//
//          .mwb    BASIC, from 08C0        .bee    Machine code, from 0900         .com    The same, from 0100
//          .bin    Any : a name, a byte of $1A, and three addresses first, which are where it starts, and its first and last bytes
//
//      BASIC's ROM has where it goes when it is restarted in 00A2. A program is run by starting there. The models with disks haven't got
//      BASIC, so they can't use these.
//

#include <string.h>
#include <strings.h>
#include "common_module.h"
#include "microbee_module.h"

#define RESTART         (0x00A2)                                                    // BASIC's variables
#define EXECUTE         (0x00A6)
#define RUN_BASIC       (0x801E)                                                    // The ROM : run the program that is in memory

static const char *_Type(const char *name) { const char *p = strrchr(name,'.');return (p == NULL) ? "" : p + 1; }

bool PRGIsProgram(const char *name) {
    const char *t = _Type(name);
    return strcasecmp(t,"mwb") == 0 || strcasecmp(t,"bee") == 0 || strcasecmp(t,"com") == 0 || strcasecmp(t,"bin") == 0;
}

static void _PokeWord(uint16_t address,uint16_t n) { BEEPoke(address,n);BEEPoke(address + 1,n >> 8); }

bool PRGLoadData(const char *name,const uint8_t *data,int size) {
    const char *t = _Type(name);
    int at = 0x100,start = 0x100;
    if (!(bee.has & HAS_ROM_PORTS) || !PRGIsProgram(name)) return false;
    if (strcasecmp(t,"mwb") == 0) { at = 0x8C0;start = RUN_BASIC; }
    if (strcasecmp(t,"bee") == 0) at = start = 0x900;
    if (strcasecmp(t,"bin") == 0) {
        const uint8_t *end = memchr(data,0x1A,size);
        if (end == NULL || end + 7 > data + size) return false;
        start = end[1] | (end[2] << 8);at = end[3] | (end[4] << 8);
        const int last = end[5] | (end[6] << 8);
        size -= end + 7 - data;data = end + 7;
        if (last < at) return false;
        if (last - at + 1 < size) size = last - at + 1;
        if (start == 0xFFFF) start = -1;
        else _PokeWord(EXECUTE,start);
    }
    if (at + size > bee.ramSize) return false;
    for (int i = 0;i < size;i++) BEEPoke(at + i,data[i]);
    if (start < 0) return true;
    _PokeWord(RESTART,start);
    z80.pc = start;z80.halted = false;
    return true;
}
