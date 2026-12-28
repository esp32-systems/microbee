// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      z80piotest.c
//      Purpose :   Tests the modes and interrupts that a MicroBee uses.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <string.h>
#include "z80pio_module.h"

static int failed = 0;
static void _Check(const char *what,bool ok) { printf("%-72s %s\n",what,ok ? "ok" : "WRONG");if (!ok) failed++; }

static PIO p;
static int sentPort = -1,sentData = -1;
static void _Sent(int port,uint8_t data) { sentPort = port;sentData = data; }

int main(void) {
    p.sent = _Sent;
    PIOReset(&p);
    _Check("No interrupt after a reset",!PIOInterrupt(&p));

    PIOControl(&p,PIO_A,0x0F);PIOWrite(&p,PIO_A,0x55);
    _Check("Mode 0 : a byte is sent",sentPort == PIO_A && sentData == 0x55);
    _Check("and can be read back",PIORead(&p,PIO_A) == 0x55);
    PIOControl(&p,PIO_A,0x64);PIOControl(&p,PIO_A,0x83);PIOReady(&p,PIO_A);
    _Check("The printer's taking it interrupts",PIOInterrupt(&p));
    _Check("with its vector",PIOAcknowledge(&p) == 0x64 && !PIOInterrupt(&p));
    PIOReady(&p,PIO_A);_Check("Not again until RETI",!PIOInterrupt(&p));
    PIOReturn(&p);_Check("Then it does",PIOInterrupt(&p));
    PIOAcknowledge(&p);PIOReturn(&p);

    PIOControl(&p,PIO_B,0xFF);PIOControl(&p,PIO_B,0x99);                            // Mode 3 : these bits are inputs
    PIOInput(&p,PIO_B,0x81);PIOWrite(&p,PIO_B,0x42);
    _Check("Mode 3 : inputs from outside, and outputs as they were written",PIORead(&p,PIO_B) == (0x81 | 0x42));
    PIOInput(&p,PIO_B,0);
    PIOControl(&p,PIO_B,0x20);PIOControl(&p,PIO_B,0xB7);PIOControl(&p,PIO_B,0x7F);  // Either, high : only bit 7
    PIOInput(&p,PIO_B,0x01);_Check("Bit 7 is low : nothing",!PIOInterrupt(&p));
    PIOInput(&p,PIO_B,0x81);_Check("It goes high : an interrupt",PIOInterrupt(&p));
    _Check("with port B's vector",PIOAcknowledge(&p) == 0x20);PIOReturn(&p);
    PIOInput(&p,PIO_B,0x80);_Check("Bit 0 changing isn't one",!PIOInterrupt(&p));
    PIOInput(&p,PIO_B,0);PIOInput(&p,PIO_B,0x80);_Check("High again is another",PIOInterrupt(&p));
    PIOControl(&p,PIO_B,0x03);_Check("Not when they are off",!PIOInterrupt(&p));
    printf("%d wrong\n",failed);
    return failed != 0;
}
