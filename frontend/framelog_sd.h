/* framelog_sd.h (v22) - registro compacto en sdmc:/3ds/pokehg/frames.txt
 *
 * Se incluye desde frontend/main_3ds.c justo despues de la definicion de gPortFrameLog. Tiempos en ms.
 * Antes (v11) escribia una fila de CSV por cada frame lento: miles de lineas. Ahora acumula en memoria y
 * escribe, en cada pulsacion de SELECT+R (flanco de subida), un bloque pequeno (~1-2 KB):
 *  - "# resumen": totales acumulados desde el arranque (como antes: los tramos salen por diferencia).
 *  - "# tramo": desde la pulsacion anterior: frames, histograma del tiempo de frame (ms:cuenta; 16-17 ms es
 *    60 fps, 33 = un vblank perdido), histograma de busy, media de las columnas de los frames pesados
 *    (busy > 25 ms) y los picos (busy > 50 ms) uno por linea, con su causa (fs, compose, raster, texturas).
 *  - "# gpu" (v14, del tramo): burbuja (GPU parada entre BeginFrame y FrameEnd), tiempo de dibujo de la GPU,
 *    sprites saltados (objSkip) y, por pantalla, pasadas, fragmentos por tipo y subidas de texturas (SdLogGpu).
 *  - "# geo_cnt" (v15): contadores de geometria (ntr_gecnt.h) por frame y en los pesados; "# geo_t_ms" sus
 *    tiempos, solo con -DNTR_GE_PROFILE (make PORT_FRAMELOG=1 EXTRA_CFLAGS=-DNTR_GE_PROFILE).
 *  - v16: "# geo_t_corr" (perfil: tiempos sin el coste del reloj, calibrado al escribir), "# geo_origen" (draw/dec),
 *    "# geo_check" (comprobaciones de los cambios de la geometria) y "# memoria" (heap y memoria lineal).
 *  - v17: "# vblank" (salto_vblank: pasos de logica, VBlank lanzados sin presentar, esperas saltadas).
 *  - v18: "# audio": una linea por segundo del tramo (las ultimas SDLOG_AUD_N) con la salida de AudioMain
 *    (muestras, veces y ms sin nada que tocar, CPU), lecturas cortas, arranques fallidos y el estado de sonido
 *    del juego (gSoundState, fades, BGM, reproductores, mapa).
 *  - v19: en "# audio", el handle 5 (amb: ambiente de soundplate; seq, fader y db) y el db del campo con el fader
 *    en 128 y 96 (y 128 sin el limite de patches/nitrosystem/player.c.patch).
 *  - v20: "fs_frame": los frames con fs + abrir > 50 ms (los SDLOG_FSF_N peores del tramo, en orden de frame):
 *    lecturas, bytes, peticiones a la SD, aciertos y fallos de la cache, seek/fread/cerrojo/abrir y los 8 archivos
 *    que mas tardaron ("fs_arch"). Tiempos de 64 bits: no se saturan en 655,35 ms (las filas de "picos" si,
 *    vienen de gPortFrameLog en u16). fs_lenta lleva el numero de frame (f=).
 *  - v21: "# banco_sd" (main_3ds.c, RunSdBench: al arrancar, con la precarga parada): MB/s y ms por peticion de
 *    cada metodo de lectura de la SD en 8, 64 y 256 KB; y "# fs_directo_prueba": fs_directo frente a los trozos de
 *    8 KB por FS_ReadFile, en la consola.
 *  - v22: fs_directo y fs_ventana en la cabecera; "# fs_cache" (desde el arranque): expulsiones de la cache de la ROM y
 *    bytes leidos por adelantado que no se han usado; en fs_frame, anticipados, expulsados y releidos. El banco de la
 *    SD y fs_directo_prueba, solo con fs_banco=1 en settings.txt.
 *  - Con -DSDLOG_ROWS ademas vuelve la fila CSV por frame >25 ms (como la v11). */
#ifndef FRAMELOG_SD_H
#define FRAMELOG_SD_H

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "ntr_gecnt.h"
#include "port_sd_paths.h"
#include "gpu2d_3ds.h"
#include "port_sound_diag.h"
#include "ntr_fsdiag.h"

#ifndef SDLOG_PATH
#define SDLOG_PATH PORT_SD_FRAMES
#endif
#define SDLOG_THRESH 2500 /* unidades de 10 us: 25 ms de busy */
#define SDLOG_SPIKE 5000 /* 50 ms */
#define SDLOG_HIST 100 /* cubos de 1 ms (el ultimo suma todo lo que pase) */
#define SDLOG_SPIKEBUF 4096

extern u64 gNtrSpuTicks;
extern u64 gPortWaitAheadTk, gPortWaitBehindTk, gPortDrawUs, gPortProcUs;
extern u32 gPortAheadFrames;
extern char gNtrFsSlowPath[24][48];
extern u32 gNtrFsSlowVal[24][5], gNtrFsSlowCount;
extern u32 gNtrFsPrefetched, gNtrFsPrefetchStop, gNtrFsPrefetchCount, gNtrFsPrefetchWhy, gNtrFsCacheKB;
extern u32 gPortExtKey[24], gPortExtCnt[24]; /* ntr_render.c, ExtendLayer */
extern u32 gPortEdgeKey[48], gPortEdgeCnt[48];
static uint32_t sGcLast[GC_N];
static u64 sSpuLast, sSpuTotal;
static u32 sFramesSeen, sOver25, sOver34, sOver50;
static u64 sSumFrame, sSumBusy, sSumGeo, sSumRaster; /* unidades de 10 us */
static int sPrevHold, sSdLogStarted;
/* "# gpu" (del tramo): la burbuja de cada frame, de la vuelta de BeginFrame a C3D_FrameEnd (main_3ds.c). */
static u64 sGpuBubbleTk, sGpuBubbleMaxTk, sGpuDrawLast;
static u32 sGpuBubbleFrames;
extern u32 gPortObjFrames[2], gPortObjSkipped[2]; /* ntr_render.c, objSkip */

/* Del tramo (desde la pulsacion anterior). */
static u32 sSegFrames, sHistFrame[SDLOG_HIST], sHistBusy[SDLOG_HIST];
static u32 sHeavyN;
enum { HV_BUSY, HV_GAME, HV_RENDER, HV_FLUSH, HV_GEO, HV_RASTER, HV_FS, HV_COMPOSE, HV_DRAW2D, HV_PRESENT, HV_VERTS, HV_POLYIN, HV_POLYOUT, HV_LIGHTS, HV_N };
static u64 sHeavy[HV_N]; /* sumas: tiempos en unidades de 10 us, el resto en cuentas */
/* Contadores de geometria (ntr_gecnt.h) sumados en el tramo: todos los frames y los pesados. */
static u64 sGcSeg[GC_N], sGcHeavy[GC_N];
/* "# memoria" (del tramo): el maximo del heap en uso y el minimo de memoria lineal libre (gPortPerf, cada 60 frames). */
static u32 sMemUsedMaxKB, sMemLinearMinKB = 0xffffffffu;
/* "# vblank" (del tramo): los contadores de salto_vblank al empezar el tramo. */
static u32 sVbSteps0, sVbRaised0, sVbSkips0;
/* "# audio" (v18): una muestra por segundo, en un anillo con las ultimas SDLOG_AUD_N del tramo. */
#define SDLOG_AUD_N 300
extern u32 gPortAudSilent10us, gPortAudGapMax10us; /* main_3ds.c, AudioMain */
extern struct {
    u32 openFailures, shortReads, lastErrno, openFiles;
    char lastPath[128];
} gNtrFsTrouble; /* ntr_sys.c */
typedef struct {
    u32 ms, frame, dtMs; /* desde el arranque; frame = numero de frame (como en los picos); dt = de la anterior */
    u32 sndFrames, starved, silent10us, gapMax10us, cpuUs; /* del segundo */
    u32 shortReads, openFailures, startFailed, startFailedSeq; /* shortReads/openFailures/startFailed: del segundo */
    PortSoundDiag snd;
} SdAudSample;
static SdAudSample sAud[SDLOG_AUD_N];
static u32 sAudCount; /* muestras del tramo (se guardan las ultimas SDLOG_AUD_N) */
static u64 sAudLastTk;
static u32 sAudLastFrames, sAudLastStarved, sAudLastSilent, sAudLastCpu, sAudLastShort, sAudLastOpen, sAudLastFailed;
/* "# banco_sd" (v21): lo rellena RunSdBench (main_3ds.c) al arrancar. */
enum { SDB_METHODS = 5, SDB_SIZES = 3 };
typedef struct {
    u32 done; /* 1: medido */
    s32 blksize; /* st_blksize del archivo del romfs (fstat) */
    u32 fsfileOk; /* 1: se abrio el .3dsx por FS:USER */
    char fsfilePath[64];
    u32 requests[SDB_METHODS][SDB_SIZES], bytes[SDB_METHODS][SDB_SIZES], errors[SDB_METHODS][SDB_SIZES];
    u64 tk[SDB_METHODS][SDB_SIZES], minTk[SDB_METHODS][SDB_SIZES], maxTk[SDB_METHODS][SDB_SIZES];
    u32 selfTest[4]; /* NtrFS_DiagSelfTest: casos, distintos, bytes por pasada, primer caso distinto */
    u64 selfTestTk;
} PortSdBench;
PortSdBench gPortSdBench;
static const char *const sSdbMethod[SDB_METHODS] = { "trozos8K_actual", "fread_con_bufer", "fread_IONBF_una", "read",
    "FSFILE_Read" };
static const u32 sSdbSize[SDB_SIZES] = { 8u << 10, 64u << 10, 256u << 10 };

/* "fs_frame" (v20): los frames con fs + abrir > 50 ms; se quedan los SDLOG_FSF_N peores del tramo. */
#define SDLOG_FSF_N 64
#define SDLOG_FSF_TK (SYSCLOCK_ARM11 / 20)
typedef struct {
    u32 frame;
    NtrFsDiagFrame d;
} SdFsFrame;
static SdFsFrame sFsf[SDLOG_FSF_N];
static u32 sFsfCount, sFsfSeen; /* guardados; todos los del tramo */
static char sSpikeBuf[SDLOG_SPIKEBUF];
static u32 sSpikeLen, sSpikeCount;
#ifdef SDLOG_ROWS
static char sRowBuf[65536];
static u32 sRowLen;
#endif

static int SdFmt(char *buf, size_t size, int at, const char *fmt, ...) __attribute__((format(printf, 4, 5)));
static int SdFmt(char *buf, size_t size, int at, const char *fmt, ...)
{
    if (at < 0 || (size_t)at + 2 > size) {
        return 0;
    }
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(buf + at, size - (size_t)at, fmt, ap);
    va_end(ap);
    if (r < 0) {
        buf[at] = 0;
        return 0;
    }
    if ((size_t)at + (size_t)r > size - 2) {
        r = (int)(size - 2 - (size_t)at);
        buf[at + r] = 0;
    }
    return r;
}

/* "# geo_cnt" y, con -DNTR_GE_PROFILE, "# geo_t_ms": medias por frame del tramo y de los frames pesados
 * (de Platino, perf-generico c0409ca). */
static void SdLogGeoLines(FILE *f, char *line, size_t size)
{
    static const struct { const char *name; int k; } cnt[] = {
        { "feeds", GC_FEEDS }, { "feedwords", GC_FEEDWORDS }, { "listas", GC_LISTS }, { "hashwords", GC_HASHWORDS },
        { "scans", GC_SCANS }, { "scanwords", GC_SCANWORDS }, { "culled", GC_CULLED }, { "nocull", GC_NOCULL },
        { "chunk_skip", GC_CHUNK_SKIP }, { "chunk_drawn", GC_CHUNK_DRAWN }, { "mtxmul", GC_MTXMUL }, { "cmds", GC_CMDS },
        { "d_clip", GC_D_CLIP }, { "d_deg", GC_D_DEG }, { "d_cull", GC_D_CULL }, { "d_far", GC_D_FAR }, { "d_nclip", GC_D_NCLIP },
    };
    double nf = sSegFrames ? (double)sSegFrames : 1.0, nh = sHeavyN ? (double)sHeavyN : 1.0;
    for (int heavy = 0; heavy < 2; heavy++) {
        const u64 *src = heavy ? sGcHeavy : sGcSeg;
        double n = heavy ? nh : nf;
        int at = SdFmt(line, size, 0, "# geo_cnt (%s, n=%lu):", heavy ? "en frames pesados" : "por frame",
            (unsigned long)(heavy ? sHeavyN : sSegFrames));
        for (size_t i = 0; i < sizeof(cnt) / sizeof(cnt[0]); i++) {
            at += SdFmt(line, size, at, " %s=%.0f", cnt[i].name, (double)src[cnt[i].k] / n);
        }
        line[at++] = '\n';
        fwrite(line, 1, (size_t)at, f);
    }
#ifdef NTR_GE_PROFILE
    static const struct { const char *name; int k; } tm[] = {
        { "hash", GC_T_HASH }, { "cull", GC_T_CULL }, { "replay", GC_T_REPLAY }, { "draw", GC_T_DRAW }, { "dec", GC_T_DEC },
        { "vert", GC_T_VERT }, { "poly", GC_T_POLY }, { "light", GC_T_LIGHT }, { "exec", GC_T_EXEC }, { "tcoord", GC_T_TCOORD },
        { "rsort", GC_T_RSORT }, { "radd", GC_T_RADD }, { "revict", GC_T_REVICT },
    };
    static const struct { const char *name; int k; } ops[] = {
        { "n_texc", GC_N_TEXC }, { "n_color", GC_N_COLOR }, { "n_mtxops", GC_N_MTXOPS }, { "n_state", GC_N_STATE }, { "n_begin", GC_N_BEGIN },
    };
    for (int heavy = 0; heavy < 2; heavy++) {
        const u64 *src = heavy ? sGcHeavy : sGcSeg;
        double n = heavy ? nh : nf;
        int at = SdFmt(line, size, 0, "# geo_t_ms (%s; vert/poly/light/exec/tcoord estimados 1 de 4; poly dentro de vert):",
            heavy ? "en frames pesados" : "por frame");
        for (size_t i = 0; i < sizeof(tm) / sizeof(tm[0]); i++) {
            at += SdFmt(line, size, at, " %s=%.3f", tm[i].name, (double)src[tm[i].k] / 268112.0 / n);
        }
        for (size_t i = 0; i < sizeof(ops) / sizeof(ops[0]); i++) {
            at += SdFmt(line, size, at, " %s=%.0f", ops[i].name, (double)src[ops[i].k] / n);
        }
        line[at++] = '\n';
        fwrite(line, 1, (size_t)at, f);
    }
#endif
}

#ifdef NTR_GE_PROFILE
/* El coste del reloj (svcGetSystemTick) en ticks: "lectura" es lo que una medicion suma a su propio intervalo
 * (de una lectura a la siguiente), "par" lo que cuesta un par entero visto desde una medicion que lo contiene. */
static void SdGeCalibrate(double *readTk, double *pairTk)
{
    enum { CAL_N = 2000 };
    u64 acc = 0, sink = 0;
    for (int i = 0; i < CAL_N; i++) {
        u64 a = svcGetSystemTick();
        u64 b = svcGetSystemTick();
        acc += b - a;
    }
    u64 t0 = svcGetSystemTick();
    for (int i = 0; i < CAL_N; i++) {
        u64 a = svcGetSystemTick();
        u64 b = svcGetSystemTick();
        sink += b - a;
    }
    u64 t1 = svcGetSystemTick();
    *readTk = (double)acc / CAL_N;
    *pairTk = (double)(t1 - t0) / CAL_N;
    (void)sink;
}
#endif

/* v16: "# geo_t_corr" (perfil), "# geo_origen", "# geo_check" y "# memoria". */
static void SdLogGeoExtra(FILE *f, char *line, size_t size)
{
    double nf = sSegFrames ? (double)sSegFrames : 1.0, nh = sHeavyN ? (double)sHeavyN : 1.0;
    int at;
#ifdef NTR_GE_PROFILE
    {
        double rdTk, prTk;
        SdGeCalibrate(&rdTk, &prTk);
        const double tkMs = 268111.856; /* ticks por ms */
        double rd = rdTk / tkMs, pr = prTk / tkMs;
        const u64 *g = sGcHeavy;
        #define TMS(k) ((double)g[k] / tkMs / nh)
        #define SN(k) ((double)g[k] / nh)
        double hash = TMS(GC_T_HASH) - SN(GC_S_HASH) * rd, cull = TMS(GC_T_CULL) - SN(GC_S_CULL) * rd;
        double replay = TMS(GC_T_REPLAY) - SN(GC_S_REPLAY) * rd;
        double poly = TMS(GC_T_POLY) - 4 * SN(GC_S_POLY) * rd;
        double vert = TMS(GC_T_VERT) - 4 * SN(GC_S_VERT) * rd - 4 * SN(GC_S_POLY) * pr;
        double light = TMS(GC_T_LIGHT) - 4 * SN(GC_S_LIGHT) * rd, exec = TMS(GC_T_EXEC) - 4 * SN(GC_S_EXEC) * rd;
        double tcoord = TMS(GC_T_TCOORD) - 4 * SN(GC_S_TCOORD) * rd;
        double nested = SN(GC_S_VERT) + SN(GC_S_POLY) + SN(GC_S_LIGHT) + SN(GC_S_EXEC) + SN(GC_S_TCOORD);
        double drawDec = TMS(GC_T_DRAW) + TMS(GC_T_DEC) - (SN(GC_S_DRAW) + SN(GC_S_DEC)) * rd - nested * pr;
        double inside = nested + SN(GC_S_HASH) + SN(GC_S_CULL) + SN(GC_S_REPLAY) + SN(GC_S_DRAW) + SN(GC_S_DEC);
        double geo = (double)sHeavy[HV_GEO] / 100.0 / nh;
        double feeds = SN(GC_FEEDS);
        at = SdFmt(line, size, 0,
            "# geo_t_corr (en frames pesados, n=%lu; ms sin el coste del reloj): lectura_us=%.3f par_us=%.3f hash=%.3f cull=%.3f "
            "replay=%.3f draw+dec=%.3f vert=%.3f (con poly) poly=%.3f light=%.3f exec=%.3f tcoord=%.3f geo_medido=%.3f "
            "geo_real=%.3f reloj_de_geo=%.3f (geo_real = sin perfil ni reloj; reloj_de_geo = lo que cuesta medir geo, tambien "
            "en el build normal)\n",
            (unsigned long)sHeavyN, rd * 1000.0, pr * 1000.0, hash, cull, replay, drawDec, vert, poly, light, exec, tcoord, geo,
            geo - feeds * rd - inside * pr, feeds * pr);
        #undef TMS
        #undef SN
        fwrite(line, 1, (size_t)at, f);
    }
#endif
    static const struct { const char *name; int k; } org[] = {
        { "verts", GC_VERTS_DRAW }, { "poly_in", GC_POLY_IN_DRAW }, { "d_clip", GC_D_CLIP_DRAW }, { "poly_out", GC_POLY_OUT_DRAW },
    };
    for (int heavy = 0; heavy < 2; heavy++) {
        const u64 *src = heavy ? sGcHeavy : sGcSeg;
        double n = heavy ? nh : nf;
        at = SdFmt(line, size, 0, "# geo_origen (%s; draw = trozos dibujados de listas descartables, dec = el resto):",
            heavy ? "en frames pesados" : "por frame");
        for (size_t i = 0; i < sizeof(org) / sizeof(org[0]); i++) {
            at += SdFmt(line, size, at, " %s_draw=%.0f %s_dec=%.0f", org[i].name, (double)src[org[i].k] / n, org[i].name,
                (double)src[org[i].k + 1] / n);
        }
        line[at++] = '\n';
        fwrite(line, 1, (size_t)at, f);
    }
    {
        const u64 *g = sGcSeg;
        double nk = g[GC_K_FRAMES] ? (double)g[GC_K_FRAMES] : 1.0;
        at = SdFmt(line, size, 0,
            "# geo_check (tramo, 1 de cada 16 frames 3D; los *_mal y f_con_poligonos/f_estado deben ser 0): frames=%llu "
            "f_partes=%llu f_con_poligonos=%llu f_estado=%llu (vtx=%llu gen=%llu st=%llu color=%llu prim=%llu strip=%llu "
            "paridad_tira=%llu attr=%llu) e=%llu e_mal=%llu c1=%llu c1_mal=%llu d=%llu d_mal=%llu "
            "check_ms=%.2f (comprobacion de F, por frame comprobado; no cuenta en geo)\n",
            (unsigned long long)g[GC_K_FRAMES], (unsigned long long)g[GC_K_F_N], (unsigned long long)g[GC_K_F_POLY],
            (unsigned long long)g[GC_K_F_STATE], (unsigned long long)g[GC_K_F_VTX], (unsigned long long)g[GC_K_F_GEN],
            (unsigned long long)g[GC_K_F_ST], (unsigned long long)g[GC_K_F_COLOR], (unsigned long long)g[GC_K_F_PRIM],
            (unsigned long long)g[GC_K_F_STRIP], (unsigned long long)g[GC_K_F_ODD], (unsigned long long)g[GC_K_F_ATTR],
            (unsigned long long)g[GC_K_E_N], (unsigned long long)g[GC_K_E_BAD],
            (unsigned long long)g[GC_K_C1_N], (unsigned long long)g[GC_K_C1_BAD], (unsigned long long)g[GC_K_D_N],
            (unsigned long long)g[GC_K_D_BAD],
            (double)g[GC_T_CHECK] / 268111.856 / nk);
        fwrite(line, 1, (size_t)at, f);
    }
    at = SdFmt(line, size, 0,
        "# memoria: heap_kb=%lu usado_kb=%lu usado_max_kb=%lu libre_min_kb=%ld lineal_libre_min_kb=%lu cache_rom_kb=%lu "
        "fallos_heap=%lu (tramo; usado = malloc en uso, cada 60 frames)\n",
        (unsigned long)gPortPerf.heapKB, (unsigned long)gPortPerf.heapUsedKB, (unsigned long)sMemUsedMaxKB,
        (long)gPortPerf.heapKB - (long)sMemUsedMaxKB, (unsigned long)(sMemLinearMinKB == 0xffffffffu ? 0 : sMemLinearMinKB),
        (unsigned long)gPortPerf.fileCacheKB, (unsigned long)gPortPerf.heapFailures);
    fwrite(line, 1, (size_t)at, f);
    {
        u32 steps = gNtrLogicSteps - sVbSteps0, raised = gNtrVBlankRaised - sVbRaised0, skips = gNtrVBlankSkips - sVbSkips0;
        at = SdFmt(line, size, 0,
            "# vblank (tramo; salto_vblank=%d): pasos=%lu lanzados=%lu saltos=%lu presentados=%lu presentados_por_paso=%.2f "
            "(lanzados = VBlank sin presentar tras una logica de mas de un VBlank; saltos = el juego se salto su primera "
            "espera; sin saltos son 2 por paso)\n",
            Port_GetSetting(PORT_SETTING_VBLANK_SKIP), (unsigned long)steps, (unsigned long)raised, (unsigned long)skips,
            (unsigned long)sSegFrames, steps ? (double)sSegFrames / steps : 0.0);
        fwrite(line, 1, (size_t)at, f);
    }
}

/* Una muestra de "# audio" si paso un segundo desde la anterior (en el hilo principal, cada frame presentado). */
static void SdAudSample1(void)
{
    u64 now = svcGetSystemTick();
    if (sAudLastTk == 0) {
        sAudLastTk = now;
        sAudLastFrames = gPortPerf.soundFrames;
        sAudLastStarved = gPortPerf.soundStarved;
        sAudLastSilent = __atomic_load_n(&gPortAudSilent10us, __ATOMIC_RELAXED);
        sAudLastCpu = gPortPerf.soundUs;
        sAudLastShort = gNtrFsTrouble.shortReads;
        sAudLastOpen = gNtrFsTrouble.openFailures;
        sAudLastFailed = gPortSndStartFailed;
        (void)__atomic_exchange_n(&gPortAudGapMax10us, 0, __ATOMIC_RELAXED);
        return;
    }
    if (now - sAudLastTk < SYSCLOCK_ARM11) {
        return;
    }
    SdAudSample *a = &sAud[sAudCount++ % SDLOG_AUD_N];
    a->ms = (u32)(now / (SYSCLOCK_ARM11 / 1000));
    a->frame = gPortFrameLog.count;
    a->dtMs = (u32)((now - sAudLastTk) / (SYSCLOCK_ARM11 / 1000));
    sAudLastTk = now;
    u32 v;
    v = gPortPerf.soundFrames, a->sndFrames = v - sAudLastFrames, sAudLastFrames = v;
    v = gPortPerf.soundStarved, a->starved = v - sAudLastStarved, sAudLastStarved = v;
    v = __atomic_load_n(&gPortAudSilent10us, __ATOMIC_RELAXED), a->silent10us = v - sAudLastSilent, sAudLastSilent = v;
    a->gapMax10us = __atomic_exchange_n(&gPortAudGapMax10us, 0, __ATOMIC_RELAXED);
    v = gPortPerf.soundUs, a->cpuUs = v - sAudLastCpu, sAudLastCpu = v;
    v = gNtrFsTrouble.shortReads, a->shortReads = v - sAudLastShort, sAudLastShort = v;
    v = gNtrFsTrouble.openFailures, a->openFailures = v - sAudLastOpen, sAudLastOpen = v;
    v = gPortSndStartFailed, a->startFailed = v - sAudLastFailed, sAudLastFailed = v;
    a->startFailedSeq = gPortSndStartFailedSeq;
    Port_SoundDiagRead(&a->snd);
}

static int SdAudPlayer(char *line, size_t size, int at, const char *name, const PortSndPlayerDiag *p)
{
    return SdFmt(line, size, at, " | %s: n=%lu seq=%ld st=%ld pausa=%ld db=%ld fader=%ld/%ld", name, (unsigned long)p->playing,
        (long)p->seqNo, (long)p->status, (long)p->paused, (long)p->volDb, (long)p->faderTarget, (long)p->faderLeft);
}

/* "# audio": las muestras del tramo, de la mas antigua a la mas reciente. */
static void SdLogAudio(FILE *f, char *line, size_t size)
{
    u32 n = sAudCount < SDLOG_AUD_N ? sAudCount : SDLOG_AUD_N;
    int at = SdFmt(line, size, 0,
        "# audio (tramo, 1 por segundo; %lu muestras, se escriben las ultimas %lu; modo=%lu; NDSP espera ~%.0f muestras/s): "
        "t_s f dt_ms | muestras (%% de lo esperado) seco=veces silencio_ms hueco_max_ms cpu_audio_ms | lect_cortas "
        "abrir_mal arranques_mal (ult_seq) | estado fade tras_fade bgm cola campo_seq desact pausa_campo pausa_bgm espera_fanf "
        "mapa | por reproductor (campo, bgm, me, amb = handle 5, sonido ambiente de soundplate): n=sonando seq st=0 parado/1 sonando/2 saliendo pausa db=volumen*10 "
        "(0 lleno, <=-723 mudo) fader=destino/frames_que_faltan | campo_db@128/@96 = el db del campo con el fader en 128 o 96 "
        "(con el limite a 127; 128_sin_limite = lo que daba antes del arreglo)\n",
        (unsigned long)sAudCount, (unsigned long)n, (unsigned long)gPortPerf.soundMode, NTR_SOUND_RATE);
    fwrite(line, 1, (size_t)at, f);
    for (u32 k = sAudCount - n; k != sAudCount; k++) {
        const SdAudSample *a = &sAud[k % SDLOG_AUD_N];
        const PortSoundDiag *d = &a->snd;
        double expect = (double)a->dtMs * NTR_SOUND_RATE / 1000.0;
        at = SdFmt(line, size, 0,
            "# audio t=%lu.%03lu f=%lu dt=%lu | muestras=%lu (%.0f%%) seco=%lu silencio_ms=%lu.%02lu hueco_max_ms=%lu.%02lu "
            "cpu_audio_ms=%lu | lect_cortas=%lu abrir_mal=%lu arranques_mal=%lu (ult=%lu) | estado=%lu fade=%ld tras_fade=%ld "
            "bgm=%lu cola=%lu campo_seq=%lu desact=%lu pausa_campo=%lu pausa_bgm=%lu espera_fanf=%lu mapa=%ld",
            (unsigned long)(a->ms / 1000), (unsigned long)(a->ms % 1000), (unsigned long)a->frame, (unsigned long)a->dtMs,
            (unsigned long)a->sndFrames, expect > 0 ? 100.0 * a->sndFrames / expect : 0.0, (unsigned long)a->starved,
            (unsigned long)(a->silent10us / 100), (unsigned long)(a->silent10us % 100), (unsigned long)(a->gapMax10us / 100),
            (unsigned long)(a->gapMax10us % 100), (unsigned long)(a->cpuUs / 1000), (unsigned long)a->shortReads,
            (unsigned long)a->openFailures, (unsigned long)a->startFailed, (unsigned long)a->startFailedSeq,
            (unsigned long)d->state, (long)d->fadeTimer, (long)d->afterFadeDelayTimer, (unsigned long)d->currentSeqNo,
            (unsigned long)d->queuedSeqNo, (unsigned long)d->fieldSeqNo, (unsigned long)d->bgmDisabled, (unsigned long)d->fieldPaused,
            (unsigned long)d->bgmPaused, (unsigned long)d->fanfareWait, (long)d->mapId);
        at += SdAudPlayer(line, size, at, "campo", &d->field);
        at += SdAudPlayer(line, size, at, "bgm", &d->bgm);
        at += SdAudPlayer(line, size, at, "me", &d->me);
        at += SdAudPlayer(line, size, at, "amb", &d->amb);
        at += SdFmt(line, size, at, " | campo_db@128=%ld campo_db@96=%ld campo_db@128_sin_limite=%ld", (long)d->fieldDb128,
            (long)d->fieldDb96, (long)d->fieldDb128Raw);
        line[at++] = '\n';
        fwrite(line, 1, (size_t)at, f);
    }
}

static void SdLogHist(char *dst, size_t room, const u32 *h)
{
    size_t n = 0;
    dst[0] = 0;
    for (int k = 0; k < SDLOG_HIST; k++) {
        if (h[k] != 0 && n + 16 < room) {
            n += (size_t)snprintf(dst + n, room - n, " %d:%lu", k, (unsigned long)h[k]);
        }
    }
}

/* "# gpu": por frame del tramo, la burbuja (la GPU parada mientras la CPU prepara el frame; incluye una lectura
 * del 3D o un cambio de escala del destino 3D si los hubo), el tiempo de dibujo de la GPU (C3D_GetDrawingTime) y,
 * por pantalla, lo que Gpu2D_Draw le manda: pasadas, fragmentos por tipo y subidas de texturas. */
static void SdLogGpu(FILE *f)
{
    char line[1200];
    int l;
    double nb = sGpuBubbleFrames ? (double)sGpuBubbleFrames : 1.0;
    l = snprintf(line, sizeof(line),
        "# gpu: frames=%lu burbuja_ms=%.2f burbuja_max_ms=%.2f gpu_dibujo_ms=%.2f obj_saltado: motor0=%lu/%lu motor1=%lu/%lu (frames con sprites)\n",
        (unsigned long)sGpuBubbleFrames, (double)sGpuBubbleTk * 1000.0 / SYSCLOCK_ARM11 / nb,
        (double)sGpuBubbleMaxTk * 1000.0 / SYSCLOCK_ARM11, (double)(gPortDrawUs - sGpuDrawLast) / 1000.0 / nb,
        (unsigned long)gPortObjSkipped[0], (unsigned long)gPortObjFrames[0], (unsigned long)gPortObjSkipped[1],
        (unsigned long)gPortObjFrames[1]);
    if (l > 0 && l < (int)sizeof(line)) {
        fwrite(line, 1, (size_t)l, f);
    }
    static const char *const names[2] = { "arriba", "abajo" };
    static const char *const upNames[GPUSTAT_UP_N] = { "bg", "obj", "objwin", "picture" };
    for (int k = 0; k < 2; k++) {
        const PortGpuScreenStats *st = &gPortGpuStats[k];
        u32 frames = st->framesGpu + st->framesSoftware;
        double n = frames ? (double)frames : 1.0;
        #define FR(x) ((double)st->frag[x] / n)
        l = snprintf(line, sizeof(line),
            "# gpu %s: frames_gpu=%lu frames_cpu=%lu pasadas=%.1f pasadas_max=%lu rects=%.1f verts=%.0f frag=%.0f frag_max=%lu "
            "solo_stencil=%.0f stencil_muerto=%.0f mezcla=%.0f dos_tex=%.0f src_3d=%.0f src_obj=%.0f src_bg=%.0f src_color=%.0f "
            "objwin_prof=%.0f picture=%.0f (medias por frame; frag = px rasterizados)\n",
            names[k], (unsigned long)st->framesGpu, (unsigned long)st->framesSoftware, (double)st->passes / n,
            (unsigned long)st->maxPasses, (double)st->rects / n, (double)st->verts / n, FR(GPUSTAT_F_ALL), (unsigned long)st->maxFrag,
            FR(GPUSTAT_F_STENCIL_ONLY), FR(GPUSTAT_F_DEAD_STENCIL), FR(GPUSTAT_F_BLEND), FR(GPUSTAT_F_TWO_TEX), FR(GPUSTAT_F_SRC_3D),
            FR(GPUSTAT_F_SRC_OBJ), FR(GPUSTAT_F_SRC_BG), FR(GPUSTAT_F_SRC_COLOR), FR(GPUSTAT_F_OBJWIN_DEPTH), FR(GPUSTAT_F_PICTURE));
        #undef FR
        if (l > 0 && l < (int)sizeof(line)) {
            fwrite(line, 1, (size_t)l, f);
        }
        int m = snprintf(line, sizeof(line), "# gpu subidas %s:", names[k]);
        for (int u = 0; u < GPUSTAT_UP_N && m > 0 && m < (int)sizeof(line); u++) {
            m += snprintf(line + m, sizeof(line) - (size_t)m, " %s=%.2f/frame %.1fKB/frame", upNames[u], (double)st->uploads[u] / n,
                (double)st->uploadBytes[u] / 1024.0 / n);
        }
        if (m > 0 && m + 2 < (int)sizeof(line)) {
            line[m++] = '\n';
            fwrite(line, 1, (size_t)m, f);
        }
    }
}

static double SdTkMs(u64 tk)
{
    return (double)tk * 1000.0 / (double)SYSCLOCK_ARM11;
}

static void SdFsfKeep(u32 frame, const NtrFsDiagFrame *d)
{
    sFsfSeen++;
    u32 k = sFsfCount;
    if (k == SDLOG_FSF_N) { /* lleno: sustituye al menor, si este es mayor */
        k = 0;
        for (u32 j = 1; j < SDLOG_FSF_N; j++) {
            if (sFsf[j].d.readTk + sFsf[j].d.openTk < sFsf[k].d.readTk + sFsf[k].d.openTk) {
                k = j;
            }
        }
        if (d->readTk + d->openTk <= sFsf[k].d.readTk + sFsf[k].d.openTk) {
            return;
        }
    } else {
        sFsfCount++;
    }
    sFsf[k].frame = frame;
    sFsf[k].d = *d;
}

static void SdLogSdBench(FILE *f, char *line, size_t size)
{
    const PortSdBench *b = &gPortSdBench;
    if (!b->done) {
        fputs("# banco_sd: no medido (fs_banco=1 en settings.txt para medirlo al arrancar)\n", f);
        return;
    }
    int l = snprintf(line, size, "# banco_sd (al arrancar, precarga parada; >= 512 KB por prueba, cada una en otra zona): romfs:/a/0/6/5 st_blksize=%ld"
        " | FSFILE_Read sobre %s (%s)\n", (long)b->blksize, b->fsfileOk ? b->fsfilePath : "-", b->fsfileOk ? "abierto" : "no disponible");
    fwrite(line, 1, (size_t)l, f);
    for (int m = 0; m < SDB_METHODS; m++) {
        for (int z = 0; z < SDB_SIZES; z++) {
            u32 n = b->requests[m][z];
            if (n == 0) {
                continue;
            }
            double ms = SdTkMs(b->tk[m][z]);
            l = snprintf(line, size, "# banco_sd metodo=%s tam=%luKB peticiones=%lu bytes=%lu errores=%lu MB/s=%.2f ms_por_peticion=%.2f min=%.2f max=%.2f\n",
                sSdbMethod[m], (unsigned long)(sSdbSize[z] >> 10), (unsigned long)n, (unsigned long)b->bytes[m][z],
                (unsigned long)b->errors[m][z], ms > 0 ? (double)b->bytes[m][z] / 1048576.0 / (ms / 1000.0) : 0.0, ms / n,
                SdTkMs(b->minTk[m][z]), SdTkMs(b->maxTk[m][z]));
            fwrite(line, 1, (size_t)l, f);
        }
    }
    l = snprintf(line, size, "# fs_directo_prueba: casos=%lu distintos=%lu bytes_por_pasada=%lu primer_distinto=%ld ms=%.0f (0 distintos = mismos bytes)\n",
        (unsigned long)b->selfTest[0], (unsigned long)b->selfTest[1], (unsigned long)b->selfTest[2],
        b->selfTest[3] == ~0u ? -1L : (long)b->selfTest[3], SdTkMs(b->selfTestTk));
    fwrite(line, 1, (size_t)l, f);
}

static void SdLogFsFrames(FILE *f, char *line, size_t size)
{
    int l = snprintf(line, size, "# fs_frames (fs + abrir > 50 ms; se guardan los %d peores del tramo, en orden de frame): n=%lu guardados=%lu\n",
        SDLOG_FSF_N, (unsigned long)sFsfSeen, (unsigned long)sFsfCount);
    fwrite(line, 1, (size_t)l, f);
    u8 order[SDLOG_FSF_N];
    for (u32 k = 0; k < sFsfCount; k++) {
        u32 j = k;
        for (; j > 0 && sFsf[order[j - 1]].frame > sFsf[k].frame; j--) {
            order[j] = order[j - 1];
        }
        order[j] = (u8)k;
    }
    for (u32 o = 0; o < sFsfCount; o++) {
        const SdFsFrame *r = &sFsf[order[o]];
        const NtrFsDiagFrame *d = &r->d;
        u64 rest = d->readTk - d->lockTk - d->seekTk - d->freadTk;
        if (d->seekTk + d->freadTk + d->lockTk > d->readTk) {
            rest = 0;
        }
        l = snprintf(line, size,
            "fs_frame f=%lu fs_ms=%.2f abrir_ms=%.2f | lecturas=%lu pedido=%lu devuelto=%lu leido_SD=%lu peticiones_SD=%lu"
            " | cache: aciertos=%lu fallos=%lu anticipados=%lu directas=%lu expulsados=%lu releidos=%lu | seek_ms=%.2f fread_ms=%.2f espera_cerrojo_ms=%.2f resto_ms=%.2f"
            " | aperturas=%lu nuevas=%lu archivos=%lu%s\n",
            (unsigned long)r->frame, SdTkMs(d->readTk), SdTkMs(d->openTk), (unsigned long)d->reads, (unsigned long)d->bytesAsked,
            (unsigned long)d->bytesGot, (unsigned long)d->bytesSd, (unsigned long)d->sdReads, (unsigned long)d->hits,
            (unsigned long)d->misses, (unsigned long)d->ahead, (unsigned long)d->direct, (unsigned long)d->evicted,
            (unsigned long)d->reread, SdTkMs(d->seekTk), SdTkMs(d->freadTk), SdTkMs(d->lockTk),
            SdTkMs(rest), (unsigned long)d->opens, (unsigned long)d->opensSd, (unsigned long)d->nFiles,
            d->other.reads > 0 ? "+otros" : "");
        if (l > 0 && l < (int)size) {
            fwrite(line, 1, (size_t)l, f);
        }
        /* Los 8 archivos que mas tardaron. */
        NtrFsDiagFile fl[NTR_FSD_FILES + 1];
        u32 nf = d->nFiles;
        memcpy(fl, d->file, nf * sizeof(fl[0]));
        if (d->other.reads > 0) {
            fl[nf++] = d->other;
        }
        for (u32 a = 0; a < nf && a < 8; a++) {
            u32 best = a;
            for (u32 b = a + 1; b < nf; b++) {
                if (fl[b].ticks > fl[best].ticks) {
                    best = b;
                }
            }
            NtrFsDiagFile t = fl[a];
            fl[a] = fl[best];
            fl[best] = t;
            l = snprintf(line, size, "  fs_arch %s lecturas=%lu pedido=%lu leido_SD=%lu ms=%.2f\n", NtrFS_DiagPath(fl[a].entry),
                (unsigned long)fl[a].reads, (unsigned long)fl[a].bytesAsked, (unsigned long)fl[a].bytesSd, SdTkMs(fl[a].ticks));
            if (l > 0 && l < (int)size) {
                fwrite(line, 1, (size_t)l, f);
            }
        }
    }
}

static void SdLogFsCache(FILE *f, char *line, size_t size)
{
    NtrFsDiagCache c;
    NtrFS_DiagCacheGet(&c);
    int l = snprintf(line, size,
        "# fs_cache (desde el arranque; bloques de 16 KB): fs_directo=%lu fs_ventana=%lu KB bufer=%lu | expulsados=%lu"
        " (por anticipar=%lu, ya usados=%lu) releidos=%lu (por anticipar=%lu)"
        " | anticipado: leido=%lu KB usado=%lu KB sin_usar=%lu KB (expulsado=%lu KB, en cache=%lu KB)\n",
        (unsigned long)c.direct, (unsigned long)c.windowKB, (unsigned long)c.stage, (unsigned long)c.evictions,
        (unsigned long)c.evictAhead, (unsigned long)c.evictUsed, (unsigned long)c.refaults, (unsigned long)c.refaultsAhead,
        (unsigned long)(c.aheadBytes / 1024), (unsigned long)(c.aheadUsed / 1024),
        (unsigned long)((c.aheadBytes - c.aheadUsed) / 1024), (unsigned long)(c.aheadLost / 1024),
        (unsigned long)((c.aheadBytes - c.aheadUsed - c.aheadLost) / 1024));
    fwrite(line, 1, (size_t)l, f);
}

static void SdLogFlush(int summary)
{
    FILE *f = fopen(SDLOG_PATH, "ab");
    if (f == NULL) {
        return;
    }
    if (!sSdLogStarted) {
        NtrFsDiagCache c;
        NtrFS_DiagCacheGet(&c);
        const char *h = "# frames.txt v22 (HG): '# resumen' = totales desde el arranque; '# tramo' = desde la pulsacion anterior.\n"
                        "# tiempos en ms; hist_* = ms:cuenta; pesados = frames con busy > 25 ms (medias por frame).\n"
                        "# geo_cnt = contadores de geometria (ntr_gecnt.h); geo_t_ms solo con -DNTR_GE_PROFILE.\n";
        fwrite(h, 1, strlen(h), f);
        fprintf(f, "# ajustes: fs_directo=%lu fs_ventana=%lu KB fs_banco=%d\n", (unsigned long)c.direct, (unsigned long)c.windowKB,
            Port_GetSetting(PORT_SETTING_FS_BENCH));
        sSdLogStarted = 1;
    }
    char line[1200];
    int l;
    if (summary) {
        l = snprintf(line, sizeof(line), "# resumen: frames=%lu busy>25ms=%lu busy>34ms=%lu busy>50ms=%lu spu_ms=%lu frame_ms=%lu busy_ms=%lu geo_ms=%lu raster_ms=%lu wait_ahead_ms=%lu wait_behind_ms=%lu ahead_frames=%lu draw_ms=%lu proc_ms=%lu\n",
            (unsigned long)sFramesSeen, (unsigned long)sOver25, (unsigned long)sOver34, (unsigned long)sOver50,
            (unsigned long)(sSpuTotal / 100), (unsigned long)(sSumFrame / 100), (unsigned long)(sSumBusy / 100),
            (unsigned long)(sSumGeo / 100), (unsigned long)(sSumRaster / 100),
            (unsigned long)(gPortWaitAheadTk * 1000ull / SYSCLOCK_ARM11), (unsigned long)(gPortWaitBehindTk * 1000ull / SYSCLOCK_ARM11),
            (unsigned long)gPortAheadFrames, (unsigned long)(gPortDrawUs / 1000), (unsigned long)(gPortProcUs / 1000));
        if (l > 0 && l < (int)sizeof(line)) {
            fwrite(line, 1, (size_t)l, f);
        }
        l = snprintf(line, sizeof(line), "# tramo: frames=%lu\n", (unsigned long)sSegFrames);
        fwrite(line, 1, (size_t)l, f);
        char hist[SDLOG_HIST * 12];
        SdLogHist(hist, sizeof(hist), sHistFrame);
        fputs("# hist_frame_ms:", f);
        fputs(hist, f);
        fputs("\n", f);
        SdLogHist(hist, sizeof(hist), sHistBusy);
        fputs("# hist_busy_ms:", f);
        fputs(hist, f);
        fputs("\n", f);
        if (sHeavyN > 0) {
            double n = (double)sHeavyN;
            #define HVT(k) ((double)sHeavy[k] / 100.0 / n)
            #define HVC(k) ((double)sHeavy[k] / n)
            l = snprintf(line, sizeof(line),
                "# pesados: n=%lu busy=%.2f game=%.2f render=%.2f flush=%.2f geo=%.2f raster=%.2f fs=%.2f compose=%.2f draw2d=%.2f present=%.2f verts=%.0f poly_in=%.0f poly_out=%.0f lights=%.0f\n",
                (unsigned long)sHeavyN, HVT(HV_BUSY), HVT(HV_GAME), HVT(HV_RENDER), HVT(HV_FLUSH), HVT(HV_GEO), HVT(HV_RASTER),
                HVT(HV_FS), HVT(HV_COMPOSE), HVT(HV_DRAW2D), HVT(HV_PRESENT), HVC(HV_VERTS), HVC(HV_POLYIN), HVC(HV_POLYOUT), HVC(HV_LIGHTS));
            #undef HVT
            #undef HVC
        } else {
            l = snprintf(line, sizeof(line), "# pesados: n=0\n");
        }
        fwrite(line, 1, (size_t)l, f);
        SdLogGeoLines(f, line, sizeof(line));
        SdLogGeoExtra(f, line, sizeof(line));
        SdLogGpu(f);
        SdLogAudio(f, line, sizeof(line));
        for (int k = 0; k < 24; k++) {
            if (gPortExtCnt[k] == 0) {
                continue;
            }
            u32 q = gPortExtKey[k];
            l = snprintf(line, sizeof(line),
                "# ext_modos: motor%u bg%u abajo=%u panel=%u scrollX=%u scrollY=%u izq=%u der=%u dec=%u%u cache=%u hofs!=0:%u s1=%u frames=%lu (modo 0=estirar 1=continuar mapa 2=nada; tramo)\n",
                (unsigned)(q & 1), (unsigned)((q >> 1) & 3), (unsigned)((q >> 14) & 1), (unsigned)((q >> 13) & 1), (unsigned)((q >> 3) & 1),
                (unsigned)((q >> 4) & 1), (unsigned)((q >> 5) & 3), (unsigned)((q >> 7) & 3), (unsigned)((q >> 9) & 1), (unsigned)((q >> 10) & 1),
                (unsigned)((q >> 11) & 1), (unsigned)((q >> 12) & 1), (unsigned)(q >> 16), (unsigned long)gPortExtCnt[k]);
            if (l > 0 && l < (int)sizeof(line)) {
                fwrite(line, 1, (size_t)l, f);
            }
        }
        for (int k = 0; k < 48; k++) {
            if (gPortEdgeCnt[k] == 0) {
                continue;
            }
            u32 q = gPortEdgeKey[k];
            l = snprintf(line, sizeof(line),
                "# borde: motor%u bg%u lado%u fondo=%u scrollX=%u opaco=%u ambos=%u filas=%u-%u frames=%lu (cubos de 8 filas; 31=vacio; tramo)\n",
                (unsigned)(q & 1), (unsigned)((q >> 1) & 3), (unsigned)((q >> 3) & 1), (unsigned)((q >> 4) & 1), (unsigned)((q >> 5) & 1),
                (unsigned)((q >> 6) & 31), (unsigned)((q >> 11) & 31), (unsigned)((q >> 16) & 31), (unsigned)((q >> 21) & 31),
                (unsigned long)gPortEdgeCnt[k]);
            if (l > 0 && l < (int)sizeof(line)) {
                fwrite(line, 1, (size_t)l, f);
            }
        }
        l = snprintf(line, sizeof(line), "# picos(busy>50ms): n=%lu (filas: frame_no frame busy game geo raster fs compose draw2d tex_decodes ktexels)\n", (unsigned long)sSpikeCount);
        fwrite(line, 1, (size_t)l, f);
        if (sSpikeLen > 0) {
            fwrite(sSpikeBuf, 1, sSpikeLen, f);
        }
        l = snprintf(line, sizeof(line), "# fs: lecturas_lentas(>20ms)=%lu | precarga: leido=%lu KB cache=%lu KB parada_en=%lu/%lu motivo=%lu (0 sigue,1 fin de lista,2 presupuesto,3 sin bloque)\n",
            (unsigned long)gNtrFsSlowCount, (unsigned long)(gNtrFsPrefetched / 1024), (unsigned long)gNtrFsCacheKB,
            (unsigned long)gNtrFsPrefetchStop, (unsigned long)gNtrFsPrefetchCount, (unsigned long)gNtrFsPrefetchWhy);
        fwrite(line, 1, (size_t)l, f);
        for (u32 k = 0; k < gNtrFsSlowCount && k < 24; k++) {
            l = snprintf(line, sizeof(line), "fs_lenta f=%lu %s pos=%lu pedido=%lu leido_SD=%lu espera=%lu.%lu ms lectura=%lu.%lu ms\n",
                (unsigned long)gNtrFsSlowFrame[k], gNtrFsSlowPath[k],
                (unsigned long)gNtrFsSlowVal[k][0], (unsigned long)gNtrFsSlowVal[k][1], (unsigned long)gNtrFsSlowVal[k][2],
                (unsigned long)(gNtrFsSlowVal[k][3] / 10), (unsigned long)(gNtrFsSlowVal[k][3] % 10),
                (unsigned long)(gNtrFsSlowVal[k][4] / 10), (unsigned long)(gNtrFsSlowVal[k][4] % 10));
            fwrite(line, 1, (size_t)l, f);
        }
        gNtrFsSlowCount = 0;
        SdLogFsCache(f, line, sizeof(line));
        SdLogFsFrames(f, line, sizeof(line));
        SdLogSdBench(f, line, sizeof(line));
    }
#ifdef SDLOG_ROWS
    if (sRowLen > 0) {
        fwrite(sRowBuf, 1, sRowLen, f);
        sRowLen = 0;
    }
#endif
    fclose(f);
    /* Un tramo nuevo. */
    sSegFrames = 0;
    sHeavyN = 0;
    sSpikeLen = 0;
    sSpikeCount = 0;
    memset(sHistFrame, 0, sizeof(sHistFrame));
    memset(sHistBusy, 0, sizeof(sHistBusy));
    memset(sHeavy, 0, sizeof(sHeavy));
    memset(sGcSeg, 0, sizeof(sGcSeg));
    memset(sGcHeavy, 0, sizeof(sGcHeavy));
    sMemUsedMaxKB = 0;
    sMemLinearMinKB = 0xffffffffu;
    sVbSteps0 = gNtrLogicSteps;
    sVbRaised0 = gNtrVBlankRaised;
    sVbSkips0 = gNtrVBlankSkips;
    sAudCount = 0;
    sFsfCount = sFsfSeen = 0;
    memset(gPortExtCnt, 0, sizeof(gPortExtCnt));
    memset(gPortEdgeCnt, 0, sizeof(gPortEdgeCnt));
    memset(gPortGpuStats, 0, sizeof(gPortGpuStats));
    memset(gPortObjFrames, 0, sizeof(gPortObjFrames));
    memset(gPortObjSkipped, 0, sizeof(gPortObjSkipped));
    sGpuBubbleTk = sGpuBubbleMaxTk = 0;
    sGpuBubbleFrames = 0;
    sGpuDrawLast = gPortDrawUs;
}

static u32 SdLogBucket(u32 v10us)
{
    u32 ms = v10us / 100;
    return ms >= SDLOG_HIST ? SDLOG_HIST - 1 : ms;
}

static void SdLogAdd(u32 i)
{
    u32 n = gPortFrameLog.count;
    unsigned long gc[GC_N];
    for (int k = 0; k < GC_N; k++) {
        gc[k] = (unsigned long)(gNtrGeCnt[k] - sGcLast[k]);
        sGcLast[k] = gNtrGeCnt[k];
        sGcSeg[k] += gc[k];
    }
    u64 spuNow = gNtrSpuTicks;
    u32 spu = (u32)((spuNow - sSpuLast) * 100000ull / SYSCLOCK_ARM11); /* en unidades de 10 us */
    sSpuLast = spuNow;
    sSpuTotal += spu;
    sFramesSeen++;
    sSegFrames++;
    SdAudSample1();
    {
        static NtrFsDiagFrame fd;
        NtrFS_DiagTake(&fd);
        if (fd.readTk + fd.openTk > SDLOG_FSF_TK) {
            SdFsfKeep(n, &fd);
        }
        gNtrFsFrameNo = n + 1; /* las lecturas que vienen son del frame siguiente */
    }
    sMemUsedMaxKB = gPortPerf.heapUsedKB > sMemUsedMaxKB ? gPortPerf.heapUsedKB : sMemUsedMaxKB;
    if (gPortPerf.linearFreeKB != 0 && gPortPerf.linearFreeKB < sMemLinearMinKB) {
        sMemLinearMinKB = gPortPerf.linearFreeKB;
    }
    u32 busy = gPortFrameLog.busy[i];
    sSumFrame += gPortFrameLog.frame[i];
    sSumBusy += busy;
    sSumGeo += gPortFrameLog.geo[i];
    sSumRaster += gPortFrameLog.raster[i];
    sHistFrame[SdLogBucket(gPortFrameLog.frame[i])]++;
    sHistBusy[SdLogBucket(busy)]++;
    if (busy > 2500) {
        sOver25++;
    }
    if (busy > 3400) {
        sOver34++;
    }
    if (busy > 5000) {
        sOver50++;
    }
    if (busy > SDLOG_THRESH) {
        sHeavyN++;
        sHeavy[HV_BUSY] += busy;
        sHeavy[HV_GAME] += gPortFrameLog.game[i];
        sHeavy[HV_RENDER] += gPortFrameLog.render[i];
        sHeavy[HV_FLUSH] += gPortFrameLog.flush[i];
        sHeavy[HV_GEO] += gPortFrameLog.geo[i];
        sHeavy[HV_RASTER] += gPortFrameLog.raster[i];
        sHeavy[HV_FS] += gPortFrameLog.fs[i];
        sHeavy[HV_COMPOSE] += gPortFrameLog.compose[i];
        sHeavy[HV_DRAW2D] += gPortFrameLog.draw2d[i];
        sHeavy[HV_PRESENT] += gPortFrameLog.present[i];
        sHeavy[HV_VERTS] += gc[GC_VERTS];
        sHeavy[HV_POLYIN] += gc[GC_POLY_IN];
        sHeavy[HV_POLYOUT] += gc[GC_POLY_OUT];
        sHeavy[HV_LIGHTS] += gc[GC_LIGHTS];
        for (int k = 0; k < GC_N; k++) {
            sGcHeavy[k] += gc[k];
        }
    }
    if (busy > SDLOG_SPIKE) {
        sSpikeCount++;
        if (sSpikeLen + 160 < SDLOG_SPIKEBUF) {
            int len = snprintf(sSpikeBuf + sSpikeLen, SDLOG_SPIKEBUF - sSpikeLen,
                "%lu %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u %u\n", (unsigned long)n,
                (unsigned)(gPortFrameLog.frame[i] / 100), (unsigned)(gPortFrameLog.frame[i] % 100), (unsigned)(busy / 100), (unsigned)(busy % 100),
                (unsigned)(gPortFrameLog.game[i] / 100), (unsigned)(gPortFrameLog.game[i] % 100),
                (unsigned)(gPortFrameLog.geo[i] / 100), (unsigned)(gPortFrameLog.geo[i] % 100),
                (unsigned)(gPortFrameLog.raster[i] / 100), (unsigned)(gPortFrameLog.raster[i] % 100),
                (unsigned)(gPortFrameLog.fs[i] / 100), (unsigned)(gPortFrameLog.fs[i] % 100),
                (unsigned)(gPortFrameLog.compose[i] / 100), (unsigned)(gPortFrameLog.compose[i] % 100),
                (unsigned)(gPortFrameLog.draw2d[i] / 100), (unsigned)(gPortFrameLog.draw2d[i] % 100),
                (unsigned)gPortFrameLog.tex[0][i], (unsigned)gPortFrameLog.tex[1][i]);
            if (len > 0 && (u32)len < SDLOG_SPIKEBUF - sSpikeLen) {
                sSpikeLen += (u32)len;
            }
        }
    }
#ifdef SDLOG_ROWS
    if (busy > SDLOG_THRESH && sRowLen + 700 < sizeof(sRowBuf)) {
        int len = snprintf(sRowBuf + sRowLen, sizeof(sRowBuf) - sRowLen, "row %lu busy=%u geo=%u raster=%u verts=%lu poly_in=%lu poly_out=%lu spu=%u\n",
            (unsigned long)n, (unsigned)busy, (unsigned)gPortFrameLog.geo[i], (unsigned)gPortFrameLog.raster[i], gc[GC_VERTS], gc[GC_POLY_IN], gc[GC_POLY_OUT], (unsigned)spu);
        if (len > 0) {
            sRowLen += (u32)len;
        }
    }
#endif
    int hold = (hidKeysHeld() & (KEY_SELECT | KEY_R)) == (KEY_SELECT | KEY_R);
    if (hold && !sPrevHold) {
        SdLogFlush(1);
    }
    sPrevHold = hold;
}

#endif /* FRAMELOG_SD_H */
