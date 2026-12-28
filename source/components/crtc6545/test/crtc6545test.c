// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crtc6545test.c
//      Purpose :   Tests the picture's shape, the light pen, and sharing its memory.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <string.h>
#include "crtc6545_module.h"

static int failed = 0;
static void _Check(const char *what,bool ok) { printf("%-72s %s\n",what,ok ? "ok" : "WRONG");if (!ok) failed++; }

static CRTC c;
static int key = -1;
static bool _Seen(uint16_t address) { return key >= 0 && ((address >> 4) & 63) == key; }
static void _Set(int reg,int data,int64_t now) { CRTCChoose(&c,reg);CRTCWrite(&c,data,now); }
static int _Get(int reg,int64_t now) { CRTCChoose(&c,reg);return CRTCRead(&c,now); }

int main(void) {
    static const uint8_t usual[16] = { 0x6B,0x40,0x51,0x37,0x12,9,0x10,0x11,0x48,0x0F,0x6F,0x0F,0,0,3,0xC2 }; // What BASIC gives it
    const int line = 108 * CRTC_CHARACTER;
    c.seen = _Seen;c.step = 16;
    CRTCReset(&c);
    for (int i = 0;i < 16;i++) _Set(i,usual[i],0);
    CRTCNewFrame(&c,1000);c.scanned = 1000;
    _Check("64 x 16 characters of 16 lines",c.shape.columns == 64 && c.shape.rows == 16 && c.shape.lines == 16);
    _Check("313 lines of 108 characters",c.shape.width == 108 && c.shape.height == 313);
    _Check("The sync is at row 17",c.shape.syncStart == 17 * 16);
    _Check("A line's time",CRTCLineTime(&c,2) == 1000 + 2 * line);
    _Check("Blank after the last row, and not before",(CRTCStatus(&c,1000 + 255 * line) & CRTC_BLANK) == 0 && (CRTCStatus(&c,1000 + 256 * line) & CRTC_BLANK));
    int first,last;
    _Check("The cursor is in row 15, column 2",CRTCCursor(&c,15,0,&first,&last) == 2 && first == 15 && last == 15 && CRTCCursor(&c,14,0,&first,&last) == -1);

    key = 9;                                                                        // Addresses 090 to 09F : row 2, column 16
    const int64_t before = 1000 + 32 * line + 15 * CRTC_CHARACTER,after = before + 2 * CRTC_CHARACTER;
    CRTCScan(&c,before,true);_Check("The beam hasn't come to the key",(CRTCStatus(&c,before) & CRTC_PEN) == 0);
    CRTCScan(&c,after,true);_Check("Now it has",(CRTCStatus(&c,after) & CRTC_PEN) != 0);
    _Check("Its address",_Get(17,after) == 0x90 && _Get(16,after) == 0);
    _Check("Reading that forgets it",(CRTCStatus(&c,after) & CRTC_PEN) == 0);
    CRTCScan(&c,after + line,false);_Check("Nothing is seen when it isn't looking",(CRTCStatus(&c,after + line) & CRTC_PEN) == 0);
    CRTCScan(&c,1000 + 300 * line,true);_Check("The rest of the frame has it again",_Get(16,0) == 0 && _Get(17,0) == 0x90);

    int64_t now = 1000 + 10 * line;                                                 // Asking about one key, from the CPU
    _Set(18,0,now);_Set(19,0x90,now);_Get(31,now);
    _Check("An update waits for the end of the line",(CRTCStatus(&c,now + 60 * CRTC_CHARACTER) & CRTC_READY) == 0);
    now += 70 * CRTC_CHARACTER;
    _Check("Then it is done, and the key is seen",(CRTCStatus(&c,now) & (CRTC_READY | CRTC_PEN)) == (CRTC_READY | CRTC_PEN));
    _Get(16,now);_Set(18,0,now);_Set(19,0xA0,now);_Get(31,now);
    _Check("Another key isn't down",(CRTCStatus(&c,now + 2 * line) & (CRTC_READY | CRTC_PEN)) == CRTC_READY);
    CRTCReset(&c);CRTCNewFrame(&c,0);
    _Check("With nothing set, a frame still has a sensible length",c.shape.height == 312 && c.shape.width == 108);
    printf("%d wrong\n",failed);
    return failed != 0;
}
