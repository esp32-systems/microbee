// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_battery.c
//      Purpose :   What the clock's battery keeps
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The clock chip has 50 bytes of memory, for how the machine has been set up. They are kept in a file for each model, with how far
//      the MicroBee's clock is from the real one, if a program has set it. It is saved when they have stayed the same for a second.
//

#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "microbee_module.h"

#define QUIET_FRAMES    (50)
#define REG_A           (10)                                                        // This and the next are kept as well
#define SIZE            (8 + 2 + RTC_REGISTERS - RTC_KEPT)
#ifdef RUNTIME
#define DIRECTORY       ""
#else
#define DIRECTORY       "/software/microbee"
#endif

static uint8_t saved[SIZE],last[SIZE];
static int quiet = 0;

static char *_Name(void) {
    static char name[40];
    snprintf(name,sizeof(name),DIRECTORY "/clock-%s.rtc",MODOption(bee.model));
    return name;
}

static void _Get(uint8_t *to) {
    for (int i = 0;i < 8;i++) to[i] = bee.rtc.offset >> (i * 8);
    memcpy(to + 8,bee.rtc.reg + REG_A,2);
    memcpy(to + 10,bee.rtc.reg + RTC_KEPT,RTC_REGISTERS - RTC_KEPT);
}

void BATLoad(void) {
    uint8_t data[SIZE];
    memset(&bee.rtc,0,sizeof(bee.rtc));
    RTCReset(&bee.rtc);
    const int32_t h = ((bee.has & HAS_CLOCK) && STGIsAvailable()) ? FSOpenMode(_Name(),FSMODE_READ) : -1;
    if (h >= 0 && FSRead(h,data,SIZE) == SIZE) {
        uint64_t offset = 0;
        for (int i = 0;i < 8;i++) offset |= (uint64_t)data[i] << (i * 8);
        bee.rtc.offset = offset;
        memcpy(bee.rtc.reg + REG_A,data + 8,2);
        memcpy(bee.rtc.reg + RTC_KEPT,data + 10,RTC_REGISTERS - RTC_KEPT);
        RTCReset(&bee.rtc);
    }
    if (h >= 0) FSClose(h);
    _Get(saved);_Get(last);
}

void BATSave(void) {
    _Get(last);
    if (!(bee.has & HAS_CLOCK) || memcmp(last,saved,SIZE) == 0 || !STGIsAvailable()) return;
    const int32_t h = FSOpenMode(_Name(),FSMODE_CREATE | FSMODE_WRITE);
    if (h < 0 || FSWrite(h,last,SIZE) != SIZE) LOG("The clock's memory can't be saved");
    if (h >= 0) FSClose(h);
    memcpy(saved,last,SIZE);
}

void BATUpdate(void) {
    uint8_t now[SIZE];
    if (!(bee.has & HAS_CLOCK)) return;
    _Get(now);
    if (memcmp(now,last,SIZE) != 0) { memcpy(last,now,SIZE);quiet = 0; }
    else if (++quiet == QUIET_FRAMES) BATSave();
}
