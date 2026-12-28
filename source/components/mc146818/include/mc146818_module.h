// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc146818_module.h
//      Purpose :   MC146818 : a clock, with 50 bytes of memory that a battery keeps.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#define RTC_REGISTERS   (64)
#define RTC_KEPT        (14)                                                        // The first of the memory

typedef struct {
    uint8_t reg[RTC_REGISTERS],chosen;
    int64_t second;                                                                 // The last that was made known
    int64_t offset;                                                                 // Seconds to add to the time given, once it has been set
    int64_t tick;                                                                   // When the periodic interrupt is next, microseconds
} RTC;

void RTCReset(RTC *r);
void RTCChoose(RTC *r,uint8_t reg);
uint8_t RTCRead(RTC *r,int64_t seconds);                                            // seconds : since 1970, local time
void RTCWrite(RTC *r,uint8_t data,int64_t seconds);
bool RTCRun(RTC *r,int64_t us,int64_t seconds);                                     // us : a time that only goes up. Is it interrupting ?
