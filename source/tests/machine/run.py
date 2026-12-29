#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Tests the whole machine : it types, and looks at what is on the screen.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       run.py [word ...]       Only the tests whose names have one of the words
#
#       It needs build/microbee and the ROMs. Its disks, tapes and programs are its own, in a temporary directory.
#
# *******************************************************************************************
# *******************************************************************************************

import os,random,subprocess,sys,tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.join(HERE,"..","..","..","build","microbee")
BASIC = { "16k":"","32k":"","pc85":r"b\p","pc85b":r"b\p","ppc85":r"b\p" }           # What starts it
KEYS = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!#$%&'()*+,-./:;<=>?@[]^"
TESTS = []

def Test(name):
    def _Add(function): TESTS.append((name,function));return function
    return _Add

class Machine:
    def __init__(self,directory,model):
        self.storage = directory
        self.model = model

    def Path(self,name):
        return os.path.join(self.storage,name)

    def Run(self,frames,*options):                                                  # The text on the screen, when it has done
        screen = self.Path("screen.txt")
        subprocess.run([ PROGRAM,"-storage",self.storage,"-headless","-speed","0","-frames",str(frames),"-text",screen,
                         "-screenshot",self.Path("screen.ppm"),"-model",self.model ] + list(options),
                       stdout = subprocess.DEVNULL,timeout = 60,check = True)
        with open(screen) as f: return f.read()

    def Colours(self):                                                              # Those on the last picture
        with open(self.Path("screen.ppm"),"rb") as f: data = f.read()
        size = 1280 * 720 * 3
        return { data[i:i + 3] for i in range(len(data) - size,len(data),3) }

def Write(name,data):
    with open(name,"wb") as f: f.write(data)

def Read(name):
    with open(name,"rb") as f: return f.read()

def Expect(text,*wanted):
    at = 0
    for w in wanted:
        found = text.find(w,at)
        if found < 0: raise AssertionError("no '" + w + "' in\n" + text.rstrip())
        at = found + len(w)

# *******************************************************************************************
#
#                                     The models with BASIC
#
# *******************************************************************************************

for model in BASIC:
    @Test("basic " + model)
    def _(directory,model = model):
        Expect(Machine(directory,model).Run(1000,"-type",BASIC[model] + r"print 6*7\n"),">print 6*7"," 42",">")

    @Test("keys " + model)
    def _(directory,model = model):
        Expect(Machine(directory,model).Run(1500,"-type",BASIC[model] + "rem " + KEYS).replace("\n","").replace(" ",""),"rem" + KEYS)

@Test("colours")
def _(directory):
    m = Machine(directory,"32k")
    m.Run(1500,"-type",r'color 1:print "a":color 2:print "b":color 4:print "c"\n')
    if len(m.Colours()) < 4: raise AssertionError("only {0} colours".format(len(m.Colours())))
    m.Run(1500,"-monitor","amber","-type",r'color 1:print "a":color 2:print "b"\n')
    if len(m.Colours()) != 2: raise AssertionError("{0} colours on an amber screen".format(len(m.Colours())))

@Test("printer")
def _(directory):
    m = Machine(directory,"32k")
    m.Run(1200,"-type",r'outl#1\nlprint "ON PAPER"\n')
    Expect(Read(m.Path("printer.txt")).decode("latin-1"),"ON PAPER")

# *******************************************************************************************
#
#                                      Tapes and programs
#
# *******************************************************************************************

PROGRAM_TEXT = r'10 for i=1 to 3\n20 print "HELLO";i*11\n30 next i\n'
for i in range(8): PROGRAM_TEXT += str(100 + i) + r" rem some more of it, to have two blocks\n"

for model in ("16k","32k"):
    for speed,save in ((300,"save"),(1200,"savef")):
        @Test("tape {0} {1}".format(model,speed))
        def _(directory,model = model,save = save):
            m = Machine(directory,model)
            Write(m.Path("a.tap"),b"TAP_DGOS_MBEE\0")
            m.Run(7000,"-tape","/a.tap","-type",PROGRAM_TEXT + save + r'"test"\n')
            data = Read(m.Path("a.tap"))
            header = data[data.index(b"\1",14) + 1:]
            if header[:4] != b"test" or (header[13] != 0) != (save == "savef"): raise AssertionError("its header is " + header[:17].hex())
            Expect(m.Run(5000,"-load",m.Path("a.tap")),"LOAD","RUN","HELLO 11","HELLO 22","HELLO 33")

TEXT = b"IT STARTED."
def Code(at):                                                                       # A program that says so, and stops
    text = at + 14
    return bytes([ 0xF3,0x21,text & 255,text >> 8,0x11,0,0xF0,1,len(TEXT),0,0xED,0xB0,0x18,0xFE ]) + TEXT

for name,at,before in (("bee",0x900,b""),("com",0x100,b""),("bin",0x4000,b"TEST\x1A" + bytes([ 0,0x40,0,0x40,24,0x40 ]))):
    @Test("program ." + name)
    def _(directory,name = name,at = at,before = before):
        m = Machine(directory,"32k")
        Write(m.Path("a." + name),before + Code(at))
        Expect(m.Run(400,"-load",m.Path("a." + name)),TEXT.decode())

# *******************************************************************************************
#
#                                            Disks
#
# *******************************************************************************************

def Disk(boot,size = 2,tracks = 80,sides = 2):                                      # A .dsk with this in its first sector
    count = 10 if size == 2 else 5
    length = 256 + count * (128 << size)
    disk = b"MV - CPCEMU Disk-File\r\nDisk-Info\r\n".ljust(0x30,b"\0") + bytes([ tracks,sides,length & 255,length >> 8 ])
    disk = disk.ljust(256,b"\0")
    for n in range(tracks * sides):
        track,side = divmod(n,sides)
        head = b"Track-Info\r\n\0\0\0\0" + bytes([ track,side,0,0,size,count,0x4E,0xE5 ])
        for i in range(count): head += bytes([ track,side,i + 1,size,0,0,0,0 ])
        data = (boot if n == 0 else b"").ljust(128 << size,b"\0")
        disk += head.ljust(256,b"\0") + data.ljust(count * (128 << size),b"\xE5")
    return disk

BOOT = 0x80                                                                         # Where the ROMs put it
for model in ("64k","128k","128p","256tc"):
    @Test("boot " + model)
    def _(directory,model = model):
        m = Machine(directory,model)
        Write(m.Path("a.dsk"),Disk(Code(BOOT)))
        Expect(m.Run(600,"-0","/a.dsk"),TEXT.decode())

    @Test("write " + model)                                                         # Sector 5, with this one's own bytes
    def _(directory,model = model):
        m = Machine(directory,model)
        write = bytes([ 0xF3,0x3E,8,0xD3,0x48,0x3E,5,0xD3,0x46,0x21,0x80,0,0x3E,0xA8,0xD3,0x44,6,20,0x10,0xFE,
                        0xDB,0x48,0x17,0x30,0xFB,0xDB,0x44,0xE6,2,0x28,6,0x7E,0xD3,0x47,0x23,0x18,0xEF ])
        boot = write + Code(BOOT + len(write))
        disk = Disk(boot)
        Write(m.Path("a.dsk"),disk)
        Expect(m.Run(600,"-0","/a.dsk"),TEXT.decode())
        after = Read(m.Path("a.dsk"))
        at = 512 + 4 * 512
        if after[at:at + len(boot)] != boot: raise AssertionError("sector 5 has " + after[at:at + 16].hex())
        if after[:at] != disk[:at] or after[at + 512:] != disk[at + 512:]: raise AssertionError("something else has changed")

HONEY_SMALL = 5                                                                     # HoneySoft's have 10 sectors of 512 on this many tracks, then 5 of 1024
HONEY_LENGTH = 256 + 5 * 1024                                                       # In the file, of either kind
def HoneySoft(boot):
    at = 256 + HONEY_SMALL * HONEY_LENGTH
    return Disk(boot,2,40,1)[:at] + Disk(b"",3,40,1)[at:]

@Test("two sizes of sector")                                                        # All of a track of the large ones
def _(directory):
    m = Machine(directory,"128k")
    track = 10
    data = random.Random(track).randbytes(5 * 1024)
    read = bytes([ 0xF3,0x3E,8,0xD3,0x48,0x3E,track,0xD3,0x47,0x3E,0x10,0xD3,0x44,6,20,0x10,0xFE, # Go to the track
                   0xDB,0x48,0x17,0x30,0xFB,0xDB,0x44,0x21,0,0x40,0x16,1,           # Then to 4000, from sector 1
                   0x7A,0xD3,0x46,0x3E,0x80,0xD3,0x44,6,20,0x10,0xFE,               # Read one
                   0xDB,0x48,0x17,0x30,0xFB,0xDB,0x44,0xE6,2,0x28,6,0xDB,0x47,0x77,0x23,0x18,0xEF,
                   0x14,0x7A,0xFE,6,0x20,0xDE ])
    disk = HoneySoft(read + Code(BOOT + len(read)))
    at = 256 + track * HONEY_LENGTH + 256
    Write(m.Path("a.dsk"),disk[:at] + data + disk[at + len(data):])
    Expect(m.Run(900,"-0","/a.dsk","-dump",m.Path("ram.bin")),TEXT.decode())
    if data not in Read(m.Path("ram.bin")): raise AssertionError("track {0} wasn't read as it is in the file".format(track))

@Test("damaged disk")                                                               # honeysoft.py finds a file that CP/M has put there
def _(directory):
    path = os.path.join(directory,"a.dsk")
    script = os.path.join(os.path.dirname(os.path.abspath(__file__)),"..","..","scripts","honeysoft.py")
    disk = HoneySoft(b"")
    at = 256 + 2 * HONEY_LENGTH + 256
    entry = b"\0CP      COM\0\0\0\x20" + bytes([ 0x14,0x1E ]).ljust(16,b"\0")
    for data,code,text in ((disk,0,"nothing has been written"),(disk[:at] + entry + disk[at + 32:],1,"CP.COM was written over it on track 10 and 14")):
        Write(path,data)
        done = subprocess.run([ sys.executable,script,path ],stdout = subprocess.PIPE,text = True)
        if done.returncode != code or text not in done.stdout: raise AssertionError(done.stdout)

# *******************************************************************************************
#
#                                     The machines' own tests
#
# *******************************************************************************************

def SelfTest(text,bad):                                                             # An x is what is wrong
    lines = [ line for line in text.split("\n") if " x " in line ]
    wrong = [ line.strip() for line in lines if not any(b in line for b in bad) ]
    if wrong: raise AssertionError("\n".join(wrong))

@Test("self test pc85")
def _(directory):
    text = Machine(directory,"pc85").Run(3500,"-type",r"s\p\e")
    Expect(text,"SELF TEST","Keyboard")
    SelfTest(text,("Keyboard","Serial","Cassette"))                                 # It wasn't done, and two that need plugs

@Test("self test 128p")
def _(directory):
    text = Machine(directory,"128p").Run(4000,"-type",r"s\p\p\e")
    Expect(text,"Self Test Menu","Memory Block","Iteration Count:")
    SelfTest(text,("Keyboard","Screen RAM"))                                        # Its other half is the serial port

@Test("premium colours")
def _(directory):
    m = Machine(directory,"128p")
    Expect(m.Run(600),"Boot Diskette","Self Test")
    if len(m.Colours()) < 6: raise AssertionError("only {0} colours".format(len(m.Colours())))

@Test("clock 256tc")
def _(directory):
    m = Machine(directory,"256tc")
    Expect(m.Run(600,"-date","1798480800"),"Set Time","Good morning")
    Expect(m.Run(600,"-date","1798480900"),"Thu  01 Jan 1987","Good morning, you last used this system on  Thu  01 Jan 1987") # It was kept

def main():
    failed = done = 0
    for name,function in TESTS:
        if len(sys.argv) > 1 and not any(w in name for w in sys.argv[1:]): continue
        with tempfile.TemporaryDirectory() as directory:
            try: function(directory);result = "ok"
            except (AssertionError,OSError,ValueError,subprocess.SubprocessError) as e: result = "WRONG : " + str(e);failed += 1
        done += 1
        print("{0:32}{1}".format(name,result),flush = True)
    print("{0} done, {1} wrong".format(done,failed))
    sys.exit(1 if failed else 0)

if __name__ == "__main__": main()
