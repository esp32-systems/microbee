// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crtc6545_module.h
//      Purpose :   SY6545 : the picture's timing, the cursor, and the light pen.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

#define CRTC_CHARACTER  (8)                                                         // A character is this many of time's units : its dots

typedef struct {                                                                    // What the registers made of the frame, when it began
    int columns,rows,lines;                                                         // Characters shown, and lines in each
    int width,height;                                                               // Of all of it : characters, and lines
    int start;                                                                      // The address of the first character
    int syncStart,syncEnd;                                                          // The vertical sync's lines
} CRTCSHAPE;

typedef struct {
    uint8_t reg[32],chosen;
    CRTCSHAPE shape;
    int64_t frame;                                                                  // When it began
    uint16_t pen;                                                                   // The light pen's address
    bool isPen;                                                                     // and there is one that hasn't been read
    int64_t scanned;                                                                // The light pen has been looked at until then
    int64_t update;                                                                 // When the update address goes out, or -1
    bool (*seen)(uint16_t address);                                                 // Is there something for the light pen there ?
    int step;                                                                       // How many addresses go by for each such thing
} CRTC;

enum { CRTC_BLANK = 0x20,CRTC_PEN = 0x40,CRTC_READY = 0x80 };                       // The status

void CRTCReset(CRTC *c);
uint8_t CRTCStatus(CRTC *c,int64_t now);
uint8_t CRTCRead(CRTC *c,int64_t now);
void CRTCChoose(CRTC *c,uint8_t reg);
void CRTCWrite(CRTC *c,uint8_t data,int64_t now);
void CRTCNewFrame(CRTC *c,int64_t now);                                             // Look at the registers
void CRTCScan(CRTC *c,int64_t now,bool isOn);                                       // The addresses since the last time go past the light pen, or don't
int64_t CRTCLineTime(const CRTC *c,int line);                                       // When a line of this frame begins
int CRTCCursor(const CRTC *c,int row,int frames,int *first,int *last);              // Its column in this row, or -1, and its lines
