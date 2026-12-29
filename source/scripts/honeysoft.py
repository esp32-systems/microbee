#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      honeysoft.py
#       Purpose :   Say if a file of a HoneySoft disk is damaged
#       Date :      29th December 2026
#
# *******************************************************************************************
# *******************************************************************************************

# These disks aren't CP/M's, but CP/M will write to one, over the games. It then leaves the
# name of what it wrote in its directory, on track 2, where HoneySoft have part of BASIC.
#
#   python3 source/scripts/honeysoft.py <file.dsk> ...

import sys

DIRECTORY = 2                                                                       # CP/M's own tracks are the two before it
BLOCK = 2048                                                                        # What it gives a file at a time
TRACK = 5120                                                                        # Both kinds of track hold this

def Tracks(data):                                                                   # Each is [ size code,{ sector : its bytes } ]
    if data[:8] != b"MV - CPC": raise ValueError("this isn't a .dsk of the plain kind")
    tracks = []
    length = data[0x32] + data[0x33] * 256
    for n in range(data[0x30] * data[0x31]):
        head = data[256 + n * length:256 + (n + 1) * length]
        size,count = head[0x14],head[0x15]
        tracks.append([ size,{ head[0x18 + i * 8 + 2]:head[256 + i * (128 << size):256 + (i + 1) * (128 << size)] for i in range(count) } ])
    return tracks

def IsHoneySoft(tracks):
    return len(tracks) == 40 and all(t[0] == (2 if n < 5 else 3) for n,t in enumerate(tracks))

def Written(tracks):                                                                # Files that CP/M has put there : [ name,tracks ]
    found = []
    for sector in tracks[DIRECTORY][1].values():
        for at in range(0,len(sector),32):
            entry = sector[at:at + 32]
            name = bytes(c & 0x7F for c in entry[1:12])
            blocks = [ b for b in entry[16:32] if b != 0 ]
            if entry[0] > 15 or entry[12] > 31 or entry[13] != 0 or entry[14] != 0 or entry[15] > 128: continue
            if name[:1] == b" " or not all(c == 32 or 48 <= c <= 57 or 65 <= c <= 90 for c in name): continue
            if len(blocks) == 0 or max(blocks) * BLOCK // TRACK + DIRECTORY >= len(tracks): continue
            on = set()
            for b in blocks: on |= { b * BLOCK // TRACK + DIRECTORY,(b * BLOCK + BLOCK - 1) // TRACK + DIRECTORY }
            found.append([ (name[:8].decode().strip() + "." + name[8:].decode().strip()),sorted(on) ])
    return found

def main():
    bad = 0
    for path in sys.argv[1:]:
        with open(path,"rb") as f: tracks = Tracks(f.read())
        if not IsHoneySoft(tracks): print("{0} : not a HoneySoft disk".format(path));continue
        written = Written(tracks)
        for name,on in written: print("{0} : DAMAGED, {1} was written over it on track {2}".format(path,name," and ".join(str(t) for t in on)))
        if len(written) == 0: print("{0} : nothing has been written over it by CP/M".format(path))
        bad += len(written)
    sys.exit(1 if bad else 0)

if __name__ == "__main__": main()
