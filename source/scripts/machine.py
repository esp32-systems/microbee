#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the MicroBee in control.py.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

from control import *

NAME = "the MicroBee"
GREETING = "MICROBEECONTROL"
ROMS = "microbee"
HAS = "turbo sound network profile regs load type start try joy"
PLAYERS = {}
START_WORD = "START"
START_DIRECTORY = "/software/microbee"
FRAME_RATE = 49
REGISTERS = [ "AF","BC","DE","HL","IX","IY","SP","PC","AF'","BC'","DE'","HL'","I","R","IM","IFF" ]
FLAGS = ("AF","SZ5H3PNC")
DRIVES = { "0":"0","1":"1","2":"2","3":"3","tape":"4" }
MODELS = [ "16k","32k","pc85","pc85b","ppc85","64k","128k","128p","256tc" ]         # In microbee_module.h's order

@Command("reset [" + " | ".join(MODELS) + "]","turn it off and on, perhaps as another model",words = (0,1))
def ResetCommand(link,storage,words,args):
    if words and words[0] not in MODELS: raise ControlError("reset [" + " | ".join(MODELS) + "]")
    link.Command("RESET",*([ MODELS.index(words[0]) ] if words else []))

@Command("resetkey","press the reset button","input")
def ResetkeyCommand(link,storage,words,args):
    link.Command("RESETKEY")

@Command("rewind","put the tape back to its start","media")
def RewindCommand(link,storage,words,args):
    link.Command("REWIND")

@Command("screen","print what is on the screen, as text")
def ScreenCommand(link,storage,words,args):
    for line in bytes.fromhex(link.Command("SCREEN")).decode("ascii").split("\n"): print(line.rstrip())

@Command("ports","print the model, ports 08 0A 0B 1C 50, and the 6545's registers")
def PortsCommand(link,storage,words,args):
    n = [ int(x,16) for x in link.Command("PORTS").split() ]
    print(MODELS[n[0]]," ".join("{0}={1:02X}".format(p,v) for p,v in zip([ "08","0A","0B","1C","50" ],n[1:6])))
    print("6545 "+" ".join("R{0}={1:02X}".format(i,v) for i,v in enumerate(n[6:])))
