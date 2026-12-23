/*
 * MI (memory), FX/MTX (fixed point math) and FS (ROM file system) replacements.
 */
#include <errno.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ntr_shim.h"

/* MI ------------------------------------------------------------------------ */

/* The SDK's MI_Cpu* functions are inline wrappers (mi/memory.h) around these
 * routines, which the SDK writes in assembly. */
void MI_CpuCopy8(const void *src, void *dest, u32 size) { memmove(dest, src, size); }
void MI_CpuFill8(void *dest, u8 data, u32 size) { memset(dest, data, size); }
void MIi_CpuCopy16(const void *srcp, void *destp, u32 size) { memmove(destp, srcp, size & ~1u); }
void MIi_CpuCopy32(const void *srcp, void *destp, u32 size) { memmove(destp, srcp, size & ~3u); }
void MIi_CpuCopyFast(const void *srcp, void *destp, u32 size) { memmove(destp, srcp, size & ~3u); }

void MIi_CpuClear16(u16 data, void *destp, u32 size)
{
    u16 *d = destp;
    for (u32 i = 0; i < size / 2; i++) {
        d[i] = data;
    }
}

void MIi_CpuClear32(u32 data, void *destp, u32 size)
{
    u32 *d = destp;
    for (u32 i = 0; i < size / 4; i++) {
        d[i] = data;
    }
}

void MIi_CpuClearFast(u32 data, void *destp, u32 size) { MIi_CpuClear32(data, destp, size); }

void MIi_CpuSend16(const void *srcp, volatile void *destp, u32 size)
{
    const u16 *s = srcp;
    for (u32 i = 0; i < size / 2; i++) {
        *(volatile u16 *)destp = s[i];
    }
}

void MI_Copy16B(const void *pSrc, void *pDest) { memmove(pDest, pSrc, 16); }
void MI_Copy32B(const void *pSrc, void *pDest) { memmove(pDest, pSrc, 32); }
void MI_Copy36B(const void *pSrc, void *pDest) { memmove(pDest, pSrc, 36); }
void MI_Copy48B(const void *pSrc, void *pDest) { memmove(pDest, pSrc, 48); }
void MI_Copy64B(const void *pSrc, void *pDest) { memmove(pDest, pSrc, 64); }
void MI_Copy128B(const void *pSrc, void *pDest) { memmove(pDest, pSrc, 128); }
void MI_Zero32B(void *pDest) { memset(pDest, 0, 32); }
void MI_Zero36B(void *pDest) { memset(pDest, 0, 36); }
void MI_Zero48B(void *pDest) { memset(pDest, 0, 48); }
void MI_Zero64B(void *pDest) { memset(pDest, 0, 64); }

/* Time in file reads and decompression (NtrHost_Ticks units), for profiling. */
u64 gNtrFsTicks, gNtrLzTicks;

static void UncompressLZ8(const void *src, void *dest);

/* Nintendo LZ77 (type 0x10). */
void MI_UncompressLZ8(const void *src, void *dest)
{
    u64 t0 = NtrHost_Ticks();
    UncompressLZ8(src, dest);
    gNtrLzTicks += NtrHost_Ticks() - t0;
}

static void UncompressLZ8(const void *src, void *dest)
{
    const u8 *s = src;
    u8 *d = dest;
    u32 remaining = MI_GetUncompressedSize(src);
    s += 4;

    while (remaining > 0) {
        u8 flags = *s++;
        for (int bit = 0; bit < 8 && remaining > 0; bit++, flags <<= 1) {
            if (flags & 0x80) {
                u32 len = (s[0] >> 4) + 3;
                u32 disp = (((s[0] & 0xf) << 8) | s[1]) + 1;
                s += 2;
                if (len > remaining) {
                    len = remaining;
                }
                remaining -= len;
                while (len--) {
                    *d = *(d - disp);
                    d++;
                }
            } else {
                *d++ = *s++;
                remaining--;
            }
        }
    }
}

/* CP: hardware divider and square root ----------------------------------------- */

/* Register offsets: DIVCNT 0x280, DIV_NUMER 0x290, DIV_DENOM 0x298,
 * DIV_RESULT 0x2A0, DIVREM_RESULT 0x2A8, SQRTCNT 0x2B0, SQRT_RESULT 0x2B4,
 * SQRT_PARAM 0x2B8. Results are produced when their address is taken for a read. */
static void Divide(void)
{
    int mode = NTR_IO16(0x280) & 3;
    s64 numer = *(s64 *)&gNtrIoRegs[0x290];
    s64 denom = *(s64 *)&gNtrIoRegs[0x298];
    s64 n = mode == 0 ? (s64)(s32)numer : numer;
    s64 d = mode >= 2 ? denom : (s64)(s32)denom;
    s64 q, r;

    if (d == 0) {
        /* The divider's result for a zero divisor. */
        q = n < 0 ? 1 : -1;
        r = n;
        if (mode == 0) {
            q = (s64)((u64)q ^ 0xffffffff00000000ull);
        }
    } else if (n == INT64_MIN && d == -1) {
        q = n;
        r = 0;
    } else {
        q = n / d;
        r = n % d;
    }
    *(s64 *)&gNtrIoRegs[0x2a0] = q;
    *(s64 *)&gNtrIoRegs[0x2a8] = r;
}

u32 NtrCp_DivResultAddr(void)
{
    Divide();
    return (u32)&gNtrIoRegs[0x2a0];
}

u32 NtrCp_DivRemResultAddr(void)
{
    Divide();
    return (u32)&gNtrIoRegs[0x2a8];
}

u32 NtrCp_SqrtResultAddr(void)
{
    u64 v = (NTR_IO16(0x2b0) & 1) ? *(u64 *)&gNtrIoRegs[0x2b8] : *(u32 *)&gNtrIoRegs[0x2b8];
    u64 r = 0, bit = (u64)1 << 62;
    while (bit > v) {
        bit >>= 2;
    }
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    NTR_IO32(0x2b4) = (u32)r;
    return (u32)&gNtrIoRegs[0x2b4];
}

/* OS ------------------------------------------------------------------------ */

void *OS_AllocFromHeap(OSArenaId id, OSHeapHandle heap, u32 size)
{
    (void)id;
    (void)heap;
    return malloc(size);
}

void OS_FreeToHeap(OSArenaId id, OSHeapHandle heap, void *ptr)
{
    (void)id;
    (void)heap;
    free(ptr);
}

/* SDK_FINALROM panics (OS_Panic and friends) end up here. */
void HgDbg(const char *s);
void OS_Terminate(void)
{
    HgDbg("OS_Terminate");
    fprintf(stderr, "OS_Terminate: the game stopped on a fatal error\n");
    abort();
}

/* FS --------------------------------------------------------------------- */

static char sRoot[256] = "romfs";

void NtrFS_SetRoot(const char *root)
{
    snprintf(sRoot, sizeof(sRoot), "%s", root);
}

size_t Ntr_ReadPieces(void *dst, size_t len, FILE *f)
{
    size_t done = 0;
    while (done < len) {
        size_t n = len - done < NTR_FILE_PIECE ? len - done : NTR_FILE_PIECE;
        size_t got = fread((u8 *)dst + done, 1, n, f);
        done += got;
        if (got != n) {
            break;
        }
    }
    return done;
}

size_t Ntr_WritePieces(const void *src, size_t len, FILE *f)
{
    size_t done = 0;
    while (done < len) {
        size_t n = len - done < NTR_FILE_PIECE ? len - done : NTR_FILE_PIECE;
        size_t put = fwrite((const u8 *)src + done, 1, n, f);
        done += put;
        if (put != n) {
            break;
        }
    }
    return done;
}

void FS_Init(u32 default_dma_no)
{
    (void)default_dma_no;
}

void FS_InitFile(FSFile *file)
{
    file->handle = NULL;
    file->size = 0;
    file->pos = 0;
    file->block = NULL;
}

/* Files of the extracted ROM stay open once opened, and reads go through a
 * cache of FS_BLOCK_SIZE blocks (least recently used ones are dropped): the
 * game opens its archives and reads small pieces of them all the time, which
 * on the 3DS would each be a request to the SD card. Blocks are filled
 * FS_PIECE_SIZE at a time, as the game reads them: in the Azahar emulator a
 * request of up to 8KB takes about a millisecond, a bigger one at least a
 * frame (it completes at the next frame). Reads of FS_DIRECT_MIN and more go
 * straight to the destination, as one request (about 10MB/s). */
#define FS_BLOCK_SIZE 0x4000 /* small, so scattered reads leave little of a block unused */
#define FS_PIECE_SIZE 0x2000
#define FS_DIRECT_MIN 0x18000
#define FS_MAX_FILES 400

typedef struct FsEntry {
    char path[128];
    FILE *f; /* opened when the game first opens the file */
    u32 size;
} FsEntry;

typedef struct FsBlock {
    int entry; /* -1: free */
    u32 index;
    u32 length;
    u32 lastUse;
    u32 pieces; /* the pieces read in so far, a bit each */
    int next; /* the next block in its hash bucket, -1 at the end */
#ifdef PORT_FRAMELOG
    u32 ahead; /* las piezas leidas por adelantado que el juego aun no ha usado */
    BOOL used; /* el juego ha leido algo de el */
#endif
    u8 *data;
} FsBlock;

static FsEntry sFiles[FS_MAX_FILES];
static int sNumFiles;
static FsBlock *sBlocks;
static int sNumBlocks, sBlocksUsed;
static int *sBuckets; /* the first block of each hash bucket, by (file, block index) */
static u32 sBucketMask;
static u32 sFsClock;
static u32 sCacheBytes = 16u << 20;

/* The cache is shared with a prefetching thread when the frontend runs one
 * (NtrFS_Prefetch): these then lock it. */
static void (*sFsLock)(void), (*sFsUnlock)(void);

void NtrFS_SetLock(void (*lock)(void), void (*unlock)(void))
{
    sFsLock = lock;
    sFsUnlock = unlock;
}

#ifdef PORT_FRAMELOG
/* Vigilante: la funcion que llamo a la de FS que toma el cerrojo (Lock se integra en ella), para la marca lock_fs. */
void *gNtrFsLockCaller;
#endif

static inline __attribute__((always_inline)) void Lock(void)
{
    if (sFsLock != NULL) {
#ifdef PORT_FRAMELOG
        gNtrFsLockCaller = __builtin_return_address(0);
#endif
        sFsLock();
    }
}

static inline void Unlock(void)
{
    if (sFsUnlock != NULL) {
        sFsUnlock();
    }
}
u32 gNtrFsHostReads, gNtrFsHostBytes;
/* Problems, for diagnosis over the emulator's RPC: files the game could not
 * open, reads that came back short, the last errno and path of either, and
 * how many files the game has open. */
struct {
    u32 openFailures, shortReads, lastErrno, openFiles;
    char lastPath[128];
} gNtrFsTrouble;

static void NoteTrouble(u32 *counter, const char *path)
{
    (*counter)++;
    gNtrFsTrouble.lastErrno = (u32)errno;
    snprintf(gNtrFsTrouble.lastPath, sizeof(gNtrFsTrouble.lastPath), "%s", path);
}
u32 gNtrFsGameOpens, gNtrFsGameReads; /* what the game asked for */

#ifdef PORT_FRAMELOG
/* diag8: lo que el juego lee en el frame en curso (ntr_fsdiag.h). FSD(...) solo existe en el build de diagnostico. */
#include "ntr_fsdiag.h"
#define FSD(...) __VA_ARGS__
static NtrFsDiagFrame sFsd;
uint32_t gNtrFsFrameNo, gNtrFsSlowFrame[24];

void NtrFS_DiagTake(NtrFsDiagFrame *out)
{
    *out = sFsd;
    memset(&sFsd, 0, sizeof(sFsd));
}

static NtrFsDiagCache sFsdCache;
static BOOL sFsdAheadBlock; /* el bloque que se va a pedir a GetBlock solo trae lectura anticipada */
static u32 sFsdGone[1024]; /* los ultimos bloques expulsados: archivo, bloque y si fue por lectura anticipada (bit 0) */

static u32 FsdPieceBytes(const FsBlock *b, u32 bits)
{
    u32 bytes = 0;
    for (u32 q = 0; q * FS_PIECE_SIZE < b->length; q++) {
        if (bits & (1u << q)) {
            bytes += b->length - q * FS_PIECE_SIZE < FS_PIECE_SIZE ? b->length - q * FS_PIECE_SIZE : FS_PIECE_SIZE;
        }
    }
    return bytes;
}

/* GetBlock mete el bloque (entry, index) en el lugar de `victim` (que puede estar libre). */
static void FsdNoteBlock(const FsBlock *victim, int entry, u32 index)
{
    u32 key = (u32)(entry + 1) << 20 | index << 1, *gone = &sFsdGone[(key * 0x9e3779b1u) >> 22];
    if ((*gone & ~1u) == key) {
        if (!sFsdAheadBlock) {
            sFsd.reread++;
            sFsdCache.refaults++;
            sFsdCache.refaultsAhead += *gone & 1;
        }
        *gone = 0;
    }
    if (victim->entry >= 0) {
        sFsd.evicted++;
        sFsdCache.evictions++;
        sFsdCache.evictAhead += sFsdAheadBlock != FALSE;
        sFsdCache.evictUsed += victim->used != FALSE;
        sFsdCache.aheadLost += FsdPieceBytes(victim, victim->ahead);
        key = (u32)(victim->entry + 1) << 20 | victim->index << 1;
        sFsdGone[(key * 0x9e3779b1u) >> 22] = key | (sFsdAheadBlock != FALSE);
    }
}

/* El juego lee las piezas `bits` de un bloque. */
static void FsdNoteUse(FsBlock *b, u32 bits)
{
    b->used = TRUE;
    if (b->ahead & bits) {
        sFsdCache.aheadUsed += FsdPieceBytes(b, b->ahead & bits);
        b->ahead &= ~bits;
    }
}

static void FsdNoteRead(int entry, u32 asked, u32 got, u32 sd, u64 lockTk, u64 readTk)
{
    sFsd.reads++;
    sFsd.bytesAsked += asked, sFsd.bytesGot += got, sFsd.bytesSd += sd;
    sFsd.lockTk += lockTk, sFsd.readTk += lockTk + readTk;
    NtrFsDiagFile *d = NULL;
    for (u32 k = 0; k < sFsd.nFiles; k++) {
        if (sFsd.file[k].entry == entry) {
            d = &sFsd.file[k];
        }
    }
    if (d == NULL && sFsd.nFiles < NTR_FSD_FILES) {
        d = &sFsd.file[sFsd.nFiles++];
        d->entry = entry;
    }
    if (d == NULL) {
        d = &sFsd.other;
        d->entry = -1;
    }
    d->reads++, d->bytesAsked += asked, d->bytesSd += sd, d->ticks += readTk;
}
#else
#define FSD(...)
#endif

void NtrFS_SetCacheSize(u32 bytes)
{
    if (sBlocks == NULL) {
        sCacheBytes = bytes;
    }
}

/* The blocks' memory, in one piece taken at the start: allocated block by
 * block, interleaved with the game's allocations, it fragmented the heap
 * until a big allocation of the game's failed. */
static u8 *sBlockMemory;

/* fs_directo (settings.txt, 0 por defecto): las lecturas del juego van a la SD en una sola peticion por tramo
 * (fread sin bufer: una FSFILE_Read) en vez de en trozos de NTR_FILE_PIECE (ReadFileDirect). Con 0, todo como antes. */
#define FS_RUN_PIECES 32u /* lo mas que se lee de una vez hacia la cache: 256 KB */
#define FS_BLOCK_PIECES (FS_BLOCK_SIZE / FS_PIECE_SIZE)
static int sFsDirect;
#define FS_SMALL_FILE (FS_RUN_PIECES * FS_PIECE_SIZE) /* los archivos de hasta este tamano se leen enteros */
static u32 sWindowPieces = 8; /* fs_ventana: 64 KB */
static u8 *sStage; /* donde cae cada peticion, que luego se reparte entre sus bloques; solo con fs_directo */

void NtrFS_SetDirect(int on)
{
    sFsDirect = on != 0;
}

void NtrFS_SetWindow(int kb)
{
    kb = kb == 8 || kb == 32 || kb == 128 ? kb : 64;
    sWindowPieces = (u32)kb * 1024 / FS_PIECE_SIZE;
}

/* FALSE si no hay memoria para sStage: entonces se lee como con fs_directo=0. */
static BOOL DirectReady(void)
{
    if (sFsDirect && sStage == NULL && (sStage = malloc(FS_RUN_PIECES * FS_PIECE_SIZE)) == NULL) {
        sFsDirect = 0;
    }
    return sFsDirect;
}

static void InitCache(void)
{
    if (sBlocks != NULL) {
        return;
    }
    DirectReady(); /* al principio, como sBlockMemory, para no partir el heap */
    sNumBlocks = (int)(sCacheBytes / FS_BLOCK_SIZE);
    sNumBlocks = sNumBlocks < 4 ? 4 : sNumBlocks;
    while ((sBlockMemory = malloc((size_t)sNumBlocks * FS_BLOCK_SIZE)) == NULL && sNumBlocks > 4) {
        sNumBlocks /= 2;
    }
    sBlocks = calloc((size_t)sNumBlocks, sizeof(FsBlock));
    u32 buckets = 1;
    while (buckets < 2u * (u32)sNumBlocks) {
        buckets <<= 1;
    }
    sBuckets = malloc(buckets * sizeof(int));
    sBucketMask = buckets - 1;
    for (u32 i = 0; i < buckets; i++) {
        sBuckets[i] = -1;
    }
    for (int b = 0; b < sNumBlocks; b++) {
        sBlocks[b].entry = -1;
        sBlocks[b].next = -1;
        sBlocks[b].data = sBlockMemory != NULL ? sBlockMemory + (size_t)b * FS_BLOCK_SIZE : NULL;
    }
}

static inline u32 BucketOf(int entry, u32 index)
{
    return ((u32)entry * 0x9e3779b1u ^ index * 0x85ebca77u) & sBucketMask;
}

static FsBlock *FindBlock(int entry, u32 index)
{
    for (int b = sBuckets[BucketOf(entry, index)]; b >= 0; b = sBlocks[b].next) {
        if (sBlocks[b].entry == entry && sBlocks[b].index == index) {
            return &sBlocks[b];
        }
    }
    return NULL;
}

/* Gives a block a new key (entry -1: free), moving it between buckets. */
static void Rekey(FsBlock *k, int entry, u32 index)
{
    int self = (int)(k - sBlocks);
    if (k->entry >= 0) {
        int *link = &sBuckets[BucketOf(k->entry, k->index)];
        while (*link != self) {
            link = &sBlocks[*link].next;
        }
        *link = k->next;
        sBlocksUsed--;
    }
    k->entry = entry;
    k->index = index;
    k->pieces = 0;
    FSD(k->ahead = 0; k->used = FALSE;)
    k->next = -1;
    if (entry >= 0) {
        u32 h = BucketOf(entry, index);
        k->next = sBuckets[h];
        sBuckets[h] = self;
        k->length = sFiles[entry].size - index * FS_BLOCK_SIZE < FS_BLOCK_SIZE ? sFiles[entry].size - index * FS_BLOCK_SIZE : FS_BLOCK_SIZE;
        sBlocksUsed++;
    }
}

static int OpenEntry(const char *path, BOOL forGame);

BOOL FS_OpenFile(FSFile *file, const char *path)
{
    Lock();
    int i = OpenEntry(path, TRUE);
    Unlock();
    if (i < 0) {
        return FALSE;
    }
    return FS_OpenFileFast(file, (FSFileID){ NULL, (u32)i });
}

BOOL FS_ConvertPathToFileID(FSFileID *id, const char *path)
{
    Lock();
    int i = OpenEntry(path, TRUE);
    Unlock();
    if (i < 0) {
        return FALSE;
    }
    id->arc = NULL;
    id->file_id = (u32)i;
    return TRUE;
}

/* The table entry of a ROM file, made the first time. The game's entries
 * keep the file open (the prefetching thread opens its own). */
static int OpenEntry(const char *path, BOOL forGame)
{
    gNtrFsGameOpens += forGame;
    FSD(sFsd.opens += forGame;)
    while (*path == '/') {
        path++;
    }
    int i;
    for (i = 0; i < sNumFiles && strcmp(sFiles[i].path, path) != 0; i++) {
    }
    if (i < sNumFiles && (sFiles[i].f != NULL || !forGame)) {
        return i;
    }
    char full[512];
    snprintf(full, sizeof(full), "%s/%s", sRoot, path);
    FSD(u64 tOpen = NtrHost_Ticks();)
    FILE *f = fopen(full, "rb");
    if (f == NULL || (i == sNumFiles && sNumFiles == FS_MAX_FILES) || strlen(path) >= sizeof(sFiles[0].path)) {
        if (forGame) {
            fprintf(stderr, "FS_OpenFile: cannot open %s\n", full);
            NoteTrouble(&gNtrFsTrouble.openFailures, full);
        }
        if (f != NULL) {
            fclose(f);
        }
        return -1;
    }
    setvbuf(f, NULL, _IONBF, 0); /* reads are whole pieces */
    fseek(f, 0, SEEK_END);
    u32 size = (u32)ftell(f);
    FSD(if (forGame) { sFsd.opensSd++; sFsd.openTk += NtrHost_Ticks() - tOpen; })
    if (!forGame) {
        fclose(f);
        f = NULL;
    } else {
        gNtrFsTrouble.openFiles++;
    }
    FsEntry *e = &sFiles[i];
    if (i == sNumFiles) {
        sNumFiles++;
        snprintf(e->path, sizeof(e->path), "%s", path);
    }
    e->f = f;
    e->size = size;
    return i;
}

BOOL FS_OpenFileFast(FSFile *file, FSFileID id)
{
    if (id.file_id >= (u32)sNumFiles) {
        return FALSE;
    }
    int i = (int)id.file_id;
    Lock();
    InitCache();
    if (sFiles[i].f == NULL) { /* an entry the prefetcher made: open it for the game */
        char path[sizeof(sFiles[0].path)];
        snprintf(path, sizeof(path), "%s", sFiles[i].path);
        i = OpenEntry(path, TRUE);
    }
    Unlock();
    if (i < 0) {
        return FALSE;
    }
    file->handle = &sFiles[i];
    file->size = sFiles[i].size;
    file->pos = 0;
    file->block = NULL;
    return TRUE;
}

BOOL FS_CloseFile(FSFile *file)
{
    file->handle = NULL; /* the file stays open for the next time */
    file->block = NULL;
    return TRUE;
}

BOOL FS_SeekFile(FSFile *file, s32 offset, FSSeekFileMode origin)
{
    if (file->handle == NULL) {
        return FALSE;
    }
    s64 base = origin == FS_SEEK_SET ? 0 : origin == FS_SEEK_CUR ? (s64)file->pos : (s64)file->size;
    s64 pos = base + offset;
    if (pos < 0 || pos > (s64)file->size) {
        return FALSE;
    }
    file->pos = (u32)pos;
    return TRUE;
}

/* Block `index` of a file, from the cache or else made empty (the least
 * recently used block gives way). */
static FsBlock *GetBlock(FsEntry *e, u32 index, FsBlock *hint)
{
    int entry = (int)(e - sFiles);
    FsBlock *k = hint != NULL && hint->entry == entry && hint->index == index ? hint : FindBlock(entry, index);
    if (k != NULL) {
        k->lastUse = ++sFsClock;
        return k;
    }
    FsBlock *victim = NULL;
    for (int b = 0; b < sNumBlocks; b++) {
        k = &sBlocks[b];
        if (victim == NULL || k->entry < 0 || (victim->entry >= 0 && k->lastUse < victim->lastUse)) {
            victim = k;
            if (k->entry < 0) {
                break;
            }
        }
    }
    if (victim->data == NULL) {
        victim->data = malloc(FS_BLOCK_SIZE);
        if (victim->data == NULL) {
            return NULL;
        }
    }
    FSD(FsdNoteBlock(victim, entry, index);)
    Rekey(victim, entry, index);
    victim->lastUse = ++sFsClock;
    return victim;
}

/* Reads in the pieces of a block that bytes [from, to) of it lie in. */
static BOOL FillBlock(FsEntry *e, FsBlock *b, u32 from, u32 to)
{
    for (u32 p = from / FS_PIECE_SIZE; p * FS_PIECE_SIZE < to; p++) {
        if (b->pieces & (1u << p)) {
            FSD(sFsd.hits++;)
            continue;
        }
        u32 at = p * FS_PIECE_SIZE;
        u32 length = b->length - at < FS_PIECE_SIZE ? b->length - at : FS_PIECE_SIZE;
        FSD(u64 ts0 = NtrHost_Ticks();)
        fseek(e->f, (long)(b->index * FS_BLOCK_SIZE + at), SEEK_SET);
        FSD(u64 ts1 = NtrHost_Ticks();)
        size_t got = fread(b->data + at, 1, length, e->f);
        FSD(sFsd.seekTk += ts1 - ts0; sFsd.freadTk += NtrHost_Ticks() - ts1; sFsd.sdReads++; sFsd.misses++;)
#ifdef NTR_DEBUG_HOOKS
        if (getenv("PORT_FSLOG")) {
            printf("fs read %s block %u piece %u (%u bytes)\n", e->path, b->index, p, length);
        }
#endif
        gNtrFsHostReads++;
        gNtrFsHostBytes += (u32)got;
        if (got != length) {
            NoteTrouble(&gNtrFsTrouble.shortReads, e->path);
            return FALSE;
        }
        b->pieces |= 1u << p;
    }
    return TRUE;
}

static s32 ReadFile(FSFile *file, void *dest, s32 size);

/* Lecturas del juego que tardan mas de 20 ms (diagnostico: las vuelca framelog_sd.h en frames.txt). */
#define FS_SLOW_MAX 24
#define FS_SLOW_TICKS (268112ull * 20)
char gNtrFsSlowPath[FS_SLOW_MAX][48];
u32 gNtrFsSlowVal[FS_SLOW_MAX][5]; /* posicion, bytes pedidos, bytes leidos de la SD, espera del candado y lectura (0,1 ms) */
u32 gNtrFsSlowCount; /* todas desde el ultimo volcado; solo se guardan las FS_SLOW_MAX primeras */

s32 FS_ReadFile(FSFile *file, void *dest, s32 size)
{
    u64 t0 = NtrHost_Ticks();
    Lock();
    u64 t1 = NtrHost_Ticks();
    FsEntry *e = file->handle;
    u32 pos0 = file->pos, host0 = gNtrFsHostBytes;
    s32 n = ReadFile(file, dest, size);
    u32 host1 = gNtrFsHostBytes;
    Unlock();
    u64 t2 = NtrHost_Ticks();
    gNtrFsTicks += t2 - t0;
    FSD(if (e != NULL) { FsdNoteRead((int)(e - sFiles), (u32)size, n > 0 ? (u32)n : 0, host1 - host0, t1 - t0, t2 - t1); })
    if (t2 - t0 > FS_SLOW_TICKS && e != NULL) {
        u32 k = gNtrFsSlowCount++;
        if (k < FS_SLOW_MAX) {
            FSD(gNtrFsSlowFrame[k] = gNtrFsFrameNo;)
            size_t len = strlen(e->path);
            snprintf(gNtrFsSlowPath[k], sizeof(gNtrFsSlowPath[k]), "%s", e->path + (len > 47 ? len - 47 : 0));
            gNtrFsSlowVal[k][0] = pos0;
            gNtrFsSlowVal[k][1] = (u32)size;
            gNtrFsSlowVal[k][2] = host1 - host0;
            gNtrFsSlowVal[k][3] = (u32)((t1 - t0) / 26811);
            gNtrFsSlowVal[k][4] = (u32)((t2 - t1) / 26811);
        }
    }
    return n;
}

/* fs_directo --- */

static BOOL HavePiece(int entry, u32 p)
{
    const FsBlock *b = FindBlock(entry, p / FS_BLOCK_PIECES);
    return b != NULL && (b->pieces & (1u << (p % FS_BLOCK_PIECES)));
}

/* Lee las piezas [lo, hi) del archivo en sStage, en una peticion; devuelve cuantas llegaron enteras. */
static u32 ReadStage(FsEntry *e, u32 lo, u32 hi)
{
    u32 at = lo * FS_PIECE_SIZE;
    u32 end = hi * FS_PIECE_SIZE < e->size ? hi * FS_PIECE_SIZE : e->size;
    FSD(u64 ts0 = NtrHost_Ticks();)
    fseek(e->f, (long)at, SEEK_SET);
    FSD(u64 ts1 = NtrHost_Ticks();)
    size_t got = fread(sStage, 1, end - at, e->f);
    FSD(sFsd.seekTk += ts1 - ts0; sFsd.freadTk += NtrHost_Ticks() - ts1; sFsd.sdReads++;)
    gNtrFsHostReads++;
    gNtrFsHostBytes += (u32)got;
    if (got != end - at) {
        NoteTrouble(&gNtrFsTrouble.shortReads, e->path);
        return (u32)got / FS_PIECE_SIZE;
    }
    return hi - lo;
}

/* La pieza p falta: la lee, con las que faltan seguidas hasta `need` (el final de lo que pide el juego), en una sola
 * peticion aunque crucen bloques; y por delante y por detras, las que falten seguidas hasta completar ventanas
 * alineadas de fs_ventana KB, o el archivo entero si es pequeno. Nunca pasa por encima de una pieza ya cargada.
 * Devuelve la primera pieza que ya no se leyo, o 0 si no se pudo leer p. */
static u32 LoadRun(FsEntry *e, u32 p, u32 need)
{
    int entry = (int)(e - sFiles);
    /* Con la mitad de la cache como mucho, ningun bloque de la racha puede expulsar a otro de la misma racha. */
    u32 maxBlocks = (u32)sNumBlocks / 2;
    u32 lo = p, hi = p + 1;
#define FITS(l, h) ((h) - (l) <= FS_RUN_PIECES && ((h) - 1) / FS_BLOCK_PIECES - (l) / FS_BLOCK_PIECES < maxBlocks)
    while (hi < need && FITS(lo, hi + 1) && !HavePiece(entry, hi)) {
        hi++;
    }
    u32 last = (e->size + FS_PIECE_SIZE - 1) / FS_PIECE_SIZE;
    u32 from = 0, to = last;
    if (e->size > FS_SMALL_FILE) {
        from = p / sWindowPieces * sWindowPieces;
        to = ((need - 1) / sWindowPieces + 1) * sWindowPieces;
        to = to < last ? to : last;
    }
    while (hi < to && FITS(lo, hi + 1) && !HavePiece(entry, hi)) {
        hi++;
    }
    while (lo > from && FITS(lo - 1, hi) && !HavePiece(entry, lo - 1)) {
        lo--;
    }
#undef FITS
    hi = lo + ReadStage(e, lo, hi);
    if (hi <= p) { /* se quedo corta antes de p: se intenta solo p */
        lo = p;
        hi = p + ReadStage(e, p, p + 1);
        if (hi == p) {
            return 0;
        }
    }
    for (u32 i = lo / FS_BLOCK_PIECES; i <= (hi - 1) / FS_BLOCK_PIECES; i++) { /* los que ya estan, que no se vayan */
        FsBlock *b = FindBlock(entry, i);
        if (b != NULL) {
            b->lastUse = ++sFsClock;
        }
    }
    for (u32 q = lo; q < hi; q++) {
        /* ninguna pieza de este bloque es de las pedidas, [p, need): solo trae lectura anticipada */
        FSD(sFsdAheadBlock = q / FS_BLOCK_PIECES < p / FS_BLOCK_PIECES || q / FS_BLOCK_PIECES > (need - 1) / FS_BLOCK_PIECES;)
        FsBlock *b = GetBlock(e, q / FS_BLOCK_PIECES, NULL);
        FSD(sFsdAheadBlock = FALSE;)
        if (b == NULL) {
            return q > p ? q : 0;
        }
        u32 at = q * FS_PIECE_SIZE;
        u32 length = e->size - at < FS_PIECE_SIZE ? e->size - at : FS_PIECE_SIZE;
        memcpy(b->data + at % FS_BLOCK_SIZE, sStage + (q - lo) * FS_PIECE_SIZE, length);
        b->pieces |= 1u << (q % FS_BLOCK_PIECES);
        FSD(if (q < p || q >= need) { b->ahead |= 1u << (q % FS_BLOCK_PIECES); sFsd.ahead++; sFsdCache.aheadBytes += length; })
    }
    return hi;
}

/* ReadFile con fs_directo: `left` ya esta recortado al final del archivo. */
static s32 ReadFileDirect(FSFile *file, FsEntry *e, u8 *out, u32 left)
{
    int entry = (int)(e - sFiles);
    s32 done = 0;
    FSD(u32 fresh = 0;) /* las piezas anteriores a esta ya se contaron como fallos */
    while (left > 0) {
        u32 pos = file->pos, n = 0;
        /* Como en ReadFile: un tramo largo sin ningun bloque en la cache va directo al destino (salvo en los archivos
         * pequenos, que se quedan enteros en la cache). */
        while (e->size > FS_SMALL_FILE && n < left && FindBlock(entry, (pos + n) / FS_BLOCK_SIZE) == NULL) {
            n += FS_BLOCK_SIZE - (pos + n) % FS_BLOCK_SIZE;
        }
        n = n < left ? n : left;
        if (n >= FS_DIRECT_MIN) {
            FSD(u64 ts0 = NtrHost_Ticks();)
            fseek(e->f, (long)pos, SEEK_SET);
            FSD(u64 ts1 = NtrHost_Ticks();)
            size_t got = fread(out, 1, n, e->f);
            FSD(sFsd.seekTk += ts1 - ts0; sFsd.freadTk += NtrHost_Ticks() - ts1; sFsd.sdReads++; sFsd.direct++;)
            gNtrFsHostReads++;
            gNtrFsHostBytes += (u32)got;
            file->pos += (u32)got, out += got, done += (s32)got, left -= (u32)got;
            if (got != n) {
                NoteTrouble(&gNtrFsTrouble.shortReads, e->path);
                break;
            }
            continue;
        }
        u32 p = pos / FS_PIECE_SIZE, bit = 1u << (p % FS_BLOCK_PIECES);
        FsBlock *b = file->block;
        if (b == NULL || b->entry != entry || b->index != p / FS_BLOCK_PIECES) {
            b = FindBlock(entry, p / FS_BLOCK_PIECES);
        }
        if (b == NULL || !(b->pieces & bit)) {
            u32 need = (pos + left - 1) / FS_PIECE_SIZE + 1;
            u32 end = LoadRun(e, p, need);
            if (end == 0) {
                break;
            }
            FSD(fresh = end < need ? end : need; sFsd.misses += fresh - p;)
            b = FindBlock(entry, p / FS_BLOCK_PIECES);
        }
        FSD(sFsd.hits += p >= fresh; FsdNoteUse(b, bit);)
        b->lastUse = ++sFsClock;
        file->block = b;
        n = FS_PIECE_SIZE - pos % FS_PIECE_SIZE < left ? FS_PIECE_SIZE - pos % FS_PIECE_SIZE : left;
        memcpy(out, b->data + pos % FS_BLOCK_SIZE, n);
        file->pos += n, out += n, done += (s32)n, left -= n;
    }
    return done;
}

static s32 ReadFile(FSFile *file, void *dest, s32 size)
{
    gNtrFsGameReads++;
    FsEntry *e = file->handle;
    if (e == NULL || size < 0) {
        return -1;
    }
    u32 left = file->size - file->pos < (u32)size ? file->size - file->pos : (u32)size;
    u8 *out = dest;
    if (sFsDirect && DirectReady()) {
        return ReadFileDirect(file, e, out, left);
    }
    s32 done = 0;
    while (left > 0) {
        u32 index = file->pos / FS_BLOCK_SIZE, at = file->pos % FS_BLOCK_SIZE;
        /* The stretch ahead with none of its blocks cached: read straight to
         * the destination if it is long. */
        u32 n = 0;
        int entry = (int)(e - sFiles);
        while (n < left && n < FS_DIRECT_MIN + FS_BLOCK_SIZE && FindBlock(entry, (file->pos + n) / FS_BLOCK_SIZE) == NULL) {
            n += FS_BLOCK_SIZE - (file->pos + n) % FS_BLOCK_SIZE;
        }
        if (n >= FS_DIRECT_MIN) {
            while (n < left && FindBlock(entry, (file->pos + n) / FS_BLOCK_SIZE) == NULL) {
                n += FS_BLOCK_SIZE;
            }
            n = n < left ? n : left;
            FSD(u64 ts0 = NtrHost_Ticks();)
            fseek(e->f, (long)file->pos, SEEK_SET);
            FSD(u64 ts1 = NtrHost_Ticks();)
            size_t got = Ntr_ReadPieces(out, n, e->f);
            FSD(sFsd.seekTk += ts1 - ts0; sFsd.freadTk += NtrHost_Ticks() - ts1; sFsd.sdReads++; sFsd.direct++;)
#ifdef NTR_DEBUG_HOOKS
            if (getenv("PORT_FSLOG")) {
                printf("fs read %s at %u (%u bytes, direct)\n", e->path, file->pos, n);
            }
#endif
            gNtrFsHostReads++;
            gNtrFsHostBytes += (u32)got;
            file->pos += (u32)got, out += got, done += (s32)got, left -= (u32)got;
            if (got != n) {
                NoteTrouble(&gNtrFsTrouble.shortReads, e->path);
                break;
            }
            continue;
        }
        FsBlock *b = GetBlock(e, index, file->block);
        if (b == NULL) {
            break;
        }
        file->block = b;
        n = b->length - at < left ? b->length - at : left;
        if (!FillBlock(e, b, at, at + n)) {
            Rekey(b, -1, 0);
            break;
        }
        FSD(b->used = TRUE;)
        memcpy(out, b->data + at, n);
        file->pos += n, out += n, done += (s32)n, left -= n;
    }
    return done;
}

/* A free cache block for the prefetcher, which never pushes out a block in
 * use; NULL if there is none. */
static FsBlock *FreeBlock(int entry, u32 index)
{
    static int next; /* blocks before it were all in use when last looked at */
    for (int b = next; b < sNumBlocks; b++) {
        FsBlock *k = &sBlocks[b];
        next = b;
        if (k->entry >= 0) {
            continue;
        }
        if (k->data == NULL && (k->data = malloc(FS_BLOCK_SIZE)) == NULL) {
            return NULL;
        }
        Rekey(k, entry, index);
        k->lastUse = ++sFsClock;
        return k;
    }
    return NULL;
}

u32 gNtrFsPrefetched; /* bytes the prefetcher read */
/* Donde paro la precarga (diagnostico): indice en la lista, largo de la lista y por que (0 sigue, 1 llego al
 * final, 2 se lleno el presupuesto de la cache, 3 no habia bloque libre); y el tamano de la cache. */
u32 gNtrFsPrefetchStop, gNtrFsPrefetchCount, gNtrFsPrefetchWhy, gNtrFsCacheKB;

#define FS_PREFETCH_PIECES 8u /* con fs_directo, lo que lee la precarga de una vez: 64 KB */

/* La precarga de un archivo con fs_directo, en peticiones de hasta 64 KB alineadas. Lee sin el cerrojo, y lo suelta
 * entre pieza y pieza al copiarlas: el juego espera como mucho a la peticion que este en marcha en la SD (~13 ms) y a
 * una copia de 8 KB. Devuelve FALSE si la precarga ha terminado (gNtrFsPrefetchWhy). */
static BOOL PrefetchFileDirect(int entry, FILE *f, u32 size, u32 budget, u8 *buf)
{
    u32 last = (size + FS_PIECE_SIZE - 1) / FS_PIECE_SIZE, p = 0;
    while (p < last) {
        u32 limit = (p / FS_PREFETCH_PIECES + 1) * FS_PREFETCH_PIECES;
        limit = limit < last ? limit : last;
        Lock();
        while (p < limit && HavePiece(entry, p)) {
            p++;
        }
        u32 q = p, used = (u32)sBlocksUsed, newIndex = ~0u;
        while (q < limit && !HavePiece(entry, q)) { /* las que faltan seguidas, hasta donde llegue el presupuesto */
            u32 index = q / FS_BLOCK_PIECES;
            if (index != newIndex && FindBlock(entry, index) == NULL) {
                if (used * FS_BLOCK_SIZE >= budget) {
                    break;
                }
                used++;
                newIndex = index;
            }
            q++;
        }
        Unlock();
        if (p == limit) {
            continue;
        }
        if (q == p) {
            gNtrFsPrefetchWhy = 2;
            return FALSE;
        }
        u32 at = p * FS_PIECE_SIZE, end = q * FS_PIECE_SIZE < size ? q * FS_PIECE_SIZE : size;
        fseek(f, (long)at, SEEK_SET);
        if (fread(buf, 1, end - at, f) != end - at) {
            return TRUE; /* el archivo siguiente, como sin fs_directo */
        }
        for (u32 k = p; k < q; k++) {
            u32 offset = k * FS_PIECE_SIZE;
            u32 length = size - offset < FS_PIECE_SIZE ? size - offset : FS_PIECE_SIZE;
            u32 bit = 1u << (k % FS_BLOCK_PIECES);
            Lock();
            FsBlock *b = FindBlock(entry, k / FS_BLOCK_PIECES);
            if (b == NULL) {
                b = FreeBlock(entry, k / FS_BLOCK_PIECES);
            }
            if (b != NULL && !(b->pieces & bit)) { /* el juego pudo leerla mientras tanto */
                memcpy(b->data + offset % FS_BLOCK_SIZE, buf + (offset - at), length);
                b->pieces |= bit;
                gNtrFsPrefetched += length;
            }
            Unlock();
            if (b == NULL) {
                gNtrFsPrefetchWhy = 3;
                return FALSE;
            }
        }
        p = q;
    }
    return TRUE;
}

void NtrFS_Prefetch(const char *const *paths, int count, u32 budget)
{
    static u8 piece[FS_PIECE_SIZE];
    u8 *big = sFsDirect ? malloc(FS_PREFETCH_PIECES * FS_PIECE_SIZE) : NULL; /* sin memoria: de 8 en 8 KB */
    Lock();
    InitCache();
    gNtrFsCacheKB = (u32)sNumBlocks * FS_BLOCK_SIZE / 1024;
    gNtrFsPrefetchCount = (u32)count;
    Unlock();
    for (int i = 0; i < count; i++) {
        gNtrFsPrefetchStop = (u32)i;
        Lock();
        int entry = OpenEntry(paths[i], FALSE);
        u32 size = entry >= 0 ? sFiles[entry].size : 0;
        Unlock();
        if (entry < 0) {
            continue;
        }
        char full[512];
        snprintf(full, sizeof(full), "%s/%s", sRoot, sFiles[entry].path);
        FILE *f = fopen(full, "rb");
        if (f == NULL) {
            continue;
        }
        setvbuf(f, NULL, _IONBF, 0);
        if (big != NULL) {
            BOOL more = PrefetchFileDirect(entry, f, size, budget, big);
            fclose(f);
            if (!more) {
                free(big);
                return;
            }
            continue;
        }
        for (u32 at = 0; at < size; at += FS_PIECE_SIZE) {
            u32 index = at / FS_BLOCK_SIZE, bit = 1u << ((at % FS_BLOCK_SIZE) / FS_PIECE_SIZE);
            Lock();
            FsBlock *b = FindBlock(entry, index);
            BOOL have = b != NULL && (b->pieces & bit);
            BOOL full = b == NULL && (u32)sBlocksUsed * FS_BLOCK_SIZE >= budget;
            Unlock();
            if (full) {
                gNtrFsPrefetchWhy = 2;
                fclose(f);
                return;
            }
            if (have) {
                continue;
            }
            u32 length = size - at < FS_PIECE_SIZE ? size - at : FS_PIECE_SIZE;
            fseek(f, (long)at, SEEK_SET);
            if (fread(piece, 1, length, f) != length) {
                break;
            }
            Lock();
            b = FindBlock(entry, index);
            if (b == NULL) {
                b = FreeBlock(entry, index);
            }
            if (b != NULL && !(b->pieces & bit)) {
                memcpy(b->data + at % FS_BLOCK_SIZE, piece, length);
                b->pieces |= bit;
                gNtrFsPrefetched += length;
            }
            Unlock();
            if (b == NULL) {
                gNtrFsPrefetchWhy = 3;
                fclose(f);
                return;
            }
        }
        fclose(f);
    }
    free(big);
    gNtrFsPrefetchStop = (u32)count;
    gNtrFsPrefetchWhy = 1;
}

u32 FS_GetLength(FSFile *file) { return file->size; }
u32 FS_GetPosition(FSFile *file) { return file->pos; }
#ifdef PORT_FRAMELOG
const char *NtrFS_DiagPath(int entry) { return entry >= 0 && entry < sNumFiles ? sFiles[entry].path : "otros"; }

/* diag9: fs_directo frente a los trozos de 8 KB en la consola. Las mismas lecturas por FS_ReadFile con cada metodo,
 * vaciando la cache antes de cada pasada, y una suma (FNV-1a) del valor devuelto, la posicion final y los bytes de
 * cada una. Se llama al arrancar, antes de la precarga. out: casos, casos distintos, bytes leidos por pasada, el
 * primer caso distinto (o ~0). */
static void DiagDropCache(void)
{
    for (int b = 0; b < sNumBlocks; b++) {
        if (sBlocks[b].entry >= 0) {
            Rekey(&sBlocks[b], -1, 0);
        }
    }
}

void NtrFS_DiagCacheGet(NtrFsDiagCache *out)
{
    *out = sFsdCache;
    out->direct = (u32)sFsDirect;
    out->windowKB = sWindowPieces * FS_PIECE_SIZE / 1024;
    out->stage = sStage != NULL;
}

static u32 Fnv(u32 h, const void *p, u32 n)
{
    const u8 *c = p;
    for (u32 i = 0; i < n; i++) {
        h = (h ^ c[i]) * 16777619u;
    }
    return h;
}

void NtrFS_DiagSelfTest(u32 out[4])
{
    static const char *const files[] = { "data/sound/gs_sound_data.sdat", "a/0/6/5", "data/eoo.dat" };
    static const s32 lens[] = { 1, 100, 8191, 8192, 8193, 16385, 40000, 98305 };
    enum { NCASES = 3 * 8 * 4 };
    static u32 sum[2][NCASES];
    u8 *buf = malloc(98305);
    int saved = sFsDirect;
    out[0] = out[1] = out[2] = 0;
    out[3] = ~0u;
    if (buf == NULL) {
        return;
    }
    for (int method = 0; method < 2; method++) {
        sFsDirect = method;
        DiagDropCache();
        u32 seed = 12345, k = 0, bytes = 0;
        for (u32 fi = 0; fi < 3; fi++) {
            FSFile f;
            FS_InitFile(&f);
            BOOL open = FS_OpenFile(&f, files[fi]);
            u32 size = open ? FS_GetLength(&f) : 0;
            for (u32 li = 0; li < 8; li++) {
                for (int kind = 0; kind < 4; kind++, k++) {
                    seed = seed * 1103515245u + 12345u;
                    u32 len = (u32)lens[li];
                    u32 pos = kind == 0 ? (size ? seed % size : 0) /* al azar */
                        : kind == 1 ? (size > len / 2 ? size - len / 2 : 0) /* cruza el final */
                        : kind == 2 ? size /* en el final */
                        : (seed % (size / 8192 + 1)) * 8192; /* alineada a pieza */
                    pos = pos > size ? size : pos;
                    memset(buf, 0xA5, len);
                    s32 n = -2;
                    u32 after = 0;
                    if (open && FS_SeekFile(&f, (s32)pos, FS_SEEK_SET)) {
                        n = FS_ReadFile(&f, buf, (s32)len);
                        after = FS_GetPosition(&f);
                    }
                    bytes += n > 0 ? (u32)n : 0;
                    u32 h = Fnv(2166136261u, &n, sizeof(n));
                    h = Fnv(h, &after, sizeof(after));
                    sum[method][k] = Fnv(h, buf, len);
                }
            }
            if (open) {
                FS_CloseFile(&f);
            }
        }
        out[2] = bytes;
    }
    for (u32 k = 0; k < NCASES; k++) {
        out[0]++;
        if (sum[0][k] != sum[1][k]) {
            out[1]++;
            out[3] = out[3] == ~0u ? k : out[3];
        }
    }
    free(buf);
    sFsDirect = saved;
    DiagDropCache();
    NtrFsDiagFrame discard;
    NtrFS_DiagTake(&discard);
    memset(&sFsdCache, 0, sizeof(sFsdCache));
    memset(sFsdGone, 0, sizeof(sFsdGone));
}
#endif

/* Cache maintenance: host memory is coherent, nothing to do. */
void DC_FlushRange(const void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
void DC_FlushAll(void) {}
void DC_StoreRange(const void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
void DC_StoreAll(void) {}
void DC_InvalidateRange(void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
void DC_InvalidateAll(void) {}
void DC_FlushRangeAll(void) {}
void IC_InvalidateRange(void *startAddr, u32 nBytes) { (void)startAddr; (void)nBytes; }
void IC_InvalidateAll(void) {}
