/* ntr_fsdiag.h - diagnostico (solo con PORT_FRAMELOG): de donde sale el tiempo de "fs" de cada frame.
 * ntr_sys.c suma lo que lee el juego en el frame en curso; frontend/framelog_sd.h lo recoge al final de cada
 * frame con NtrFS_DiagTake y guarda en RAM los frames lentos (frames.txt v20, "fs_frame"). */
#ifndef NTR_FSDIAG_H
#define NTR_FSDIAG_H
#ifdef PORT_FRAMELOG
#include <stdint.h>

#define NTR_FSD_FILES 16 /* archivos distintos que se separan por frame; los demas se suman en "otros" */

typedef struct {
    int32_t entry; /* indice en la tabla de archivos de ntr_sys.c; -1: otros */
    uint32_t reads, bytesAsked, bytesSd;
    uint64_t ticks; /* dentro de FS_ReadFile, sin la espera del cerrojo */
} NtrFsDiagFile;

typedef struct {
    uint32_t reads; /* llamadas del juego a FS_ReadFile */
    uint32_t bytesAsked, bytesGot, bytesSd; /* pedidos, devueltos al juego, leidos de la SD */
    uint32_t sdReads; /* peticiones a la SD: piezas de 8 KB y lecturas directas */
    uint32_t hits, misses, direct; /* piezas de 8 KB que ya estaban en la cache / que se leyeron; lecturas directas */
    uint32_t ahead; /* piezas de 8 KB leidas por adelantado (fs_ventana, archivos enteros): no estan en misses */
    uint32_t evicted, reread; /* bloques expulsados de la cache; bloques que hicieron falta despues de expulsarlos */
    uint32_t opens, opensSd; /* aperturas del juego; las que abren el archivo en la SD (la primera vez) */
    uint64_t readTk; /* todo FS_ReadFile (es lo que mide la columna "fs") */
    uint64_t lockTk; /* esperando el cerrojo de la cache (lo tiene la precarga) */
    uint64_t seekTk, freadTk; /* fseek y fread a la SD */
    uint64_t openTk; /* fopen y medir el tamano en las aperturas nuevas (fuera de "fs") */
    uint32_t nFiles;
    NtrFsDiagFile file[NTR_FSD_FILES], other;
} NtrFsDiagFrame;

/* La cache desde el arranque (frames.txt v22, "# fs_cache"). Un bloque son 16 KB. */
typedef struct {
    uint32_t direct, windowKB, stage; /* fs_directo y fs_ventana en uso; 1: hay bufer de 256 KB */
    uint32_t evictions; /* bloques expulsados con datos */
    uint32_t evictAhead; /* de ellos, para hacer sitio a un bloque que solo trae lectura anticipada */
    uint32_t evictUsed; /* de ellos, los que el juego habia usado (el resto: precargados o anticipados sin usar) */
    uint32_t refaults, refaultsAhead; /* bloques que hicieron falta tras expulsarlos; de ellos, los expulsados por evictAhead */
    uint64_t aheadBytes, aheadUsed, aheadLost; /* leidos por adelantado; usados despues; expulsados sin usar */
} NtrFsDiagCache;
void NtrFS_DiagCacheGet(NtrFsDiagCache *out);

void NtrFS_DiagTake(NtrFsDiagFrame *out); /* copia lo del frame en curso y lo pone a cero */
const char *NtrFS_DiagPath(int entry);
extern uint32_t gNtrFsFrameNo; /* numero del frame en curso (lo pone framelog_sd.h) */
extern uint32_t gNtrFsSlowFrame[24]; /* el frame de cada fs_lenta */
void NtrFS_DiagSelfTest(uint32_t out[4]); /* diag9: fs_directo frente a trozos de 8 KB (ntr_sys.c) */

#endif
#endif
