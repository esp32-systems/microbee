// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      crtc6545.c
//      Purpose :   SY6545 : the picture's timing, the cursor, and the light pen.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Time is counted in dots, 8 to a character. The registers are looked at once for each frame, when it begins, so a change is seen
//      in the next. The cursor's are used as they are.
//
//      The addresses that are sent out for the picture go to other things as well. When one of those answers, on the light pen's
//      input, the address is kept, and bit 6 of the status is set until the CPU reads it. The machine calls CRTCScan() for each row
//      of characters, as it is shown. The pen's input has to change to be seen again, so only the first of each step is looked at.
//
//      The CPU can send out an address of its own (registers 18 and 19) by using register 31, if register 8 says so. It goes out when
//      nothing is being shown : after the end of a line. Bit 7 of the status is clear until then. Then 1 is added to it.
//
//      Not done : interlace, a skewed cursor, and the other ways of sharing memory that register 8 can choose, as nothing here uses them.
//

#include <string.h>
#include "common_module.h"
#include "crtc6545_module.h"

#define UPDATE_TIME     (4)                                                         // Characters, once there is a gap
#define USUAL_WIDTH     (108)                                                       // If the registers make no sense, as when it is turned on
#define USUAL_HEIGHT    (312)
#define ADDRESS_MASK    (0x3FFF)

enum { R_WIDTH,R_COLUMNS,R_HSYNC,R_SYNCS,R_HEIGHT,R_ADJUST,R_ROWS,R_VSYNC,R_MODE,R_LINES,R_CURSOR_TOP,R_CURSOR_END,
       R_START,R_CURSOR = 14,R_PEN = 16,R_UPDATE = 18,R_DUMMY = 31 };
enum { MODE_SHARED = 0x08,MODE_STROBE = 0x40 };

static int _Pair(const CRTC *c,int reg) { return ((c->reg[reg] << 8) | c->reg[reg + 1]) & ADDRESS_MASK; }

void CRTCReset(CRTC *c) {
    memset(c->reg,0,sizeof(c->reg));
    c->chosen = 0;c->isPen = false;c->update = -1;c->pen = 0;
}

void CRTCNewFrame(CRTC *c,int64_t now) {
    const uint8_t *r = c->reg;
    CRTCSHAPE *s = &c->shape;
    c->frame = now;
    s->width = r[R_WIDTH] + 1;s->columns = r[R_COLUMNS];
    s->lines = (r[R_LINES] & 31) + 1;s->rows = r[R_ROWS] & 0x7F;
    s->height = ((r[R_HEIGHT] & 0x7F) + 1) * s->lines + (r[R_ADJUST] & 31);
    s->start = _Pair(c,R_START);
    if (s->width < 40 || s->height < 200 || s->height > 700) { s->width = USUAL_WIDTH;s->height = USUAL_HEIGHT; }
    if (s->columns >= s->width) s->columns = s->width - 1;
    if (s->rows * s->lines > s->height) s->rows = s->height / s->lines;
    s->syncStart = (r[R_VSYNC] & 0x7F) * s->lines;
    s->syncEnd = s->syncStart + ((r[R_SYNCS] >> 4) ? r[R_SYNCS] >> 4 : 16);
}

int64_t CRTCLineTime(const CRTC *c,int line) { return c->frame + (int64_t)line * c->shape.width * CRTC_CHARACTER; }

static int _Line(const CRTC *c,int64_t now) { return (int)((now - c->frame) / (c->shape.width * CRTC_CHARACTER)); }
static int _Shown(const CRTC *c) { return c->shape.rows * c->shape.lines; }

static void _Pen(CRTC *c,int address) {
    if (c->seen == NULL || !c->seen(address)) return;
    c->pen = address;c->isPen = true;
}

/**
 * @brief      What the beam has gone over since the last time. All the lines of a row send the same addresses, so only the last two of
 *             each row matter.
 */
void KEEPINRAM(CRTCScan)(CRTC *c,int64_t now,bool isOn) {
    const CRTCSHAPE *s = &c->shape;
    const int width = s->width * CRTC_CHARACTER;
    const int64_t from = c->scanned;
    c->scanned = now;
    if (!isOn || now <= from || now <= c->frame) return;
    int line = (from < c->frame) ? 0 : (int)((from - c->frame) / width);
    int last = (int)((now - c->frame) / width);
    if (last >= _Shown(c)) last = _Shown(c) - 1;
    for (;line <= last;line++) {
        const int64_t start = c->frame + (int64_t)line * width;
        const int row = line / s->lines,end = row * s->lines + s->lines - 1;
        const int first = (from > start) ? (int)((from - start + CRTC_CHARACTER - 1) / CRTC_CHARACTER) : 0;
        int until = (now - start < width) ? (int)((now - start + CRTC_CHARACTER - 1) / CRTC_CHARACTER) : s->columns;
        if (until > s->columns) until = s->columns;
        const int address = s->start + row * s->columns,step = c->step;
        int i = address + first;
        for (i += (step - i % step) % step;i < address + until;i += step) _Pen(c,i & ADDRESS_MASK);
        if (line + 1 < end - 1 && line + 1 < last - 1) line = ((end < last) ? end : last) - 2;
    }
}

/**
 * @brief      Send out the CPU's address, if it is time to.
 */
static void _Update(CRTC *c,int64_t now) {
    if (c->update < 0 || now < c->update) return;
    c->update = -1;
    const int address = _Pair(c,R_UPDATE);
    if (c->reg[R_MODE] & MODE_STROBE) _Pen(c,address);
    c->reg[R_UPDATE] = ((address + 1) & ADDRESS_MASK) >> 8;c->reg[R_UPDATE + 1] = address + 1;
}

static void _StartUpdate(CRTC *c,int64_t now) {
    if (!(c->reg[R_MODE] & MODE_SHARED) || c->update >= 0) return;
    const int line = _Line(c,now),at = (int)(now - CRTCLineTime(c,line)) / CRTC_CHARACTER;
    const int wait = (line < _Shown(c) && at < c->shape.columns) ? c->shape.columns - at : 0;
    c->update = now + (wait + UPDATE_TIME) * CRTC_CHARACTER;
}

uint8_t CRTCStatus(CRTC *c,int64_t now) {
    _Update(c,now);
    const int line = _Line(c,now);
    return ((line >= _Shown(c)) ? CRTC_BLANK : 0) | (c->isPen ? CRTC_PEN : 0) | ((c->update < 0) ? CRTC_READY : 0);
}

void CRTCChoose(CRTC *c,uint8_t reg) { c->chosen = reg & 31; }

uint8_t CRTCRead(CRTC *c,int64_t now) {
    _Update(c,now);
    switch (c->chosen) {
        case R_CURSOR: case R_CURSOR + 1: return c->reg[c->chosen];
        case R_PEN:     c->isPen = false;return c->pen >> 8;
        case R_PEN + 1: c->isPen = false;return c->pen;
        case R_DUMMY:   _StartUpdate(c,now);break;
    }
    return 0;                                                                       // The others can't be read.
}

void CRTCWrite(CRTC *c,uint8_t data,int64_t now) {
    _Update(c,now);
    if (c->chosen == R_DUMMY) { _StartUpdate(c,now);return; }
    if (c->chosen == R_PEN || c->chosen == R_PEN + 1) return;
    c->reg[c->chosen] = data;
}

/**
 * @param[in]  frames  How many there have been, for it to flash : every 16, or 32
 */
int CRTCCursor(const CRTC *c,int row,int frames,int *first,int *last) {
    const int mode = (c->reg[R_CURSOR_TOP] >> 5) & 3;
    if (mode == 1 || (mode == 2 && (frames & 8)) || (mode == 3 && (frames & 16))) return -1;
    const int at = (_Pair(c,R_CURSOR) - c->shape.start - row * c->shape.columns) & ADDRESS_MASK;
    *first = c->reg[R_CURSOR_TOP] & 31;*last = c->reg[R_CURSOR_END] & 31;
    return (at < c->shape.columns) ? at : -1;
}
