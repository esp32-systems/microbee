// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_module.h
//      Purpose :   The MicroBee : a Z80, a 6545 with characters of its own, and disks or ROMs
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "z80_module.h"
#include "wd1793_module.h"
#include "crtc6545_module.h"
#include "z80pio_module.h"
#include "mc146818_module.h"
#include "roms_module.h"

//
//      Time is counted in dots of the picture : 12MHz for the first model, and 13.5MHz for the others. A T-state is 6, 4 or 2 of them.
//
#define BEE_CLOCK       (13500000)
#define BEE_DRIVES      (4)
#define BEE_MAX_SPEED   (16)
#define BEE_RAM         (0x40000)                                                   // The most that any has
#define BEE_ROM         (0x4000)
#define BEE_VIDEO       (0x800)                                                     // The screen, colours and attributes have this much each
#define BEE_PCG         (0x800)                                                     // A bank of characters : 128, of 16 bytes
#define BEE_PCG_BANKS   (16)
#define BEE_PAKS        (16)                                                        // The second halves of the 16K ones are after the first 8

typedef enum { MODEL_16K,MODEL_32K,MODEL_PC85,MODEL_PC85B,MODEL_PPC85,MODEL_64K,MODEL_128K,MODEL_128P,MODEL_256TC,BEE_MODELS } BEEMODEL;

enum {                                                                              // What a model has
    HAS_COLOUR = 1,HAS_PREMIUM = 2,HAS_DISKS = 4,HAS_BANKS = 8,HAS_NEW_KEYS = 16,HAS_CLOCK = 32,HAS_ROM_PORTS = 64
};

typedef struct {
    int model,has;                                                                  // What it is now
    uint8_t *ram;
    int ramSize;
    uint8_t *rom;                                                                   // At 8000, or E000 in the 64K. The Premium PC85's other BASIC is after it
    uint8_t *paks[BEE_PAKS],*net[2];                                                // The ROMs at C000 and E000, or NULL
    uint8_t *letters;                                                               // The character ROM : 4K
    uint8_t *screen,*colour,*attribute;                                             // 2K each
    uint8_t *pcg;                                                                   // The letters that are being used, then the banks
    uint8_t version[(1 + BEE_PCG_BANKS) * 128];                                     // Goes up when a character is changed
    uint8_t p08,p0A,p0B,p1C,p50;                                                    // The ports
    int netBank;
    CRTC crtc;
    PIO pio;
    RTC rtc;
    FDC fdc;
} BEESTATE;

extern BEESTATE bee;

typedef struct {
    uint64_t cycles,busy;                                                           // T-states, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} BEESTATISTICS;

//      microbee_models.c
extern ROMFILE beeROMs[];                                                           // All the files. Each model needs some of them
const char *MODName(int model);
bool MODHas(int model,int what);
const char *MODOption(int model);                                                   // For -model
const char *MODMissingROM(int model);                                               // The first that it needs and hasn't got, or ""
void MODRequire(int model);                                                         // Only its files have to be there
void MODLoad(int model);                                                            // Its memory and ROMs, into bee
const uint8_t *MODColours(void);                                                    // The colour PROM
const uint8_t *MODBanks(void);                                                      // What says which memory is where
//      microbee_machine.c
bool BEEInitialise(void);                                                           // false if there isn't enough memory
void BEESetModel(int model);                                                        // From the next reset
int BEEGetModel(void);
void BEEReset(void);                                                                // Turn it off, and on
void BEEPressReset(void);                                                           // The button : memory is kept
void BEESetTurbo(bool on);                                                          // The Z80 has all the time there is
bool BEEGetTurbo(void);
void BEEAdjustTurbo(int taken,int most);                                            // After a frame, microseconds
void BEERunFrame(bool draw);
int64_t BEENow(void);                                                               // Units since the start, even in the middle of a slice
int BEEClock(void);                                                                 // Units in a second
int BEEFrameTime(void);                                                             // Microseconds : the 6545 says
uint8_t BEEPeek(uint16_t address);                                                  // As the Z80 sees it, but nothing is changed by it
void BEEPoke(uint16_t address,uint8_t data);
void BEESetDate(int64_t seconds);                                                   // The clock starts then, not now
//      microbee_run.c
bool BEEUpdate(void);                                                               // Run a frame, if it is time for one
void BEESetSpeed(int times);                                                        // 0 is flat out
int BEEGetSpeed(void);
bool BEEIsFlatOut(void);                                                            // It is, or it is loading fast
void BEESetFastLoad(bool on);                                                       // Tapes and disks are as fast as they can be
bool BEEGetFastLoad(void);
void BEEPause(bool on);
bool BEEIsPaused(void);
void BEERunFrames(uint32_t frames);                                                 // Then pause
uint32_t BEEFramesLeft(void);
void BEEDrawNextFrame(void);
BEESTATISTICS *BEEGetStatistics(void);
//      microbee_video.c
#define VID_COLUMNS     (80)
#define VID_LINES       (16)
typedef struct {                                                                    // A row of characters
    uint8_t row,columns,lines,spare;
    uint8_t ink[VID_COLUMNS],paper[VID_COLUMNS];                                    // Palette numbers
    uint8_t dots[VID_LINES][VID_COLUMNS];
} BEEROW;
bool VIDInitialise(void);
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
void VIDSendRow(int row,int frames);                                                // As it is in memory now
void VIDFrame(void);                                                                // One has ended
void VIDSetPalette(void);                                                           // For this model
void VIDSetMonitor(int monitor);                                                    // Colour, or one of these
int VIDGetMonitor(void);
const char *VIDMonitorName(int monitor);
#define VID_MONITORS    (4)
void VIDText(int row,char *text);                                                   // What a row says : 81 bytes
//      microbee_sound.c
enum { SOUND_SPEAKER,SOUND_TAPE };
bool AUDInitialise(int sampleRate);
void AUDWrite(int what,uint8_t data,int64_t now);
void AUDAdvance(int64_t now);
void AUDFill(int16_t *stereo,int frames);
void AUDReset(int64_t now);
//      microbee_disk.c
bool DSKInsert(int drive,const char *name);                                         // On the storage, or "" for none
bool DSKInsertData(int drive,const char *name,const uint8_t *data,int size);        // Or one that has been read
bool DSKCreate(const char *name);                                                   // Make an empty one's file
const char *DSKWhere(int drive);
bool DSKIsBusy(void);
void DSKReset(void);
void DSKSave(void);                                                                 // What was written
void DSKUpdate(void);                                                               // Each frame : saves it, when it is quiet
//      microbee_tape.c
bool TAPInsert(const char *name);                                                   // On the storage, or "" for none
bool TAPInsertData(const char *name,const uint8_t *data,int size);
bool TAPCreate(const char *name);
const char *TAPWhere(void);
void TAPRewind(void);
int TAPPercent(void);                                                               // How far through it is
char TAPLook(char *name);                                                           // What is next : 'B' BASIC, or another for machine code. 0 for nothing
bool TAPIsMoving(void);                                                             // Something is reading it
void TAPFrame(void);                                                                // One has ended
bool TAPRead(int64_t now);                                                          // Its input to port B
void TAPWrite(bool level,int64_t now);                                              // and what port B sends
void TAPSave(void);                                                                 // What was recorded
//      microbee_keyboard.c
void KEYUpdate(void);                                                               // Once a frame
void KEYType(const char *text);
bool KEYIsTyping(void);
void KEYIgnoreDown(void);                                                           // Until they are let go
void KEYReset(void);
bool KEYIsAny(void);                                                                // Any of the first keyboard's
bool KEYSeen(uint16_t address);                                                     // The 6545 has sent this : is that key down ?
bool KEYHasNew(void);                                                               // The 256TC's : there is something to read
uint8_t KEYReadStick(void);                                                         // Port A, if there is a joystick on it
void KEYSetStick(int bits);                                                         // As if it had moved : 1 up, 2 down, 4 left, 8 right, 16 fire
uint8_t KEYReadNew(void);
//      microbee_program.c
bool PRGLoadData(const char *name,const uint8_t *data,int size);                    // .mwb .bee .com .bin : into memory, and start it
bool PRGIsProgram(const char *name);
//      microbee_printer.c
void PRNWrite(uint8_t data);
void PRNUpdate(void);                                                               // Each frame : saves it, when it is quiet
void PRNSave(void);

void BATLoad(void);                                                                 // The clock's memory, for this model
void BATUpdate(void);                                                               // Each frame : saves it, if it has changed
void BATSave(void);
