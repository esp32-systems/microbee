// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      microbee_disk.c
//      Purpose :   Disks : CPCEMU's .dsk files, and plain images
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      While it is in, a disk is every byte of each track, which wd1793.c reads and writes. A file is one of these :
//
//          .dsk    256 bytes that say how many tracks and sides there are, then for each track 256 bytes with a list of its sectors,
//                  and their data. In the "extended" kind each track can have its own length
//          .img    Only the sectors, both sides of a track together. How big it is says what it was, and the sectors' numbers are what
//                  the MicroBee's BIOS has for that kind
//
//      The MicroBee has ten sectors of 512 bytes on a track, or for HoneySoft's, five of 1024 after the first five tracks. All are in
//      double density. On most kinds the sectors after the first two tracks are numbered from 21.
//
//      What is written is saved when the drive has been quiet for a while. If the sectors are the ones that the file has, only what
//      changed is written. If not (it has been formatted as something else) a .dsk is made again, as an extended one. An .img can't
//      keep that. (The tracks are from trs-80's trs80_disk.c.)
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "microbee_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define TRACK_SIZE      (6250)
#define MOST_DATA       (4 * 1024 * 1024)
#define SAVE_FRAMES     (60)                                                        // After it is quiet
#define MOST_SECTORS    (29)                                                        // On a track : what a .dsk's list has room for
#define HEADER          (256)                                                       // A .dsk's, and each of its tracks'
#define LIST            (0x18)                                                      // Where a track's list is : 8 bytes for each
#define SECTORS         (10)                                                        // The MicroBee's own
#define SECTOR_SIZE     (512)

enum { DSK,EXTENDED,IMG };

typedef struct { int kind,first,later; } LAYOUT;                                    // .img : the first sector's number, on two tracks and then the rest
typedef struct { uint8_t id[4],mark;bool isBad;const uint8_t *data;int size,at; } SECTOR; // Where its data is, and in a file how far into the track

static char where[BEE_DRIVES][FS_MAXFILENAMESIZE+1];
static LAYOUT layout[BEE_DRIVES];

const char *DSKWhere(int drive) { return where[drive]; }
bool KEEPINRAM(DSKIsBusy)(void) { return bee.fdc.disk[bee.fdc.drive].data != NULL && FDCIsBusy(&bee.fdc); }

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    #endif
}

// *******************************************************************************************
//
//                                          Tracks
//
// *******************************************************************************************

static uint8_t *_Track(const FDCDISK *d,int track,int side) { return d->data + (side * d->tracks + track) * d->trackSize; }

static uint8_t *_Fill(uint8_t *p,uint8_t d,int count) { memset(p,d,count);return p + count; }

static uint16_t _CRC(const uint8_t *from,const uint8_t *to) {
    uint16_t crc = 0xFFFF;
    for (;from < to;from++) {
        crc ^= *from << 8;
        for (int i = 0;i < 8;i++) crc = (crc & 0x8000) ? (crc << 1) ^ 0x1021 : crc << 1;
    }
    return crc;
}

static uint8_t *_EndBlock(const uint8_t *from,uint8_t *p,bool isBad) {              // Its CRC, from its mark
    const uint16_t crc = _CRC(from,p) ^ (isBad ? 0xFFFF : 0);
    *p++ = crc >> 8;*p++ = crc;
    return p;
}

/**
 * @brief      Make a track, with the gaps that fit.
 */
static bool _MakeTrack(FDCDISK *d,int track,int side,const SECTOR *s,int count,bool isSingle) {
    const int size = isSingle ? d->trackSize / 2 : d->trackSize,zeros = isSingle ? 6 : 12,marks = isSingle ? 0 : 3,after = isSingle ? 11 : 22;
    const uint8_t fill = isSingle ? 0xFF : 0x4E;
    int used = 16;
    for (int i = 0;i < count;i++) used += 2 * (zeros + marks + 1 + 2) + 4 + after + s[i].size;
    int gap = (count == 0) ? 0 : (size - used) / count;
    if (count != 0 && gap < 1) return false;
    if (gap > (isSingle ? 20 : 40)) gap = isSingle ? 20 : 40;
    uint8_t *start = _Track(d,track,side),*p = _Fill(start,fill,16),*from;
    d->singles[side][track] = isSingle;
    for (int i = 0;i < count;i++,s++) {
        p = _Fill(p,0,zeros);from = p;p = _Fill(p,0xA1,marks);
        *p++ = 0xFE;memcpy(p,s->id,4);
        p = _EndBlock(from,p + 4,false);
        p = _Fill(p,fill,after);p = _Fill(p,0,zeros);from = p;p = _Fill(p,0xA1,marks);
        *p++ = s->mark;memcpy(p,s->data,s->size);
        p = _EndBlock(from,p + s->size,s->isBad);
        p = _Fill(p,fill,gap);
    }
    _Fill(p,fill,start + size - p);
    return true;
}

/**
 * @brief      Find the sectors in a track.
 *
 * @param      ids  Where the $FE of each ID is
 */
static int _ReadTrack(const FDCDISK *d,int track,int side,SECTOR *s,int *ids) {
    const bool isSingle = d->singles[side][track];
    const uint8_t *b = _Track(d,track,side);
    const int size = isSingle ? d->trackSize / 2 : d->trackSize,before = isSingle ? 0 : 3;
    int count = 0;
    bool hasID = false;
    for (int i = 2;i + before + 7 <= size && count < MOST_SECTORS;i++) {
        const bool isMark = isSingle ? b[i - 1] == 0 && b[i - 2] == 0 : b[i] == 0xA1 && b[i + 1] == 0xA1 && b[i + 2] == 0xA1;
        if (!isMark) continue;
        const uint8_t *p = b + i + before;
        if (*p == 0xFE && _CRC(b + i,p + 7) == 0) {
            if (hasID) count++;                                                     // (One without any data)
            if (count == MOST_SECTORS) break;
            memcpy(s[count].id,p + 1,4);
            s[count].data = NULL;s[count].size = 128 << (p[4] & 3);
            ids[count] = p - b;hasID = true;
            i += before + 6;
        } else if (hasID && *p >= 0xF8 && *p <= 0xFB && i + before + 1 + s[count].size + 2 <= size) {
            const uint8_t *end = p + 1 + s[count].size;
            s[count].mark = *p;s[count].data = p + 1;
            s[count].isBad = _CRC(b + i,end + 2) != 0;
            count++;hasID = false;
            i = end + 1 - b;
        }
    }
    return hasID ? count + 1 : count;
}

// *******************************************************************************************
//
//                                         Reading files
//
// *******************************************************************************************

static bool _Start(FDCDISK *d,int tracks,int sides) {
    d->tracks = tracks;d->sides = sides;d->trackSize = TRACK_SIZE;d->isMixed = true;
    if (tracks < 1 || tracks > FDC_MOST_TRACKS || sides < 1 || sides > 2) return false;
    d->data = _Allocate(tracks * sides * TRACK_SIZE);
    return d->data != NULL;
}

static int _KindOf(const uint8_t *file) {
    return (memcmp(file,"MV - CPC",8) == 0) ? DSK : (memcmp(file,"EXTENDED",8) == 0) ? EXTENDED : IMG;
}

/**
 * @return     Where a track is in a .dsk, from its header. The next one's is where this one ends
 */
static int _Where(const uint8_t *header,int n) {
    if (_KindOf(header) == DSK) return HEADER + n * (header[0x32] | (header[0x33] << 8));
    int at = HEADER;
    for (int i = 0;i < n;i++) at += header[0x34 + i] << 8;
    return at;
}

/**
 * @brief      Read a track's list.
 *
 * @param[in]  data  Where its data is, or NULL
 *
 * @return     How many sectors it has
 */
static int _ReadList(const uint8_t *list,bool isExtended,const uint8_t *data,SECTOR *s) {
    const int count = (list[0x15] > MOST_SECTORS) ? MOST_SECTORS : list[0x15];
    int at = 0;
    for (int i = 0;i < count;i++) {
        const uint8_t *e = list + LIST + i * 8;
        const int size = 128 << (e[3] & 3),has = isExtended ? e[6] | (e[7] << 8) : 128 << (list[0x14] & 7);
        s[i] = (SECTOR){ { e[0],e[1],e[2],e[3] },(e[5] & 0x40) ? 0xF8 : 0xFB,(e[5] & 0x20) != 0,(data == NULL) ? NULL : data + at,size,at };
        at += has;
    }
    return count;
}

static bool _ReadDSK(FDCDISK *d,const uint8_t *file,int size) {
    const bool isExtended = _KindOf(file) == EXTENDED;
    if (!_Start(d,file[0x30],file[0x31])) return false;
    for (int n = 0;n < d->tracks * d->sides;n++) {
        SECTOR s[MOST_SECTORS];
        const int at = _Where(file,n),end = _Where(file,n + 1);
        int count = 0;
        if (end - at > HEADER && end <= size && memcmp(file + at,"Track-Info",10) == 0) count = _ReadList(file + at,isExtended,file + at + HEADER,s);
        while (count > 0 && s[count - 1].data + s[count - 1].size > file + end) count--; // (Some are cut short.)
        if (!_MakeTrack(d,n / d->sides,n % d->sides,s,count,false)) return false;
    }
    return true;
}

static void _MakeList(const LAYOUT *l,int track,int side,const uint8_t *data,SECTOR *s) {
    for (int i = 0;i < SECTORS;i++)
        s[i] = (SECTOR){ { track,side,((track < 2) ? l->first : l->later) + i,2 },0xFB,false,(data == NULL) ? NULL : data + i * SECTOR_SIZE,SECTOR_SIZE,i * SECTOR_SIZE };
}

/**
 * @brief      400K is 40 tracks of two sides, and 800K is 80. The 400K ones number their sectors from 1, and have all of side 0, then all
 *             of side 1. No 800K one has been seen, so what it has is a guess : both sides of each track, as others' emulators have.
 */
static int _InIMG(const FDCDISK *d,int track,int side) {
    return ((d->tracks == 40) ? side * d->tracks + track : track * 2 + side) * SECTORS * SECTOR_SIZE;
}

static bool _ReadIMG(FDCDISK *d,const uint8_t *file,int size,LAYOUT *l) {
    const int each = SECTORS * SECTOR_SIZE,tracks = size / each;
    if (size % each != 0 || (tracks != 80 && tracks != 160)) return false;
    l->first = 1;l->later = (tracks == 80) ? 1 : 21;
    if (!_Start(d,tracks / 2,2)) return false;
    for (int n = 0;n < tracks;n++) {
        SECTOR s[SECTORS];
        _MakeList(l,n / 2,n % 2,file + _InIMG(d,n / 2,n % 2),s);
        if (!_MakeTrack(d,n / 2,n % 2,s,SECTORS,false)) return false;
    }
    return true;
}

// *******************************************************************************************
//
//                                         Writing files
//
// *******************************************************************************************

/**
 * @brief      Write the sectors of a track that has changed, where the file has them.
 *
 * @param[in]  header  A .dsk's
 *
 * @return     false if they aren't the ones that it has.
 */
static bool _SaveTrack(FDCDISK *d,int32_t h,const LAYOUT *l,const uint8_t *header,int n) {
    static uint8_t list[HEADER];
    SECTOR has[MOST_SECTORS],s[MOST_SECTORS];
    int ids[MOST_SECTORS],at = _InIMG(d,n / d->sides,n % d->sides),wanted = SECTORS;
    const int track = n / d->sides,side = n % d->sides,count = _ReadTrack(d,track,side,s,ids);
    if (l->kind == IMG) _MakeList(l,track,side,NULL,has);
    else {
        at = _Where(header,n) + HEADER;
        if (FSSeek(h,at - HEADER) < 0 || FSRead(h,list,HEADER) != HEADER || memcmp(list,"Track-Info",10) != 0) return false;
        wanted = _ReadList(list,l->kind == EXTENDED,NULL,has);
    }
    if (count != wanted) return false;
    for (int i = 0;i < count;i++) {
        int k = 0;
        while (k < wanted && memcmp(has[k].id,s[i].id,4) != 0) k++;
        if (k == wanted || s[i].data == NULL || s[i].isBad != has[k].isBad) return false;
        if (FSSeek(h,at + has[k].at) < 0 || FSWrite(h,(void *)s[i].data,s[i].size) != s[i].size) return false;
    }
    return true;
}

/**
 * @brief      Make the whole file, as an extended .dsk.
 */
static bool _SaveExtended(FDCDISK *d,int32_t h) {
    static uint8_t header[HEADER];
    memset(header,0,HEADER);
    memcpy(header,"EXTENDED CPC DSK File\r\nDisk-Info\r\n",34);memcpy(header + 0x22,"microbee",8);
    header[0x30] = d->tracks;header[0x31] = d->sides;
    bool ok = FSSeek(h,0) >= 0 && FSWrite(h,header,HEADER) == HEADER;
    int size = HEADER;
    for (int n = 0;n < d->tracks * d->sides && ok;n++) {
        static uint8_t list[HEADER];
        SECTOR s[MOST_SECTORS];
        int ids[MOST_SECTORS],length = 0;
        const int count = _ReadTrack(d,n / d->sides,n % d->sides,s,ids);
        memset(list,0,HEADER);
        memcpy(list,"Track-Info\r\n",12);
        list[0x10] = n / d->sides;list[0x11] = n % d->sides;list[0x14] = 2;list[0x16] = 0x4E;list[0x17] = 0xE5;
        for (int i = 0;i < count;i++) {
            if (s[i].data == NULL) continue;
            uint8_t *e = list + LIST + list[0x15]++ * 8;
            memcpy(e,s[i].id,4);
            e[4] = e[5] = s[i].isBad ? 0x20 : 0;if (s[i].mark == 0xF8) e[5] |= 0x40;
            e[6] = s[i].size;e[7] = s[i].size >> 8;
            length += s[i].size;
        }
        if (list[0x15] == 0) continue;                                              // (Nothing on it : its length is 0.)
        header[0x34 + n] = (HEADER + length + 255) >> 8;
        ok = FSWrite(h,list,HEADER) == HEADER;
        for (int i = 0;i < count && ok;i++) if (s[i].data != NULL) ok = FSWrite(h,(void *)s[i].data,s[i].size) == s[i].size;
        size += HEADER + length;
        const int more = (header[0x34 + n] << 8) - HEADER - length;                 // Up to the next 256
        if (more > 0) { memset(list,0,HEADER);ok = ok && FSWrite(h,list,more) == more;size += more; }
    }
    return ok && FSSetSize(h,size) >= 0 && FSSeek(h,0) >= 0 && FSWrite(h,header,HEADER) == HEADER;
}

static bool _SaveChanged(FDCDISK *d,int32_t h,LAYOUT *l) {
    static uint8_t header[HEADER];
    if (l->kind != IMG && FSRead(h,header,HEADER) != HEADER) return false;
    for (int n = 0;n < d->tracks * d->sides;n++) {
        if (!d->isChanged[n % d->sides][n / d->sides] || _SaveTrack(d,h,l,header,n)) continue;
        if (l->kind == IMG) return false;
        l->kind = EXTENDED;
        return _SaveExtended(d,h);
    }
    return true;
}

static void _Save(int drive) {
    FDCDISK *d = &bee.fdc.disk[drive];
    if (d->data == NULL) return;
    bool isChanged = false;
    for (int i = 0;i < d->tracks * d->sides;i++) isChanged |= d->isChanged[i % d->sides][i / d->sides];
    if (!isChanged) return;
    const int32_t h = STGIsAvailable() ? FSOpenMode(where[drive],FSMODE_READ | FSMODE_WRITE) : -1;
    const bool ok = h >= 0 && _SaveChanged(d,h,&layout[drive]);
    if (h >= 0) FSClose(h);
    if (!ok) LOG("Not everything could be written to %s",where[drive]);
    memset(d->isChanged,0,sizeof(d->isChanged));
}

/**
 * @brief      Make an empty disk's file : 80 tracks and two sides, formatted as DS84, which is what the later MicroBees have.
 */
bool DSKCreate(const char *name) {
    static uint8_t block[HEADER + SECTORS * SECTOR_SIZE];
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_CREATE | FSMODE_WRITE) : -1;
    memset(block,0,HEADER);
    memcpy(block,"MV - CPCEMU Disk-File\r\nDisk-Info\r\n",34);
    block[0x30] = 80;block[0x31] = 2;block[0x32] = sizeof(block) & 0xFF;block[0x33] = sizeof(block) >> 8;
    bool ok = h >= 0 && FSWrite(h,block,HEADER) == HEADER;
    for (int n = 0;n < 160 && ok;n++) {
        memset(block,0,HEADER);memset(block + HEADER,0xE5,SECTORS * SECTOR_SIZE);
        memcpy(block,"Track-Info\r\n",12);
        block[0x10] = n / 2;block[0x11] = n % 2;block[0x14] = 2;block[0x15] = SECTORS;block[0x16] = 0x4E;block[0x17] = 0xE5;
        for (int i = 0;i < SECTORS;i++) { uint8_t *e = block + LIST + i * 8;e[0] = n / 2;e[1] = n % 2;e[2] = i + 1;e[3] = 2; }
        ok = FSWrite(h,block,sizeof(block)) == sizeof(block);
    }
    if (h >= 0) ok = FSClose(h) >= 0 && ok;
    return ok;
}

// *******************************************************************************************
//
//                                         In the drives
//
// *******************************************************************************************

bool DSKInsertData(int drive,const char *name,const uint8_t *data,int size) {
    FDC *f = &bee.fdc;
    FDCDISK new = { NULL };
    LAYOUT l = { DSK };
    if (name[0] != '\0') {
        if (size < 2 * HEADER) return false;
        l.kind = _KindOf(data);
        if (!((l.kind == IMG) ? _ReadIMG(&new,data,size,&l) : _ReadDSK(&new,data,size))) { free(new.data);return false; }
    }
    _Save(drive);
    if (f->drive == drive && FDCIsBusy(f)) FDCReset(f);                             // (It has a pointer to the old one.)
    free(f->disk[drive].data);
    f->disk[drive] = new;
    layout[drive] = l;
    snprintf(where[drive],sizeof(where[drive]),"%s",name);
    return true;
}

bool DSKInsert(int drive,const char *name) {
    if (name[0] == '\0') return DSKInsertData(drive,"",NULL,0);
    _Save(drive);                                                                   // (It may be the same one.)
    const int32_t h = STGIsAvailable() ? FSOpenMode((char *)name,FSMODE_READ) : -1;
    if (h < 0) return false;
    const int32_t size = FSSize(h);
    uint8_t *data = (size > 0 && size <= MOST_DATA) ? _Allocate(size) : NULL;
    const bool ok = data != NULL && FSRead(h,data,size) == size;
    FSClose(h);
    const bool isIn = ok && DSKInsertData(drive,name,data,size);
    free(data);
    FSOBJECTINFO info;
    if (isIn && FSStatus((char *)name,&info) == 0 && info.isProtected) bee.fdc.disk[drive].isProtected = true;
    return isIn;
}

void DSKUpdate(void) {
    static int quiet = 0;
    quiet = FDCIsBusy(&bee.fdc) ? 0 : quiet + 1;
    if (quiet == SAVE_FRAMES) DSKSave();
}
void DSKSave(void) { for (int i = 0;i < BEE_DRIVES;i++) _Save(i); }

void DSKReset(void) { DSKSave();bee.fdc.isFM = true;FDCReset(&bee.fdc); }
