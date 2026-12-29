// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys for the emulator itself, and starting things
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Ctrl-Escape     Turn it off and on
//      Ctrl-F12        Turbo
//
//      Typing, a tape's LOAD, and a program all wait until the machine is ready. That is some time after it is turned on, and once
//      it has finished with the disk, as nothing says so. A program is put in memory once BASIC has started, or it would clear it.
//

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "microbee.h"
#include "microbee_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define READY_FRAMES    (100)                                                       // BASIC has started by now,
#define QUIET_FRAMES    (100)                                                       // or the disk is quiet, as CP/M has
#define TAPE_FRAMES     (50)
#define BUSY_FRAMES     (10)                                                        // A disk stops for less than this
#define MOST_PROGRAM    (4 * 1024 * 1024)
#define PAUSE_CODE      ('\x01')                                                    // In what is typed

static volatile bool resetWanted = false,turboWanted = false;
static char *toType = NULL;                                                         // What is left of it
static uint8_t *program = NULL;                                                     // To be started
static char programName[FS_MAXFILENAMESIZE+1];
static int programSize = 0;
static int frames = 0,quiet = 0,typeAt = -1,wait = 0;

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    DBGKeyPressed(code);
    #endif
    if (code == KEY_ESC && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }

// *******************************************************************************************
//
//                                         Starting it
//
// *******************************************************************************************

void INPTypeAt(int n) { typeAt = n; }

void INPTypeWhenReady(const char *text) {
    free(toType);
    toType = strdup(text);
    char *to = toType;
    for (const char *p = text;*p != '\0' && toType != NULL;p++) {
        if (p[0] == '\\' && p[1] == 'n') { *to++ = '\n';p++; }
        else if (p[0] == '\\' && p[1] == 'e') { *to++ = 27;p++; }
        else if (p[0] == '\\' && p[1] == 'p') { *to++ = PAUSE_CODE;p++; }
        else *to++ = *p;
    }
    if (toType != NULL) *to = '\0';
}

void INPRestart(void) {
    free(toType);toType = NULL;
    free(program);program = NULL;
    frames = quiet = wait = 0;
    BEEReset();
    KEYIgnoreDown();
}

/**
 * @brief      The first model that hasn't, or has, disks. (If this one is right, it is used.)
 */
static void _NeedModel(bool hasDisks) {
    if (MODHas(BEEGetModel(),HAS_DISKS) == hasDisks) return;
    static const int8_t best[2][3] = { { MODEL_PC85B,MODEL_32K,MODEL_16K },{ MODEL_128K,MODEL_128P,MODEL_64K } };
    for (int i = 0;i < 3;i++) if (MODMissingROM(best[hasDisks][i])[0] == '\0') { BEESetModel(best[hasDisks][i]);return; }
}

/**
 * @brief      LOAD, and then RUN if it is BASIC. Machine code starts by itself, if its header says so.
 */
void INPStartTape(void) {
    char name[8];
    _NeedModel(false);
    INPRestart();
    TAPRewind();
    INPTypeWhenReady((TAPLook(name) == 'B') ? "LOAD\nRUN\n" : "LOADM\n");
}

bool INPStart(const char *name,const uint8_t *data,int size) {
    const char *type = strrchr(name,'.');
    if (type != NULL && strcasecmp(type,".tap") == 0) {
        if (!TAPInsertData(name,data,size)) return false;
        INPStartTape();
        return true;
    }
    if (PRGIsProgram(name)) {
        _NeedModel(false);
        INPRestart();
        program = malloc(size);programSize = size;
        snprintf(programName,sizeof(programName),"%s",name);
        if (program != NULL) memcpy(program,data,size);
        return program != NULL;
    }
    if (!DSKInsertData(0,name,data,size)) return false;
    _NeedModel(true);
    INPRestart();
    return true;
}

bool INPStartFile(const char *name) {
    const int32_t h = FSOpenMode((char *)name,FSMODE_READ);
    const int32_t size = (h < 0) ? 0 : FSSize(h);
    uint8_t *data = (size > 0 && size <= MOST_PROGRAM) ? malloc(size) : NULL;
    const bool ok = data != NULL && FSRead(h,data,size) == size && INPStart(name,data,size);
    if (h >= 0) FSClose(h);
    free(data);
    return ok;
}

/**
 * @brief      Type up to the next pause, or the end of a line : it may use a tape or a disk, which has to finish first.
 */
static void _Type(void) {
    char *end = toType;
    if (*end == PAUSE_CODE) { memmove(toType,toType + 1,strlen(toType));wait = 50;return; }
    while (*end != '\0' && *end != PAUSE_CODE && *end != '\n') end++;
    if (*end == '\n') { end++;wait = (TAPWhere()[0] != '\0') ? TAPE_FRAMES : 0; }        // (LOAD doesn't listen at once.)
    const char was = *end;
    *end = '\0';
    KEYType(toType);
    *end = was;
    memmove(toType,end,strlen(end) + 1);
    if (was == '\0') { free(toType);toType = NULL; }
}

void INPFrame(void) {
    quiet = FDCIsBusy(&bee.fdc) ? 0 : quiet + 1;
    if ((++frames < READY_FRAMES || quiet < QUIET_FRAMES) && !(typeAt >= 0 && frames >= typeAt)) return;
    if (program != NULL) {
        if (!PRGLoadData(programName,program,programSize)) LOG("It isn't a program that this can run");
        free(program);program = NULL;
        return;
    }
    if (frames < typeAt || KEYIsTyping() || TAPIsMoving() || quiet < BUSY_FRAMES) return;
    if (wait > 0) { wait--;return; }
    if (toType != NULL) _Type();
}

void INPUpdate(void) {
    if (turboWanted) { turboWanted = false;BEESetTurbo(!BEEGetTurbo()); }
    if (resetWanted) { resetWanted = false;INPRestart(); }
}
