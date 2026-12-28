// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   MicroBee emulator
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Options, on the PC :
//
//          -load <file>        A disk, a tape or a program (from the PC, not the storage), and start it
//          -0 -1 -2 -3 <path>  A disk on the storage, in that drive. 0 is A:
//          -tape <path>        A tape on the storage
//          -model <name>       16k, 32k, pc85, pc85b, ppc85, 64k, 128k, 128p or 256tc
//          -monitor <name>     colour, green, amber or white
//          -date <seconds>     What the clock says, in seconds since 1970, when it starts
//          -real               Disks and tapes take as long as they did
//          -turbo              The Z80 as fast as it will go
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save the RAM when it closes
//          -text <file>        Save the characters on the screen when it closes
//          -samples <file>     Save the sound : 16 bits, two channels, 48000Hz
//          -debug              Start stopped, in the debugger (Scroll Lock)
//          -type <text>        Type this once it has started. \n is RETURN, and \p waits for a second
//          -typeat <n>         Not until after this many frames
//

#include "microbee.h"
#include "microbee_module.h"
#include "control_module.h"
#include "network_module.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#define FLAT_OUT_US     (14000)
#define REPORT_FRAMES   (500)
#define MOST_LOADED     (4 * 1024 * 1024)

static int speed = -1;
static bool isModelAsked = false;                                                   // With -model
static FILE *samples = NULL;                                                        // -samples
static uint32_t framesWanted = 0;
static const char *pictureFile = NULL,*dumpFile = NULL,*textFile = NULL;
static const char *typeText = NULL,*loadFile = NULL;

static int _Find(const char *value,int count,const char *(*name)(int n)) {           // Which of these it is
    for (int n = 0;n < count;n++) if (strcasecmp(value,name(n)) == 0) return n;
    LOG("There is no %s",value);
    return -1;
}

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (strcmp(option,"-turbo") == 0) BEESetTurbo(true);
        if (strcmp(option,"-real") == 0) BEESetFastLoad(false);
        if (value == NULL) continue;
        if (strcmp(option,"-model") == 0) { BEESetModel(_Find(value,BEE_MODELS,MODOption));isModelAsked = true; }
        if (strcmp(option,"-monitor") == 0) VIDSetMonitor(_Find(value,VID_MONITORS,VIDMonitorName));
        if (strcmp(option,"-date") == 0) BEESetDate(atoll(value));
        if (strcmp(option,"-typeat") == 0) INPTypeAt(atoi(value));
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-text") == 0) textFile = value;
        if (strcmp(option,"-type") == 0) typeText = value;
        if (strcmp(option,"-load") == 0) loadFile = value;
        if (strcmp(option,"-tape") == 0 && !TAPInsert(value)) LOG("%s can't be used as a tape",value);
        if (option[0] == '-' && option[1] >= '0' && option[1] <= '3' && option[2] == '\0' && !DSKInsert(option[1] - '0',value)) LOG("%s can't be used as a disk",value);
        if (strcmp(option,"-samples") == 0) samples = fopen(value,"wb");
    }
}

/**
 * @brief      -load : a disk, a tape or a program, from the PC.
 */
static bool _Load(void) {
    FILE *f = fopen(loadFile,"rb");
    uint8_t *data = (f == NULL) ? NULL : malloc(MOST_LOADED);
    const int size = (data == NULL) ? 0 : (int)fread(data,1,MOST_LOADED,f);
    if (f != NULL) fclose(f);
    const char *name = strrchr(loadFile,'/');
    char where[FS_MAXFILENAMESIZE+1];
    snprintf(where,sizeof(where),"/%s",(name == NULL) ? loadFile : name + 1);
    const bool ok = size != 0 && INPStart(where,data,size);
    free(data);
    if (!ok) LOG("%s can't be loaded",loadFile);
    return ok;
}

static bool _SavePicture(void) {
    FILE *f = fopen(pictureFile,"wb");
    if (f == NULL) { LOG("Can't write %s",pictureFile);return false; }
    VIDRedraw();BEERunFrame(true);
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    fwrite(bee.ram,1,bee.ramSize,f);
    return fclose(f) == 0;
}

/**
 * @brief      -text : a line for each row.
 */
static bool _SaveText(void) {
    FILE *f = fopen(textFile,"wb");
    char text[VID_COLUMNS + 1];
    if (f == NULL) { LOG("Can't write %s",textFile);return false; }
    for (int row = 0;row < bee.crtc.shape.rows;row++) { VIDText(row,text);fprintf(f,"%s\n",text); }
    return fclose(f) == 0;
}

/**
 * @brief      Only the ROMs of the model that is chosen have to be there. Without them use another, unless this one was asked for.
 *             If there are none, wait for them.
 */
static bool _CheckROMs(void) {
    if (MODMissingROM(BEEGetModel())[0] == '\0') return true;
    for (int i = 0;i < BEE_MODELS && !isModelAsked;i++) if (MODMissingROM(i)[0] == '\0') { BEESetModel(i);return true; }
    MODRequire(BEEGetModel());
    CTLSetWaiting(true);
    if (!ROMLoad("microbee",beeROMs,CTLUpdate)) return false;
    CTLSetWaiting(false);
    return true;
}

/**
 * @brief      -samples : a frame's.
 */
static void _SaveSamples(void) {
    static int16_t buffer[2 * 4000];
    static uint32_t part = 0;
    part += (uint32_t)SNDGetSampleFrequency() * (BEEFrameTime() / 8);
    const int count = part / 125000;
    part %= 125000;
    AUDFill(buffer,count);
    fwrite(buffer,4,count,samples);
}

int MAINPROGRAM(void) {
    STGInitialise();
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    NETInitialise();
    if (!BEEInitialise()) { LOG("Not enough memory");return 1; }
    if (!ROMLoad("microbee",beeROMs,CTLUpdate)) return 1;
    const bool hasSound = AUDInitialise(SNDGetSampleFrequency());
    INPInitialise();
    #ifdef CPU_DEBUGGER
    DBGSetIdle(CTLUpdate);
    #endif
    SETSetVolume(SETGetVolume());
    SETLoad();
    _Options();
    if (hasSound && samples == NULL) SNDSetSource(AUDFill);
    if (!_CheckROMs()) return 1;
    INPRestart();
    if (loadFile != NULL && !_Load()) return 1;
    if (typeText != NULL) INPTypeWhenReady(typeText);
    if (speed >= 0) BEESetSpeed(speed);
    LOG("MicroBee started");
    BEESTATISTICS *s = BEEGetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (BEEUpdate()) {
            INPFrame();
            if (samples != NULL) _SaveSamples();
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (s->frames % REPORT_FRAMES == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of %d drawn, %dus out of step",
                    (int)((s->busy - last.busy) * 100 / ((uint64_t)REPORT_FRAMES * BEEFrameTime())),
                    (int)(s->drawn - last.drawn),REPORT_FRAMES,s->outOfStep);
                last = *s;
            }
            if (enough || !BEEIsFlatOut() || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    TAPSave();DSKSave();PRNSave();BATSave();
    if (samples != NULL) fclose(samples);
    if (pictureFile != NULL && !_SavePicture()) return 1;
    if (textFile != NULL && !_SaveText()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
