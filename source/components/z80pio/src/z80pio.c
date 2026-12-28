// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      z80pio.c
//      Purpose :   Z80 PIO : two ports of 8 bits, and their interrupts.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A port is in one of four modes : output, input, both (only A), or each line on its own (mode 3). A control byte is told by its
//      low bits, but for the one after mode 3 is chosen, which says which lines are inputs, and the one after an interrupt control with
//      bit 4 set, which says which lines matter.
//
//      In mode 3 there is an interrupt when the lines that matter become as they were asked to be (any, or all, high or low), and not
//      again until they have stopped being so. In the others it is when the thing on the port says that it is ready.
//
//      A comes before B : while A's interrupt is being served, B's waits.
//

#include <string.h>
#include "common_module.h"
#include "z80pio_module.h"

enum { NOTHING,INPUTS,MASK };                                                       // What the next control byte is
enum { ENABLE = 0x80,ALL = 0x40,HIGH = 0x20,HAS_MASK = 0x10 };                      // The interrupt control's bits

static bool _Matches(const PIOPORT *q) {
    const uint8_t used = ~q->mask & q->inputs,on = ((q->control & HIGH) ? q->input : ~q->input) & used;
    return (q->control & ALL) ? used != 0 && on == used : on != 0;
}

static void KEEPINRAM(_Check)(PIOPORT *q) {
    if (q->mode != 3) return;
    const bool is = _Matches(q);
    if (is && !q->isMatched && q->isEnabled) q->isPending = true;
    q->isMatched = is;
}

void PIOReset(PIO *p) {
    for (int i = 0;i < 2;i++) {
        const uint8_t input = p->port[i].input;
        p->port[i] = (PIOPORT){ .mode = 1,.mask = 0xFF,.inputs = 0xFF,.input = input };
    }
}

uint8_t KEEPINRAM(PIORead)(PIO *p,int port) {
    const PIOPORT *q = &p->port[port];
    if (q->mode == 0) return q->output;
    if (q->mode == 3) return (q->input & q->inputs) | (q->output & ~q->inputs);
    return q->input;
}

void KEEPINRAM(PIOWrite)(PIO *p,int port,uint8_t data) {
    p->port[port].output = data;
    if (p->port[port].mode != 1 && p->sent != NULL) p->sent(port,data);
}

void PIOControl(PIO *p,int port,uint8_t data) {
    PIOPORT *q = &p->port[port];
    const int was = q->waiting;
    q->waiting = NOTHING;
    if (was == INPUTS) { q->inputs = data;_Check(q);return; }
    if (was == MASK) { q->mask = data;q->isMatched = false;_Check(q);return; }
    if (!(data & 1)) { q->vector = data;return; }
    if ((data & 15) == 15) { q->mode = data >> 6;if (q->mode == 3) q->waiting = INPUTS;return; }
    if ((data & 15) == 7) {
        q->control = data;q->isEnabled = (data & ENABLE) != 0;
        if (data & HAS_MASK) { q->waiting = MASK;q->isPending = false; }
        return;
    }
    if ((data & 15) == 3) q->isEnabled = (data & ENABLE) != 0;
}

void KEEPINRAM(PIOInput)(PIO *p,int port,uint8_t data) {
    PIOPORT *q = &p->port[port];
    if (q->input == data) return;
    q->input = data;_Check(q);
}

void PIOReady(PIO *p,int port) {
    if (p->port[port].mode != 3 && p->port[port].isEnabled) p->port[port].isPending = true;
}

/**
 * @return     The port whose interrupt is next, or -1
 */
static int KEEPINRAM(_Next)(const PIO *p) {
    for (int i = 0;i < 2;i++) {
        if (p->port[i].isServed) return -1;
        if (p->port[i].isPending && p->port[i].isEnabled) return i;
    }
    return -1;
}

bool KEEPINRAM(PIOInterrupt)(const PIO *p) { return _Next(p) >= 0; }

uint8_t PIOAcknowledge(PIO *p) {
    const int i = _Next(p);
    if (i < 0) return 0xFF;
    p->port[i].isPending = false;p->port[i].isServed = true;
    return p->port[i].vector;
}

void PIOReturn(PIO *p) {
    for (int i = 0;i < 2;i++) if (p->port[i].isServed) { p->port[i].isServed = false;return; }
}
