// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_tape.c
//      Purpose :   The tape : .tap files, played and recorded
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A .tap file is 14 bytes that say so, then the bytes that are on the tape. They are turned into the waves that the ROM listens to,
//      so its own code reads them, and any program's.
//
//          A bit       At 300 baud 8 waves of 2400Hz for 1, or 4 of 1200Hz for 0. At 1200 baud a quarter as many
//          A byte      A 0, the byte from its lowest bit up, and two 1s
//          A program   Zeros, a 1, then 16 bytes and their checksum : its name (6), type, length (2), where it goes (2), where it starts (2),
//                      speed, whether it starts, and a spare. Up to there it is all at 300. Then 256 bytes at a time, each with a
//                      checksum, at 1200 if the speed isn't 0
//
//      There is nothing that starts and stops a tape : somebody would have pressed the recorder's keys. Here it moves while a program is
//      reading port B over and over, and waits when it isn't, so it is always ready.
//
//      Recording is always at the end of the tape, so nothing is ever lost. The lengths of the waves say what the bits are. It is
//      saved a second after it stops.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "microbee_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define ID              "TAP_DGOS_MBEE"
#define ID_SIZE         (14)                                                        // With a 0
#define MOST_DATA       (1024 * 1024)
#define HEADER          (17)                                                        // With its checksum
#define H_TYPE          (6)
#define H_LENGTH        (7)
#define H_SPEED         (13)
#define BLOCK           (256)
#define BYTE_BITS       (11)                                                        // 0, eight, 1 1
#define QUIET_FRAMES    (50)                                                        // After recording

typedef struct {                                                                    // Where in a program a byte is
    enum { LEADER,IN_HEADER,IN_DATA } where;
    int count,left,block;                                                           // Bytes of the header ; of the data ; of its block
    bool isFast;                                                                    // The next is at 1200 baud
    uint8_t header[HEADER];
} PLACE;

static uint8_t *tape = NULL;
static int size = 0,at = 0,room = 0;
static char where[FS_MAXFILENAMESIZE+1] = "";
static PLACE place;                                                                 // Of the byte that is being played

static int64_t played = 0;                                                          // Into this byte
static int64_t lastRead = 0;
static int reads = 0;                                                               // One soon after another
static int movedFrames = 0;                                                         // Until it isn't thought to be moving

static PLACE recording;                                                             // Of the one that is being recorded
static int64_t edge = 0;                                                            // The last
static bool wasLevel = false;
static int bits = -1,shorts = 0,longs = 0;                                          // -1 : waiting for a byte to start
static uint32_t byte = 0;
static int recordedFrom = 0,quiet = 0;
static bool isChanged = false;

static inline int _Microseconds(int us) { return (int)((int64_t)us * (BEEClock() / 1000) / 1000); }

// *******************************************************************************************
//
//                                        What is on it
//
// *******************************************************************************************

/**
 * @brief      A byte has gone past : what is the next one ?
 */
static void _Next(PLACE *p,uint8_t data) {
    switch (p->where) {
        case LEADER:
            if (data == 1) { p->where = IN_HEADER;p->count = 0; }
            break;
        case IN_HEADER:
            p->header[p->count++] = data;
            if (p->count < HEADER) break;
            p->left = p->header[H_LENGTH] | (p->header[H_LENGTH + 1] << 8);
            p->block = 0;p->isFast = p->header[H_SPEED] != 0 && p->left != 0;
            p->where = (p->left == 0) ? LEADER : IN_DATA;
            break;
        case IN_DATA:
            if (p->left > 0 && p->block < BLOCK) { p->left--;p->block++;break; }
            p->block = 0;                                                           // That was a checksum.
            if (p->left == 0) { p->where = LEADER;p->isFast = false; }
            break;
    }
}

static void _Clear(void) {
    at = 0;played = 0;reads = 0;movedFrames = 0;
    bits = -1;shorts = longs = 0;isChanged = false;
    memset(&place,0,sizeof(place));memset(&recording,0,sizeof(recording));
}

static bool _MakeRoom(int wanted) {
    if (wanted <= room) return true;
    if (wanted > MOST_DATA) return false;
    const int more = wanted + 32768;
    #ifdef RUNTIME
    uint8_t *new = realloc(tape,more);
    #else
    uint8_t *new = heap_caps_realloc(tape,more,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
    if (new == NULL) return false;
    tape = new;room = more;
    return true;
}

bool TAPInsertData(const char *name,const uint8_t *data,int length) {
    if (length < ID_SIZE || memcmp(data,ID,ID_SIZE) != 0) return false;
    TAPSave();
    if (!_MakeRoom(length)) return false;
    size = length - ID_SIZE;memcpy(tape,data + ID_SIZE,size);
    snprintf(where,sizeof(where),"%s",name);
    _Clear();
    return true;
}

bool TAPInsert(const char *name) {
    if (name[0] == '\0') { TAPSave();where[0] = '\0';size = 0;_Clear();return true; }
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    const int length = (h < 0) ? 0 : FSSize(h);
    uint8_t *data = (length >= ID_SIZE && length <= MOST_DATA) ? malloc(length) : NULL;
    const bool ok = data != NULL && FSRead(h,data,length) == length && TAPInsertData(name,data,length);
    if (h >= 0) FSClose(h);
    free(data);
    return ok;
}

bool TAPCreate(const char *name) {
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_CREATE | FSMODE_WRITE) : -1;
    bool ok = h >= 0 && FSWrite(h,(void *)ID,ID_SIZE) == ID_SIZE;
    if (h >= 0) ok = FSClose(h) >= 0 && ok;
    return ok;
}

const char *TAPWhere(void) { return where; }
void TAPRewind(void) { TAPSave();_Clear(); }
int TAPPercent(void) { return (size == 0) ? 0 : (int)((int64_t)at * 100 / size); }

char TAPLook(char *name) {
    PLACE p = place;
    for (int i = at;i < size;i++) {
        const bool wasHeader = p.where == IN_HEADER;
        _Next(&p,tape[i]);
        if (!wasHeader || p.where == IN_HEADER) continue;
        memcpy(name,p.header,H_TYPE);name[H_TYPE] = '\0';
        return p.header[H_TYPE];
    }
    name[0] = '\0';
    return 0;
}

// *******************************************************************************************
//
//                                          Playing
//
// *******************************************************************************************

#define SOON            (1000)                                                      // Microseconds : the next read is part of a loop
#define WAIT            (20000)                                                     // and by now it isn't
#define ENOUGH          (100)                                                       // Reads, for it to be one that waits for a tape

/**
 * @brief      Go on by a time, and say what the wave is now.
 */
static bool KEEPINRAM(_Play)(int64_t time) {
    played += time;
    while (at < size) {
        const int bit = BEEClock() / (place.isFast ? 1200 : 300),all = bit * BYTE_BITS;
        if (played < all) {
            const int n = (int)played / bit,into = (int)played % bit;
            const bool isOne = (n == 0) ? false : (n > 8) ? true : (tape[at] >> (n - 1)) & 1;
            const int half = BEEClock() / (isOne ? 4800 : 2400);
            return ((into / half) & 1) == 0;
        }
        played -= all;
        _Next(&place,tape[at++]);
    }
    played = 0;
    return false;
}

bool KEEPINRAM(TAPRead)(int64_t now) {
    const int64_t gap = now - lastRead;
    lastRead = now;
    if (at >= size) return false;
    if (gap >= _Microseconds(WAIT) || (reads < ENOUGH && gap >= _Microseconds(SOON))) { reads = 0;return false; }
    if (reads < ENOUGH) { reads++;return false; }
    movedFrames = 3;
    return _Play(gap);
}

bool TAPIsMoving(void) { return movedFrames > 0; }

// *******************************************************************************************
//
//                                         Recording
//
// *******************************************************************************************

static void _Record(uint8_t data) {
    if (!isChanged && data != 0) return;                                            // A leader starts with zeros.
    if (!isChanged) {
        if (recording.where == LEADER) memset(&recording,0,sizeof(recording));
        recordedFrom = size;isChanged = true;
    }
    if (_MakeRoom(size + 1)) tape[size++] = data;
    _Next(&recording,data);
}

static void _Bit(int bit) {
    if (bits < 0) { if (bit == 0) { bits = 0;byte = 0; } return; }
    if (bits < 8) byte |= bit << bits;
    if (++bits < 9) return;
    bits = -1;                                                                      // (The second 1 is only more of a gap.)
    _Record(byte);
}

/**
 * @brief      Port B's output has been written. Each half of a wave is long or short, and enough of the same kind are a bit.
 *             The first half after a pause can't be told from it, so what is left at the end of some of the same kind may be a bit too.
 */
void KEEPINRAM(TAPWrite)(bool level,int64_t now) {
    if (level == wasLevel) return;
    wasLevel = level;
    const int64_t half = now - edge;
    edge = now;
    if (where[0] == '\0') return;
    quiet = 0;
    if (half > _Microseconds(700)) { shorts = longs = 0;bits = -1;return; }
    const int waves = recording.isFast ? 1 : 4;                                     // of 1200Hz
    if (half > _Microseconds(312)) { if (shorts >= waves * 2) _Bit(1);shorts = 0;if (++longs == waves * 2) { longs = 0;_Bit(0); } }
    else { if (longs >= waves) _Bit(0);longs = 0;if (++shorts == waves * 4) { shorts = 0;_Bit(1); } }
}

void TAPSave(void) {
    if (!isChanged) return;
    isChanged = false;bits = -1;shorts = longs = 0;
    const int32_t h = STGIsAvailable() ? FSOpenMode(where,FSMODE_WRITE | FSMODE_APPEND) : -1;
    if (h < 0 || FSWrite(h,tape + recordedFrom,size - recordedFrom) != size - recordedFrom) LOG("The tape can't be written");
    if (h >= 0) FSClose(h);
}

void TAPFrame(void) {
    if (movedFrames > 0) movedFrames--;
    if (isChanged && ++quiet >= QUIET_FRAMES) TAPSave();
}
