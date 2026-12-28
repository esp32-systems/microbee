// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      z80pio_module.h
//      Purpose :   Z80 PIO : two ports of 8 bits, and their interrupts.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once
#include <stdint.h>
#include <stdbool.h>

enum { PIO_A,PIO_B };

typedef struct {
    uint8_t mode,output,input,inputs;                                               // inputs : in mode 3, a bit for each line that is one
    uint8_t vector,control,mask;                                                    // control : the interrupt's, as it was written
    uint8_t waiting;                                                                // What the next control byte is
    bool isEnabled,isMatched;                                                       // Mode 3 : the lines are as they have to be
    bool isPending,isServed;                                                        // It wants an interrupt, and is having one
} PIOPORT;

typedef struct {
    PIOPORT port[2];
    void (*sent)(int port,uint8_t data);                                            // The CPU has written to a port
} PIO;

void PIOReset(PIO *p);
uint8_t PIORead(PIO *p,int port);
void PIOWrite(PIO *p,int port,uint8_t data);
void PIOControl(PIO *p,int port,uint8_t data);
void PIOInput(PIO *p,int port,uint8_t data);                                        // The lines, from outside
void PIOReady(PIO *p,int port);                                                     // Modes 0 to 2 : what was sent was taken, or the input is new
bool PIOInterrupt(const PIO *p);                                                    // Its line to the CPU
uint8_t PIOAcknowledge(PIO *p);                                                     // The CPU takes it : the vector
void PIOReturn(PIO *p);                                                             // RETI
