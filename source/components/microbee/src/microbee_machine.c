// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_machine.c
//      Purpose :   Memory, ports and interrupts, and running a frame
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The Z80 is built in here, with its memory and ports.
//
//      Memory is in pages of 2K. One that isn't only memory has no pointer to write to, and is written the slow way : only the
//      characters that a program can make (the PCG) are like that, as each has a version, for the picture to know that it has changed.
//
//          With ROMs       RAM 0000, BASIC 8000, one of the PAKs C000, NET E000, the picture F000-FFFF
//          64K             RAM 0000, its ROM E000, the picture F000
//          The others      Each 4K is RAM, ROM or the picture, as port 50 and a PAL (silver.u39, read as a ROM) say. What is written can
//                          go somewhere else than where it would be read
//
//      The picture's 4K is two halves, which ports 08, 0B and 1C choose :
//
//          Lower           The screen, or the attributes. Port 0B has the letters read there
//          Upper           A bank of the PCG, or the colours
//
//      A frame is what the 6545 has been told to make. It is run in slices, each until something happens : a row of the picture, a
//      byte of the disk, the sync. A port that brings something nearer stops the slice.
//
//      The keyboard has no port. The addresses that the 6545 sends out for the picture choose keys as well, and one that is down is
//      its light pen, unless port 0B says not to. So the keys are looked at with each row of the picture, and whenever the Z80 asks, or
//      changes port 0B.
//

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "common_module.h"
#include "microbee_module.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define PAGE            (0x800)
#define PAGES           (32)
#define BLOCK           (0x1000)                                                    // What the PAL chooses
#define ROM_AT          (0x8000)
#define ROM_64K         (0xE000)
#define PAK_AT          (0xC000)
#define NET_AT          (0xE000)
#define VIDEO_AT        (0xF000)
#define OTHER_BASIC     (0x4000)                                                    // The Premium PC85 : where its last 8K is, in bee.rom
#define ROM_SPACE       (0x6000)
#define TURBO_MOST      (32)
#define KEY_ADDRESSES   (16)                                                        // The 6545 sends this many for each key

enum { P08_COLOUR = 0x40 };                                                         // The upper half is the colours
enum { P1C_BANK = 0x0F,P1C_ATTRIBUTE = 0x10,P1C_BASIC = 0x20,P1C_PREMIUM = 0x80 };
enum { B_TAPE_IN = 0x01,B_TAPE_OUT = 0x02,B_CTS = 0x08,B_SPEAKER = 0x40,B_LINK = 0x80 }; // Port B

BEESTATE bee;
static int nextModel = MODEL_32K;
static uint8_t *readPage[PAGES],*writePage[PAGES];                                  // NULL to write : the slow way
static uint32_t videoPages;                                                         // A bit for each that is the picture's, to read,
static uint32_t videoWrites;                                                        // and to write
static uint8_t *nothing,*nowhere;                                                   // Reads as $FF ; writes are lost
static int64_t base = 0;                                                            // The time that the Z80 was started at
static int unit = 4,nextUnit = 4;                                                   // Units in a T-state
static int rate = 1,rest = 0;                                                       // The Z80's T-states in each, with turbo
static bool turbo = false;
static int turboRate = 1;
static bool isSync = false;                                                         // The 6545's, for port B
static int64_t date = -1;                                                           // Seconds, when the machine's time was 0. -1 : it is now
static int frameCount = 0;

int BEEClock(void) { return (bee.model == MODEL_16K) ? 12000000 : BEE_CLOCK; }
int64_t KEEPINRAM(BEENow)(void) { return base + ((rate == 1) ? z80.elapsed * unit : z80.elapsed * unit / rate); }
static inline int64_t _Microseconds(int64_t t) { return t * 1000 / (BEEClock() / 1000); }
static inline int64_t _Units(int64_t us) { return us * (BEEClock() / 1000) / 1000 + 1; }
int BEEFrameTime(void) { return (int)_Microseconds((int64_t)bee.crtc.shape.width * bee.crtc.shape.height * CRTC_CHARACTER); }

// *******************************************************************************************
//
//                                          Memory
//
// *******************************************************************************************

static void KEEPINRAM(_SetRead)(int from,int size,uint8_t *data) {                  // NULL : there is nothing there
    for (int i = 0;i < size;i += PAGE) { readPage[(from + i) / PAGE] = (data == NULL) ? nothing : data + i;videoPages &= ~(1u << ((from + i) / PAGE)); }
}

static void KEEPINRAM(_SetWrite)(int from,int size,uint8_t *data) {
    for (int i = 0;i < size;i += PAGE) { writePage[(from + i) / PAGE] = (data == NULL) ? nowhere : data + i;videoWrites &= ~(1u << ((from + i) / PAGE)); }
}

static void _SetRAM(int from,int size,uint8_t *data) { _SetRead(from,size,data);_SetWrite(from,size,data); }

static inline uint8_t *_Characters(void) { return bee.pcg + ((bee.p1C & P1C_BANK) + 1) * BEE_PCG; } // (Bank -1 is the letters.)
static inline bool _IsColour(void) { return (bee.p08 & P08_COLOUR) && (bee.has & HAS_COLOUR); }

/**
 * @brief      Point the picture's pages at what the ports say.
 */
static void KEEPINRAM(_MapVideo)(void) {
    uint8_t *low = ((bee.p1C & 0x9F) == (P1C_PREMIUM | P1C_ATTRIBUTE)) ? bee.attribute : bee.p0B ? bee.pcg : bee.screen;
    uint8_t *high = _IsColour() ? bee.colour : _Characters();
    uint8_t *lowWrite = !(bee.p1C & P1C_ATTRIBUTE) ? bee.screen : (bee.p1C & P1C_PREMIUM) ? bee.attribute : nowhere;
    uint8_t *highWrite = (_IsColour() && !bee.p0B) ? bee.colour : NULL;
    for (int p = 0;p < PAGES;p++) {
        if (videoPages & (1u << p)) readPage[p] = (p & 1) ? high : low;
        if (videoWrites & (1u << p)) writePage[p] = (p & 1) ? highWrite : lowWrite;
    }
}

/**
 * @brief      The 128K and the 256TC. The PAL is given port 50's low six bits, the address's highest four, and what is being done, but
 *             not in that order. Its outputs are three bits for which 32K of RAM, and two that are low for the ROM and the picture.
 */
static void KEEPINRAM(_MapBanks)(void) {
    const uint8_t *pal = MODBanks();
    const int s = bee.p50,most = bee.ramSize / 0x8000 - 1;
    const int chosen = (s & 3) | ((s & 0x10) >> 1) | ((s & 0x0C) << 2);             // S0 S1 - S4 S2 S3 : its inputs 8 to 13
    for (int b = 0;b < 16;b++) {
        const int a = (b & 1) | (b & 4) | ((b & 2) << 2) | ((b & 8) << 1);          // A12 - A14 A13 A15 : its inputs 0 to 4
        for (int isWrite = 0;isWrite < 2;isWrite++) {
            const uint8_t out = pal[(chosen << 8) | a | (isWrite ? 0xC0 : 0x82)];
            int bank = ((out >> 4) & 1) | (out & 2) | ((s & 0x20) ? out & 4 : 0);
            uint8_t *ram = bee.ram + (bank & most) * 0x8000 + (b & 7) * BLOCK;
            const int at = b * BLOCK;
            const bool isVideo = !(out & 0x08),isROM = !(out & 0x40);
            if (isWrite) _SetWrite(at,BLOCK,ram); else _SetRead(at,BLOCK,isROM ? bee.rom + (b & 3) * BLOCK : ram);
            if (isVideo) { if (isWrite) videoWrites |= 3u << (b * 2); else videoPages |= 3u << (b * 2); }
        }
    }
}

/**
 * @brief      What the Z80 sees.
 */
static void KEEPINRAM(_Map)(void) {
    if (bee.has & HAS_BANKS) { _MapBanks();_MapVideo();return; }
    _SetRAM(0,0x8000,bee.ram);
    if (bee.has & HAS_ROM_PORTS) {
        const bool isPremium = (bee.has & HAS_PREMIUM) != 0;
        _SetRead(ROM_AT,0x2000,bee.rom + ((isPremium && (bee.p1C & P1C_BASIC)) ? 0x2000 : 0));
        _SetRead(ROM_AT + 0x2000,0x2000,bee.rom + (isPremium ? OTHER_BASIC : 0x2000));
        _SetRead(PAK_AT,0x2000,bee.paks[bee.p0A]);
        _SetRead(NET_AT,0x1000,bee.net[bee.netBank]);
        _SetWrite(ROM_AT,VIDEO_AT - ROM_AT,NULL);
    } else {
        _SetRAM(0x8000,ROM_64K - 0x8000,bee.ram + 0x8000);
        _SetRead(ROM_64K,0x1000,bee.rom);_SetWrite(ROM_64K,0x1000,NULL);
    }
    videoPages |= 3u << (VIDEO_AT / PAGE);videoWrites |= 3u << (VIDEO_AT / PAGE);
    _MapVideo();
}

uint8_t BEEPeek(uint16_t address) { return readPage[address / PAGE][address % PAGE]; }

static void KEEPINRAM(_WriteCharacter)(uint16_t address,uint8_t data) {
    uint8_t *p = _Characters() + address % PAGE;
    if (*p == data) return;
    *p = data;
    bee.version[(p - bee.pcg) / 16]++;
}

void BEEPoke(uint16_t address,uint8_t data) {
    uint8_t *p = writePage[address / PAGE];
    if (p == NULL) _WriteCharacter(address,data); else if (p != nowhere) p[address % PAGE] = data;
}

/**
 * @brief      The letters are copied from their ROM, one half of which the 6545's address chooses.
 */
static void _ChooseLetters(void) {
    const uint8_t *from = bee.letters + (((bee.crtc.reg[12] & 0x30) == 0x20) ? BEE_PCG : 0);
    if (memcmp(bee.pcg,from,BEE_PCG) == 0) return;
    memcpy(bee.pcg,from,BEE_PCG);
    for (int i = 0;i < 128;i++) bee.version[i]++;
}

// *******************************************************************************************
//
//                                         The ports
//
// *******************************************************************************************

static void KEEPINRAM(_CheckIRQ)(void) { Z80SetIRQ(PIOInterrupt(&bee.pio)); }

/**
 * @brief      Port B's lines. The link on the board gives the ROM models the sync there, for Telcom's clock ; the others have it high.
 */
static void KEEPINRAM(_SetLines)(bool isTape) {
    const uint8_t link = (!(bee.has & HAS_ROM_PORTS) || isSync) ? B_LINK : 0;
    PIOInput(&bee.pio,PIO_B,link | B_CTS | (KEYHasNew() ? B_TAPE_OUT : 0) | (isTape ? B_TAPE_IN : 0));
    _CheckIRQ();
}

static void KEEPINRAM(_Sent)(int port,uint8_t data) {
    if (port == PIO_A) { PRNWrite(data);PIOReady(&bee.pio,PIO_A);return; }
    const int64_t now = BEENow();
    AUDWrite(SOUND_SPEAKER,(data & B_SPEAKER) != 0,now);
    TAPWrite((data & B_TAPE_OUT) != 0,now);
}

static void KEEPINRAM(_RunDisk)(int64_t now) { FDCRun(&bee.fdc,_Microseconds(now)); }

static uint8_t KEEPINRAM(_DiskRead)(int reg) {
    const int64_t now = BEENow();
    return FDCRead(&bee.fdc,reg,_Microseconds(now));
}

static void KEEPINRAM(_DiskWrite)(int reg,uint8_t data) {
    FDCWrite(&bee.fdc,reg,data,_Microseconds(BEENow()));
    z80.stop = true;                                                                // Its next byte may be before this slice's end.
}

/**
 * @brief      The keyboard, up to now. The ROMs turn 0B on and off all the time, and some do it in step with the picture.
 */
static void KEEPINRAM(_ScanKeys)(int64_t now) { CRTCScan(&bee.crtc,now,!bee.p0B && KEYIsAny()); }

static int64_t _Seconds(void) {
    if (date >= 0) return date + base / BEEClock();
    const time_t t = time(NULL);
    const struct tm local = *localtime(&t),utc = *gmtime(&t);
    int days = local.tm_yday - utc.tm_yday;
    if (days > 1) days = -1;                                                        // (Over a new year)
    if (days < -1) days = 1;
    return (int64_t)t + days * 86400 + (local.tm_hour - utc.tm_hour) * 3600 + (local.tm_min - utc.tm_min) * 60;
}

void BEESetDate(int64_t seconds) { date = seconds; }

/**
 * @brief      The ROM models have most of these 10 further on as well.
 */
static inline uint8_t _Decode(uint8_t p) {
    if (!(bee.has & HAS_ROM_PORTS) || (p & 0xE0) != 0 || (p >= 0x1C && (bee.has & HAS_PREMIUM))) return p;
    return p & 0x0F;
}

static uint8_t KEEPINRAM(_In)(uint16_t port) {
    const uint8_t p = _Decode(port);
    switch (p) {
        case 0x00:  PIOInput(&bee.pio,PIO_A,KEYReadStick());return PIORead(&bee.pio,PIO_A);
        case 0x02:  _SetLines(TAPRead(BEENow()));return PIORead(&bee.pio,PIO_B);
        case 0x07:  if (bee.has & HAS_CLOCK) return RTCRead(&bee.rtc,_Seconds());
                    break;
        case 0x08:  if (bee.has & HAS_COLOUR) return bee.p08;
                    break;
        case 0x09:  if (!(bee.has & HAS_NEW_KEYS)) break;                           // The 256TC's speed is in the address.
                    nextUnit = (port & 0x300) ? 2 : 4;z80.stop = true;
                    break;
        case 0x0A:  if (bee.model == MODEL_16K || !(bee.has & HAS_ROM_PORTS)) break; // So is which half of NET.
                    bee.netBank = (port >> 8) & 1;_Map();
                    return bee.netBank;
        case 0x0C:  _ScanKeys(BEENow());return CRTCStatus(&bee.crtc,BEENow());
        case 0x0D:  _ScanKeys(BEENow());return CRTCRead(&bee.crtc,BEENow());
        case 0x18: case 0x19: case 0x1A: case 0x1B:
                    if (!(bee.has & HAS_NEW_KEYS)) break;
                    { const uint8_t key = KEYReadNew();_SetLines(false);return key; }
        case 0x1C: case 0x1D: case 0x1E: case 0x1F:
                    if (bee.has & (HAS_PREMIUM | HAS_BANKS)) return bee.p1C;
                    break;
    }
    if ((bee.has & HAS_DISKS) && p >= 0x44 && p < 0x50) {
        if (p < 0x48) return _DiskRead(p & 3);
        _RunDisk(BEENow());
        return (bee.fdc.interrupt || bee.fdc.request) ? 0xFF : 0x7F;
    }
    return 0xFF;
}

static void KEEPINRAM(_Out)(uint16_t port,uint8_t data) {
    const uint8_t p = _Decode(port);
    switch (p) {
        case 0x00: case 0x02:
            PIOWrite(&bee.pio,p >> 1,data);_CheckIRQ();return;
        case 0x01: case 0x03:
            PIOControl(&bee.pio,p >> 1,data);_CheckIRQ();return;
        case 0x04:  if (bee.has & HAS_CLOCK) RTCChoose(&bee.rtc,data);
                    return;
        case 0x06:  if (bee.has & HAS_CLOCK) RTCWrite(&bee.rtc,data,_Seconds());
                    return;
        case 0x08:  if (!(bee.has & HAS_COLOUR)) return;
                    bee.p08 = data & 0x4E;_MapVideo();return;
        case 0x0A:  if (bee.model == MODEL_16K || !(bee.has & HAS_ROM_PORTS)) return;
                    bee.p0A = data & (BEE_PAKS - 1);_Map();return;
        case 0x0B:  _ScanKeys(BEENow());
                    bee.p0B = data & 1;_MapVideo();return;
        case 0x0C:  CRTCChoose(&bee.crtc,data);return;
        case 0x0D:  CRTCWrite(&bee.crtc,data,BEENow());
                    if (bee.crtc.chosen == 12) _ChooseLetters();
                    return;
        case 0x1C: case 0x1D: case 0x1E: case 0x1F:
                    if (!(bee.has & (HAS_PREMIUM | HAS_BANKS))) return;
                    bee.p1C = ((bee.has & HAS_PREMIUM) && (data & P1C_PREMIUM)) ? data : data & (P1C_ATTRIBUTE | P1C_BASIC);
                    if (bee.has & HAS_ROM_PORTS) _Map(); else _MapVideo();
                    return;
    }
    if (!(bee.has & HAS_DISKS) || p < 0x44) return;
    if (p < 0x48) _DiskWrite(p & 3,data);
    else if (p < 0x50) {                                                            // Bits 0 and 1 the drive, 2 the side, 3 double density
        _RunDisk(BEENow());
        bee.fdc.drive = data & 3;bee.fdc.side = (data >> 2) & 1;bee.fdc.isSingle = (data & 8) == 0;
    } else if (p < 0x58 && (bee.has & HAS_BANKS) && bee.p50 != data) { bee.p50 = data;_Map(); }
}

// *******************************************************************************************
//
//                                          The Z80
//
// *******************************************************************************************

static inline uint8_t _Read(uint16_t a) { return readPage[a / PAGE][a % PAGE]; }
static inline void _Write(uint16_t a,uint8_t d) { uint8_t *p = writePage[a / PAGE];if (p != NULL) p[a % PAGE] = d; else _WriteCharacter(a,d); }
static uint8_t _Acknowledge(void) { const uint8_t vector = PIOAcknowledge(&bee.pio);_CheckIRQ();return vector; }

#define Z80_READ(a)         _Read(a)
#define Z80_FETCH(a)        _Read(a)
#define Z80_M1(a)           Z80_FETCH(a)
#define Z80_WRITE(a,d)      _Write(a,d)
#define Z80_IN(p)           _In(p)
#define Z80_OUT(p,d)        _Out(p,d)
#define Z80_NEXTREG(r,d)    ((void)(d))                                             // (There is none.)
#define Z80_RETN()          { }
#define Z80_RETI()          { PIOReturn(&bee.pio);_CheckIRQ(); }
#define Z80_IM()            { }
#define Z80_ACKNOWLEDGE()   _Acknowledge()
#define Z80_TRAPS           (0)
#define Z80_PAGES(p)        (readPage[p] - (p) * PAGE)
#define Z80_PAGE_SHIFT      (11)
#include "z80_execute.h"

#ifdef CPU_DEBUGGER
int Z80Execute(int cycles) { return DBGExecute(cycles); }

static void _DebugInfo(int line,char *buffer) {
    if (line == 0) sprintf(buffer,"08\t%02X\t0B\t%02X",bee.p08,bee.p0B);
    if (line == 1) sprintf(buffer,"1C\t%02X\t%s\t%02X",bee.p1C,(bee.has & HAS_BANKS) ? "50" : "0A",(bee.has & HAS_BANKS) ? bee.p50 : bee.p0A);
}
static void _DebugReset(void) { BEEPressReset(); }
static uint8_t _DebugPage(int page,uint16_t offset) { return bee.ram[page * 0x4000 + offset]; }
#endif

// *******************************************************************************************
//
//                                       Turning it on
//
// *******************************************************************************************

static uint8_t *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

bool BEEInitialise(void) {
    bee.ram = _Allocate(BEE_RAM);bee.rom = _Allocate(ROM_SPACE);bee.letters = _Allocate(BEE_PCG * 2);
    bee.pcg = _Allocate((1 + BEE_PCG_BANKS) * BEE_PCG);
    bee.screen = _Allocate(BEE_VIDEO * 3);
    nothing = _Allocate(PAGE);nowhere = _Allocate(PAGE);
    if (bee.ram == NULL || bee.rom == NULL || bee.letters == NULL || bee.pcg == NULL || bee.screen == NULL || nothing == NULL || nowhere == NULL) return false;
    bee.colour = bee.screen + BEE_VIDEO;bee.attribute = bee.colour + BEE_VIDEO;
    memset(nothing,0xFF,PAGE);
    bee.crtc.seen = KEYSeen;bee.crtc.step = KEY_ADDRESSES;
    bee.pio.sent = _Sent;
    #ifdef CPU_DEBUGGER
    DBGSetMachine(BEEPeek,_DebugInfo,_DebugReset);
    DBGSetPages(_DebugPage,BEE_RAM / 0x4000,0);
    #endif
    return VIDInitialise();
}

void BEESetModel(int model) { if (model >= 0 && model < BEE_MODELS) nextModel = model; }
int BEEGetModel(void) { return nextModel; }

/**
 * @brief      The ROM is at 0000 until something is written, so the Z80 starts in it. Its first instruction is a jump, so it is started
 *             where the ROM really is.
 */
void BEEPressReset(void) {
    bee.p08 = bee.p0A = bee.p0B = bee.p1C = bee.p50 = 0;
    bee.netBank = 0;
    nextUnit = unit = (bee.model == MODEL_16K) ? 6 : 4;
    CRTCReset(&bee.crtc);PIOReset(&bee.pio);RTCReset(&bee.rtc);
    AUDReset(BEENow());DSKReset();KEYReset();
    _ChooseLetters();
    _Map();
    Z80Reset();Z80SetIRQ(false);
    z80.pc = (bee.model == MODEL_64K) ? ROM_64K : ROM_AT;
}

void BEEReset(void) {
    DSKSave();BATSave();
    MODLoad(nextModel);
    BATLoad();
    memset(bee.ram,0,BEE_RAM);
    memset(bee.screen,0,BEE_VIDEO * 3);
    memset(bee.pcg,0,(1 + BEE_PCG_BANKS) * BEE_PCG);
    for (unsigned i = 0;i < sizeof(bee.version);i++) bee.version[i]++;
    BEEPressReset();
    CRTCNewFrame(&bee.crtc,base);
    VIDSetPalette();VIDRedraw();
}

void BEESetTurbo(bool on) { turbo = on;turboRate = 1; }
bool BEEGetTurbo(void) { return turbo; }

/**
 * @brief      After a frame : change turbo's speed for what is left of the time.
 *
 * @param[in]  taken  Microseconds that the frame took
 * @param[in]  most   What it can take
 */
void BEEAdjustTurbo(int taken,int most) {
    if (!turbo || taken <= 0) return;
    int better = turboRate * most / taken;
    if (better > turboRate + 1) better = turboRate + 1;                             // Slowly up, but straight down.
    turboRate = (better < 1) ? 1 : (better > TURBO_MOST) ? TURBO_MOST : better;
}

// *******************************************************************************************
//
//                                          A frame
//
// *******************************************************************************************

static int64_t KEEPINRAM(_NextEvent)(int64_t until) {
    if (FDCIsBusy(&bee.fdc)) {
        const int64_t next = FDCNext(&bee.fdc);
        if (next < _Microseconds(until)) until = _Units(next);
    }
    return (until <= base) ? base + 1 : until;
}

/**
 * @brief      Run the Z80 until a time. It can go a little past.
 */
static void KEEPINRAM(_RunTo)(int64_t until) {
    while (base < until) {
        const int64_t next = _NextEvent(until);
        rate = (turbo && !KEYIsTyping() && !TAPIsMoving()) ? turboRate : 1;         // (Tapes are timed by counting instructions.)
        const int ran = Z80Execute(((int)(next - base) * rate + unit - 1) / unit) * unit + rest;
        base += ran / rate;rest = ran % rate;
        z80.elapsed = 0;
        unit = nextUnit;
        if (FDCNext(&bee.fdc) <= _Microseconds(base)) _RunDisk(base);
        #ifdef CPU_DEBUGGER
        if (!COMAppRunning()) return;
        #endif
    }
}

/**
 * @brief      Run to the start of a line, with the sync on its way.
 */
static void KEEPINRAM(_RunToLine)(int line) {
    const int edges[2] = { bee.crtc.shape.syncStart,bee.crtc.shape.syncEnd };
    for (int i = 0;i < 2;i++) {
        if (isSync != (i == 1) || edges[i] > line || edges[i] > bee.crtc.shape.height) continue;
        _RunTo(CRTCLineTime(&bee.crtc,edges[i]));
        isSync = i == 0;_SetLines(false);
    }
    _RunTo(CRTCLineTime(&bee.crtc,line));
}

void KEEPINRAM(BEERunFrame)(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    const uint64_t before = z80.totalCycles;
    static int64_t end = 0;                                                         // Of the last one
    _ScanKeys(base);
    CRTCNewFrame(&bee.crtc,(end > base || base - end > 10000) ? base : end);
    const CRTCSHAPE *s = &bee.crtc.shape;
    frameCount++;
    bee.crtc.scanned = bee.crtc.frame;
    KEYUpdate();DSKUpdate();PRNUpdate();BATUpdate();TAPFrame();
    if (bee.has & HAS_CLOCK) RTCRun(&bee.rtc,_Microseconds(base),_Seconds());
    if (KEYHasNew()) _SetLines(false);
    for (int row = 0;row < s->rows;row++) {
        _RunToLine(row * s->lines);
        _ScanKeys(base);
        if (draw) VIDSendRow(row,frameCount);
    }
    _RunToLine(s->height);
    if (isSync) { isSync = false;_SetLines(false); }                                // (It was longer than what was left.)
    end = CRTCLineTime(&bee.crtc,s->height);
    AUDAdvance(base);
    BEEGetStatistics()->cycles += z80.totalCycles - before;
}
