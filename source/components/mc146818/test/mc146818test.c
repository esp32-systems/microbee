// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc146818test.c
//      Purpose :   Tests the time, setting it, and its memory.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <string.h>
#include "mc146818_module.h"

static int failed = 0;
static void _Check(const char *what,bool ok) { printf("%-72s %s\n",what,ok ? "ok" : "WRONG");if (!ok) failed++; }

static RTC r;
static int64_t now = 1798480800 + 3723;                                             // 28th December 2026, 19:02:03, a Monday
static int _Get(int reg) { RTCChoose(&r,reg);return RTCRead(&r,now); }
static void _Set(int reg,int data) { RTCChoose(&r,reg);RTCWrite(&r,data,now); }

int main(void) {
    RTCReset(&r);
    _Check("The time, in 24 hours",_Get(4) == 0x19 && _Get(2) == 0x02 && _Get(0) == 0x03);
    _Check("The date",_Get(7) == 0x28 && _Get(8) == 0x12 && _Get(9) == 0x26 && _Get(6) == 2);
    _Set(11,0);_Check("In 12 hours, with a bit for the afternoon",_Get(4) == 0x87);
    _Set(11,6);_Check("In binary",_Get(4) == 19 && _Get(7) == 28);
    _Check("It has a battery",_Get(13) == 0x80);
    _Set(20,0x5A);_Check("Its memory",_Get(20) == 0x5A);
    _Set(11,0x82);
    _Set(0,0x59);_Set(2,0x59);_Set(4,0x23);_Set(7,0x28);_Set(8,2);_Set(9,0x88);    // 28th February 1988, a leap year
    now += 100;_Check("It stops while it is set",_Get(0) == 0x59);
    _Set(11,0x02);now++;
    _Check("A second later is the 29th",_Get(0) == 0 && _Get(4) == 0 && _Get(7) == 0x29 && _Get(8) == 2 && _Get(9) == 0x88);
    now += 86400;_Check("A day later is the 1st of March",_Get(7) == 1 && _Get(8) == 3);
    RTCReset(&r);_Check("A reset keeps the time and the memory",_Get(8) == 3 && _Get(20) == 0x5A);
    RTCRun(&r,0,now);_Get(12);
    _Set(11,0x12);_Check("Each second interrupts, if it is asked to",!RTCRun(&r,10,now) && RTCRun(&r,20,now + 1));
    _Check("until its flags are read",(_Get(12) & 0x90) == 0x90 && !RTCRun(&r,30,now + 1));
    printf("%d wrong\n",failed);
    return failed != 0;
}
