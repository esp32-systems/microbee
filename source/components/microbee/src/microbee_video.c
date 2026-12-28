// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_video.c
//      Purpose :   Drawing : characters that a program can change, in colour
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine queues each row of characters, as the beam comes to it, as dots and two colours for each character. A task on core 1
//      draws it, and the PC does it at once. A row the same as it was in the last frame isn't sent : a checksum says, of its codes,
//      colours and attributes, the cursor, and a number for each character that goes up when its shape is changed. (The queue is from
//      sam-coupe's sam_video.c.)
//
//      The picture is what the 6545 says, usually 64 x 16 characters of 16 lines, or 80 x 24 of 11. A dot is 2 pixels wide, and the
//      lines are spread over the display : at most 2.75 pixels each, so 256 are 704.
//
//      A code from 0 to 127 is a letter, from the ROM, and from 128 one that the program has made. On a Premium the attributes say which
//      of 16 banks those are in, and can turn it over, or flash it.
//
//      Colours : the first models have 32 for the ink, from a PROM, and 64 for the paper, three bits of which are for the whole screen
//      (port 08). A Premium has 16 for each.
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "microbee_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define ROWS            (64)
#define DOT             (2 * DSP_BYTES_PER_PIXEL)                                   // Bytes
#define CELL            (8 * DOT)
#define TALLEST         (704)                                                       // 256 lines are this high
#define USUAL_LINES     (256)
#define PALETTE         (100)
#define INKS            (64)                                                        // The first models' inks, after their papers
#define MONO            (96)                                                        // Black, then the monitors' colours
#define SHAPES          (16)                                                        // Pairs of colours that are kept, as dots
#define P_INVERSE       (0x40)                                                      // The attributes
#define P_FLASH         (0x80)

static volatile bool redraw = true;                                                 // The next frame, all of it
static struct { uint32_t a,b; } seen[ROWS];                                         // What is on the display : checksums
static struct { int columns,rows,lines; } shape;                                    // of this shape
static int16_t tops[ROWS * 32 + 1];                                                 // Where each line is
static int left;                                                                    // Bytes
static uint8_t palette[PALETTE][3];                                                 // Blue, green, red
static struct { int ink,paper;uint8_t dots[16][DOT * 4]; } kept[SHAPES];            // Four dots, in two colours
static int monitor = 0;

#define TURN(x,n)       (((x) << (n)) | ((x) >> (32 - (n))))                        // A multiply only changes the bits above it

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

// *******************************************************************************************
//
//                                         Colours
//
// *******************************************************************************************

static const char *monitorNames[VID_MONITORS] = { "Colour","Green","Amber","White" };
const char *VIDMonitorName(int n) { return monitorNames[n]; }
int VIDGetMonitor(void) { return monitor; }
void VIDSetMonitor(int n) { monitor = (n < 0 || n >= VID_MONITORS) ? 0 : n;redraw = true; }

static void _SetColour(int n,int r,int g,int b) { palette[n][0] = b;palette[n][1] = g;palette[n][2] = r; }

/**
 * @brief      The first models' colours have two bits for each of red, green and blue, that are added by resistors. The PROM's
 *             outputs are 0 to 2 blue, green and red, and 3 to 5 the same again, brighter. The paper's are red, green and blue from port
 *             08 (bits 0 to 2 here), and the same again, brighter, from the colour memory.
 */
void VIDSetPalette(void) {
    static const uint8_t ink[4] = { 0,0xA0,0xFF,0xFF },paper[4] = { 0,0x54,0xA0,0xFF };
    const bool isPremium = (bee.has & HAS_PREMIUM) != 0;
    VIDFlush();
    if (isPremium) {
        for (int i = 0;i < 16;i++) { const int v = (i & 8) ? 0xFF : 0xC0;_SetColour(i,(i & 1) ? v : 0,(i & 2) ? v : 0,(i & 4) ? v : 0); }
        _SetColour(8,96,96,96);
    } else {
        for (int i = 0;i < 64;i++) {
            const int r = ((i >> 3) & 1) * 2 | (i & 1),g = ((i >> 4) & 1) * 2 | ((i >> 1) & 1),b = ((i >> 5) & 1) * 2 | ((i >> 2) & 1);
            _SetColour(i,paper[r],paper[g],paper[b]);
        }
        const uint8_t *prom = (bee.has & HAS_COLOUR) ? MODColours() : NULL;
        for (int i = 0;i < 32 && prom != NULL;i++) {
            const int p = prom[i];
            _SetColour(INKS + i,ink[((p >> 2) & 1) | ((p >> 5) & 1) * 2],ink[((p >> 1) & 1) | ((p >> 4) & 1) * 2],ink[(p & 1) | ((p >> 3) & 1) * 2]);
        }
    }
    _SetColour(MONO,0,0,0);_SetColour(MONO + 1,0x33,0xFF,0x66);_SetColour(MONO + 2,0xFF,0xB0,0);_SetColour(MONO + 3,0xE8,0xEC,0xFF);
    for (int i = 0;i < SHAPES;i++) kept[i].ink = -1;
    redraw = true;
}

/**
 * @return     Four dots of each value, in these colours
 */
static uint8_t (*KEEPINRAM(_Shapes)(int ink,int paper))[DOT * 4] {
    const int n = (ink * 5 + paper * 3 + (paper >> 3)) & (SHAPES - 1);
    if (kept[n].ink == ink && kept[n].paper == paper) return kept[n].dots;
    kept[n].ink = ink;kept[n].paper = paper;
    for (int bits = 0;bits < 16;bits++) {
        uint8_t *p = kept[n].dots[bits];
        for (int i = 0;i < 8;i++,p += 3) memcpy(p,palette[(bits & (8 >> (i / 2))) ? ink : paper],3);
    }
    return kept[n].dots;
}

// *******************************************************************************************
//
//                                          A row
//
// *******************************************************************************************

static void KEEPINRAM(_Do)(const BEEROW *r) {
    for (int line = 0;line < r->lines;line++) {
        uint8_t *buffer = DSPRowBuffer(),*to = buffer + left;
        const uint8_t *dots = (line < VID_LINES) ? r->dots[line] : NULL;
        for (int x = 0;x < r->columns;x++,to += CELL) {
            uint8_t (*shapes)[DOT * 4] = _Shapes(r->ink[x],r->paper[x]);
            const uint8_t d = (dots == NULL) ? 0 : dots[x];
            memcpy(to,shapes[d >> 4],DOT * 4);memcpy(to + DOT * 4,shapes[d & 15],DOT * 4);
        }
        const int n = r->row * r->lines + line,height = tops[n + 1] - tops[n];
        if (height > 0) DSPRowOutput(buffer,left,to - buffer - left,tops[n],height);
    }
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
static BEEROW *_NextJob(void) { static BEEROW job;return &job; }
static void _SendJob(const BEEROW *r) { _Do(r); }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }
void VIDFrame(void) { }

#else

#define JOBS            (64)                                                        // More than a frame, and a power of 2
#define MOST_LEFT       (8)                                                         // Of the last frame, for another to be drawn
#define WAKE_AT         (2)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static BEEROW *jobs;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _Do(&jobs[taken % JOBS]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

/**
 * @return     Room for a row, once there is some
 */
static BEEROW *KEEPINRAM(_NextJob)(void) {
    if (added - GET(taken) >= JOBS) { _Wake();while (added - GET(taken) >= JOBS) { } }
    return &jobs[added % JOBS];
}

static void KEEPINRAM(_SendJob)(const BEEROW *r) {
    SET(added,added + 1);
    if (added - GET(taken) >= WAKE_AT) _Wake();
}

bool KEEPINRAM(VIDReady)(void) { return added - GET(taken) < MOST_LEFT; }

void KEEPINRAM(VIDFrame)(void) { if (GET(taken) != added) _Wake(); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (GET(taken) != added) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    jobs = _Allocate(JOBS * sizeof(BEEROW));
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

// *******************************************************************************************
//
//                                     What is to be drawn
//
// *******************************************************************************************

bool VIDInitialise(void) { return _QueueInitialise(); }
void VIDRedraw(void) { redraw = true; }

/**
 * @brief      The picture has another shape : clear the display, and work out where each line is.
 */
static void _NewShape(int columns,const CRTCSHAPE *s) {
    if (columns == shape.columns && s->rows == shape.rows && s->lines == shape.lines) return;
    VIDFlush();
    shape.columns = columns;shape.rows = s->rows;shape.lines = s->lines;
    const int lines = s->rows * s->lines;
    int height = lines * TALLEST / USUAL_LINES;
    if (height > DSP_HEIGHT) height = DSP_HEIGHT;
    for (int i = 0;i <= lines && i <= ROWS * 32;i++) tops[i] = (DSP_HEIGHT - height) / 2 + i * height / lines;
    left = (DSP_WIDTH - columns * 16) / 2 * DSP_BYTES_PER_PIXEL;
    DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0);DSPFlush(0,DSP_HEIGHT);
    redraw = true;
}

void KEEPINRAM(VIDSendRow)(int row,int frames) {
    static bool all = false;
    static uint16_t codes[VID_COLUMNS];
    static uint8_t inks[VID_COLUMNS],papers[VID_COLUMNS],turned[VID_COLUMNS];
    const CRTCSHAPE *s = &bee.crtc.shape;
    const int columns = (s->columns > VID_COLUMNS) ? VID_COLUMNS : s->columns;
    if (row >= ROWS || columns == 0) return;
    if (row == 0) { _NewShape(columns,s);all = redraw;redraw = false; }
    const bool isPremium = (bee.p1C & 0x80) != 0;
    const bool isMono = monitor != 0 || !(bee.has & HAS_COLOUR);
    const int mono = MONO + (monitor ? monitor : 2),port = (bee.p08 >> 1) & 7;      // (The first had no colour, and amber screens.)
    int first = 0,last = 0;
    const int cursor = CRTCCursor(&bee.crtc,row,frames,&first,&last);
    uint32_t a = cursor * 64 + first,b = last;
    int at = s->start + row * s->columns;
    for (int x = 0;x < columns;x++,at++) {
        const int m = at & (BEE_VIDEO - 1);
        int c = bee.screen[m],ink = mono,paper = MONO,turn = 0;
        if (isPremium) {
            const uint8_t attribute = bee.attribute[m];
            if (c & 0x80) c += (attribute & 15) << 7;
            turn = attribute & P_INVERSE;
            if ((attribute & P_FLASH) && (frames & 16)) c = 0x20;
        }
        if (!isMono) {
            const uint8_t colour = bee.colour[m];
            if (bee.has & HAS_PREMIUM) { ink = colour & 15;paper = colour >> 4; }
            else { ink = INKS + (colour & 31);paper = ((colour >> 5) << 3) | port; }
        }
        codes[x] = c;inks[x] = ink;papers[x] = paper;turned[x] = turn;
        const uint32_t all = c | (turn << 9) | ((uint32_t)bee.version[c] << 16),more = ink | (paper << 8);
        a = TURN(a ^ all,13) * 0x9E3779B1u;b = TURN(b ^ all ^ (more << 12) ^ more,17) * 0x85EBCA6Bu;
        a ^= more;
    }
    if (!all && seen[row].a == a && seen[row].b == b) return;
    seen[row].a = a;seen[row].b = b;
    BEEROW *r = _NextJob();
    r->row = row;r->columns = columns;r->lines = s->lines;
    memcpy(r->ink,inks,columns);memcpy(r->paper,papers,columns);
    for (int x = 0;x < columns;x++) {
        const uint8_t *from = bee.pcg + codes[x] * 16,turn = turned[x] ? 0xFF : 0;
        for (int line = 0;line < VID_LINES;line++) r->dots[line][x] = from[line] ^ turn;
    }
    if (cursor >= 0 && cursor < columns) for (int line = first;line <= last && line < VID_LINES;line++) r->dots[line][cursor] ^= 0xFF;
    _SendJob(r);
}

/**
 * @brief      A row, as text. A character that the program has made is what it looks like, if it is a letter or one in reverse, or a dot.
 */
void VIDText(int row,char *text) {
    const CRTCSHAPE *s = &bee.crtc.shape;
    int length = 0;
    for (int x = 0;x < s->columns && x < VID_COLUMNS;x++) {
        const int m = (s->start + row * s->columns + x) & (BEE_VIDEO - 1),c = bee.screen[m];
        int found = (c >= 0x20 && c < 0x7F) ? c : ' ';
        if (c & 0x80) {
            const uint8_t *made = bee.pcg + (c + ((bee.p1C & 0x80) ? (bee.attribute[m] & 15) << 7 : 0)) * 16,*real = bee.pcg + (c & 0x7F) * 16;
            bool isSame = true,isOpposite = true;
            for (int i = 0;i < s->lines && i < 16;i++) { isSame &= made[i] == real[i];isOpposite &= (made[i] ^ real[i]) == 0xFF; }
            found = ((isSame || isOpposite) && (c & 0x7F) >= 0x20 && c != 0xFF) ? c & 0x7F : '.';
        }
        text[x] = found;length = x + 1;
    }
    text[length] = '\0';
}
