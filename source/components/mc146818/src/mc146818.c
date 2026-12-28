// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc146818.c
//      Purpose :   MC146818 : a clock, with 50 bytes of memory that a battery keeps.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It is told what the time is, whenever it is used. Setting it keeps only the difference.
//
//      Registers 0 to 9 are the time and the alarm, in binary or as pairs of digits (register 11, bit 2), with 12 or 24 hours (bit 1).
//      10 has the rate of the periodic interrupt, 11 which interrupts there can be, 12 which there have been (reading it ends them),
//      and 13 that the battery is good.
//

#include <string.h>
#include "common_module.h"
#include "mc146818_module.h"

enum { SECOND,MINUTE = 2,HOUR = 4,WEEKDAY = 6,DAY,MONTH,YEAR,REG_A,REG_B,REG_C,REG_D };
enum { B_SET = 0x80,B_PERIODIC = 0x40,B_ALARM = 0x20,B_UPDATE = 0x10,B_BINARY = 4,B_24 = 2 };
enum { C_ANY = 0x80,C_PERIODIC = 0x40,C_ALARM = 0x20,C_UPDATE = 0x10 };

#define DAY_SECONDS     (86400)

/**
 * @brief      The first time (when register D is still 0) it has 24 hours, as a machine that has been used would.
 */
void RTCReset(RTC *r) {
    if (r->reg[REG_D] == 0 && r->reg[REG_B] == 0) r->reg[REG_B] = B_24;
    r->reg[REG_B] &= ~(B_PERIODIC | B_ALARM | B_UPDATE);
    r->reg[REG_C] = 0;r->reg[REG_D] = 0x80;
}
void RTCChoose(RTC *r,uint8_t reg) { r->chosen = reg % RTC_REGISTERS; }

static int64_t _DaysTo(int year,int month,int day) {                                // From 1970
    static const int before[12] = { 0,31,59,90,120,151,181,212,243,273,304,334 };
    const int y = year - 1;
    return (year - 1970) * 365LL + (y / 4 - 1969 / 4) - (y / 100 - 1969 / 100) + (y / 400 - 1969 / 400)
           + before[(month + 11) % 12] + ((month > 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 1 : 0) + day - 1;
}

static uint8_t _Out(const RTC *r,int n) { return (r->reg[REG_B] & B_BINARY) ? n : (n / 10) << 4 | (n % 10); }
static int _In(const RTC *r,uint8_t n) { return (r->reg[REG_B] & B_BINARY) ? n : (n >> 4) * 10 + (n & 15); }

static void _Show(RTC *r,int64_t t) {                                               // Put the time in the registers
    const int64_t days = t / DAY_SECONDS;
    const int s = (int)(t % DAY_SECONDS),hour = s / 3600;
    int year = 1970,month = 1;
    while (_DaysTo(year + 1,1,1) <= days) year++;
    while (month < 12 && _DaysTo(year,month + 1,1) <= days) month++;
    r->reg[SECOND] = _Out(r,s % 60);r->reg[MINUTE] = _Out(r,s / 60 % 60);
    if (r->reg[REG_B] & B_24) r->reg[HOUR] = _Out(r,hour);
    else r->reg[HOUR] = _Out(r,(hour % 12 == 0) ? 12 : hour % 12) | ((hour >= 12) ? 0x80 : 0);
    r->reg[WEEKDAY] = (days + 4) % 7 + 1;                                           // (The first day of 1970 was a Thursday.)
    r->reg[DAY] = _Out(r,(int)(days - _DaysTo(year,month,1)) + 1);
    r->reg[MONTH] = _Out(r,month);r->reg[YEAR] = _Out(r,year % 100);
}

static void _Set(RTC *r,int64_t seconds) {                                          // and take it from them
    const int year = _In(r,r->reg[YEAR]);
    int hour = _In(r,r->reg[HOUR] & 0x7F);
    if (!(r->reg[REG_B] & B_24)) hour = hour % 12 + ((r->reg[HOUR] & 0x80) ? 12 : 0);
    const int64_t days = _DaysTo(year + ((year < 70) ? 2000 : 1900),_In(r,r->reg[MONTH]),_In(r,r->reg[DAY]));
    r->offset = days * DAY_SECONDS + hour * 3600 + _In(r,r->reg[MINUTE]) * 60 + _In(r,r->reg[SECOND]) - seconds;
}

uint8_t RTCRead(RTC *r,int64_t seconds) {
    if (r->chosen <= YEAR && !(r->reg[REG_B] & B_SET)) _Show(r,seconds + r->offset);
    const uint8_t d = r->reg[r->chosen];
    if (r->chosen == REG_C) r->reg[REG_C] = 0;
    return d;
}

void RTCWrite(RTC *r,uint8_t data,int64_t seconds) {
    if (r->chosen == REG_C || r->chosen == REG_D) return;
    if (r->chosen <= YEAR && !(r->reg[REG_B] & B_SET)) _Show(r,seconds + r->offset);
    const bool wasSet = (r->reg[REG_B] & B_SET) != 0;
    if (r->chosen == REG_B && (data & B_SET) && !wasSet) _Show(r,seconds + r->offset);
    r->reg[r->chosen] = (r->chosen == REG_A) ? data & 0x7F : data;
    const bool isTime = r->chosen <= YEAR && r->chosen != 1 && r->chosen != 3 && r->chosen != 5;
    if ((isTime && !wasSet) || (r->chosen == REG_B && wasSet && !(data & B_SET))) _Set(r,seconds);
}

bool RTCRun(RTC *r,int64_t us,int64_t seconds) {
    const int rate = r->reg[REG_A] & 15;
    if (rate != 0) {
        const int64_t period = 1000000LL * (1 << ((rate < 3) ? rate + 6 : rate - 1)) / 32768;
        if (us >= r->tick) { r->reg[REG_C] |= C_PERIODIC;r->tick = (r->tick + period > us) ? r->tick + period : us + period; }
    }
    if (seconds != r->second) { r->second = seconds;r->reg[REG_C] |= C_UPDATE; }
    if (r->reg[REG_B] & r->reg[REG_C] & (C_PERIODIC | C_ALARM | C_UPDATE)) r->reg[REG_C] |= C_ANY;
    return (r->reg[REG_C] & C_ANY) != 0;
}
