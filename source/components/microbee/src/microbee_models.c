// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_models.c
//      Purpose :   The models, and the ROMs of each
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A model is a line in a table : what it has, how much memory, and where each of its ROMs goes. The same files do for several.
//
//      The PAKs are ROMs of 8K at C000, one of which is chosen by port 0A. One of 16K has its second half 8 further on. The one at E000 is
//      called NET, and has 4K, or two halves of that.
//

#include <string.h>
#include "common_module.h"
#include "microbee_module.h"

enum { F_510A,F_510B,F_510C,F_510D,F_LETTERS_1,F_522A,F_522B,F_LETTERS,F_COLOURS,F_525A,F_525B,F_529A,F_529B,F_TELCOM10,F_TELCOM12,F_TELCOM321,
       F_WORDBEE12,F_WORDBEE13,F_HELP1,F_HELP2,F_EDASM,F_FORTH,F_LOGO,F_CHESS,F_SHELL,F_SHELL_B,F_SHELL_P,F_BUSY,F_BUSY_P,F_GRAPHICS,
       F_VIATEL,F_VIDEOTEX,F_56K,F_BN54,F_BN60,F_BANKS,F_256TC,F_LETTERS_256,FILES };

ROMFILE beeROMs[FILES + 1] = {                                                      // In that order
    { "bas510a.ic25",0x1000,true },{ "bas510b.ic27",0x1000,true },{ "bas510c.ic28",0x1000,true },{ "bas510d.ic30",0x1000,true },
    { "charrom.ic13",0x800,true },
    { "bas522a.rom",0x2000,true },{ "bas522b.rom",0x2000,true },{ "charrom.bin",0x1000,true },{ "82s123.ic7",0x20,true },
    { "bas525a.rom",0x2000,true },{ "bas525b.rom",0x2000,true },{ "bas529a.rom",0x4000,true },{ "bas529b.rom",0x2000,true },
    { "telcom10.rom",0x1000,true },{ "telcom12.rom",0x1000,true },{ "telco321.rom",0x2000,true },
    { "wbee12.rom",0x2000,true },{ "wbee13.rom",0x2000,true },{ "mwbhelp.rom",0x2000,true },{ "cmdhelp.rom",0x2000,true },
    { "edasm.rom",0x2000,true },{ "forth.rom",0x2000,true },{ "ozlogo.rom",0x2000,true },{ "chess.rom",0x2000,true },
    { "shell.rom",0x2000,true },{ "shell-b.rom",0x2000,true },{ "ppcshell.rom",0x2000,true },
    { "busy.rom",0x4000,true },{ "busy-p.rom",0x4000,true },{ "graphics.rom",0x4000,true },
    { "viatel.rom",0x2000,true },{ "vtex235.rom",0x2000,true },
    { "56kb.rom",0x1000,true },{ "bn54.bin",0x2000,true },{ "bn60.rom",0x2000,true },{ "silver.u39",0x4000,true },
    { "256tc_boot_1.20.u38",0x4000,true },{ "char256.u53",0x2000,true },{ NULL }
};

#define NONE            (-1)
#define OPTION(n)       ((n) + 64)                                                  // It does without this one
#define NO_PAKS         { NONE,NONE,NONE,NONE,NONE,NONE,NONE,NONE }
#define DISK_BEE        (HAS_COLOUR | HAS_DISKS)

static const struct {
    const char *name,*option;
    int has,ram;                                                                    // K
    int8_t rom[4],letters,net,paks[8];                                              // The ROMs are one after another
} models[BEE_MODELS] = {
    { "16K Standard","16k",HAS_ROM_PORTS,32,{ F_510A,F_510B,F_510C,F_510D },F_LETTERS_1,OPTION(F_TELCOM10),
      { OPTION(F_EDASM),NONE,NONE,NONE,NONE,NONE,NONE,NONE } },
    { "32K IC","32k",HAS_COLOUR | HAS_ROM_PORTS,32,{ F_522A,F_522B,NONE,NONE },F_LETTERS,OPTION(F_TELCOM12),
      { OPTION(F_WORDBEE12),OPTION(F_HELP1),OPTION(F_EDASM),OPTION(F_FORTH),NONE,NONE,NONE,NONE } },
    { "PC85","pc85",HAS_COLOUR | HAS_ROM_PORTS,32,{ F_525A,F_525B,NONE,NONE },F_LETTERS,F_TELCOM321,
      { F_WORDBEE13,OPTION(F_HELP2),OPTION(F_LOGO),OPTION(F_FORTH),OPTION(F_CHESS),F_SHELL,NONE,NONE } },
    { "PC85, later","pc85b",HAS_COLOUR | HAS_ROM_PORTS,32,{ F_525A,F_525B,NONE,NONE },F_LETTERS,F_TELCOM321,
      { F_WORDBEE13,OPTION(F_HELP2),OPTION(F_BUSY),OPTION(F_GRAPHICS),OPTION(F_VIATEL),F_SHELL_B,NONE,NONE } },
    { "Premium PC85","ppc85",HAS_COLOUR | HAS_PREMIUM | HAS_ROM_PORTS,32,{ F_529A,F_529B,NONE,NONE },F_LETTERS,F_TELCOM321,
      { F_WORDBEE13,OPTION(F_HELP2),OPTION(F_BUSY_P),OPTION(F_GRAPHICS),OPTION(F_VIDEOTEX),F_SHELL_P,NONE,NONE } },
    { "64K","64k",DISK_BEE,64,{ F_56K,NONE,NONE,NONE },F_LETTERS,NONE,NO_PAKS },
    { "128K Standard","128k",DISK_BEE | HAS_BANKS | HAS_CLOCK,128,{ F_BN54,NONE,NONE,NONE },F_LETTERS,NONE,NO_PAKS },
    { "128K Premium","128p",DISK_BEE | HAS_PREMIUM | HAS_BANKS | HAS_CLOCK,128,{ F_BN60,NONE,NONE,NONE },F_LETTERS,NONE,NO_PAKS },
    { "256TC","256tc",DISK_BEE | HAS_PREMIUM | HAS_BANKS | HAS_CLOCK | HAS_NEW_KEYS,256,{ F_256TC,NONE,NONE,NONE },F_LETTERS_256,NONE,NO_PAKS }
};

#define ROM_SPACE       (0x6000)                                                    // The Premium PC85 has the most

const char *MODName(int model) { return models[model].name; }
bool MODHas(int model,int what) { return (models[model].has & what) != 0; }
const char *MODOption(int model) { return models[model].option; }

/**
 * @brief      All the files that a model has to have, one after another.
 *
 * @return     The nth, or -1
 */
static int _Needs(int model,int n) {
    const int8_t all[] = { models[model].rom[0],models[model].rom[1],models[model].rom[2],models[model].rom[3],models[model].letters,models[model].net,
                           models[model].paks[0],models[model].paks[1],models[model].paks[2],models[model].paks[3],models[model].paks[4],
                           models[model].paks[5],
                           (models[model].has & (HAS_COLOUR | HAS_PREMIUM)) == HAS_COLOUR ? F_COLOURS : NONE,
                           (models[model].has & HAS_BANKS) ? F_BANKS : NONE };
    for (unsigned i = 0;i < sizeof(all);i++) if (all[i] >= 0 && all[i] < OPTION(0) && n-- == 0) return all[i];
    return -1;
}

static uint8_t *_File(int n) {                                                      // Its data, or NULL. It may have been sent since.
    if (n == NONE) return NULL;
    if (n >= OPTION(0)) n -= OPTION(0);
    ROMTryAgain("microbee",&beeROMs[n]);
    return beeROMs[n].data;
}

const char *MODMissingROM(int model) {
    for (int i = 0,n;(n = _Needs(model,i)) >= 0;i++) if (_File(n) == NULL) return beeROMs[n].name;
    return "";
}

void MODRequire(int model) {
    for (int i = 0;i < FILES;i++) beeROMs[i].isOptional = true;
    for (int i = 0,n;(n = _Needs(model,i)) >= 0;i++) beeROMs[n].isOptional = false;
}

void MODLoad(int model) {
    bee.model = model;bee.has = models[model].has;
    bee.ramSize = models[model].ram * 1024;
    memset(bee.rom,0xFF,ROM_SPACE);
    for (int i = 0,at = 0;i < 4;i++) {
        const int n = models[model].rom[i];
        if (n == NONE) continue;
        memcpy(bee.rom + at,_File(n),beeROMs[n].size);at += beeROMs[n].size;
    }
    const int letters = models[model].letters,size = beeROMs[letters].size;
    for (int i = 0;i < 2;i++) memcpy(bee.letters + i * BEE_PCG,_File(letters) + ((size > BEE_PCG) ? i * BEE_PCG : 0),BEE_PCG);
    for (int i = 0;i < BEE_PAKS;i++) {
        const int n = models[model].paks[i & 7];
        uint8_t *data = _File(n);
        const bool hasIt = data != NULL && (i < 8 || beeROMs[n % OPTION(0)].size > 0x2000);
        bee.paks[i] = hasIt ? data + ((i < 8) ? 0 : 0x2000) : NULL;
    }
    const int net = models[model].net;
    bee.net[0] = _File(net);
    bee.net[1] = (bee.net[0] != NULL && beeROMs[net % OPTION(0)].size > 0x1000) ? bee.net[0] + 0x1000 : bee.net[0];
}
/**
 * @brief      The colour PROM, and what says which memory is where. (Only if the model has them.)
 */
const uint8_t *MODColours(void) { return _File(F_COLOURS); }
const uint8_t *MODBanks(void) { return _File(F_BANKS); }
