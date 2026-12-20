/*
 * Vigilante de cuelgues (diag46): marcas de las esperas del hilo principal.
 *
 * Cada bucle de espera conocido llama a PORT_SPIN(id, "nombre") en cada
 * vuelta (y a PORT_SPIN_END(id) al salir); una llamada bloqueante, a
 * PORT_SPIN antes y PORT_SPIN_END despues. Solo cuentan las del hilo
 * principal (PortWatch_SetMainThread); en los demas hilos no hacen nada.
 * La ruta caliente solo escribe memoria: ni snprintf ni E/S.
 *
 * Las marcas van a un anillo de PORT_WATCH_RING entradas; vueltas seguidas
 * de la misma espera (mismo id y llamador) se suman en una entrada. Una
 * espera de mas de 5 s deja ademas una entrada "larga". El latido sube una
 * vez por frame (NtrHost_VBlank); el vigilante del front end (main_3ds.c)
 * lo mira y, si se para, vuelca todo esto a la SD.
 */
#ifndef PORT_WATCH_H
#define PORT_WATCH_H

#include <stdint.h>

#define PORT_WATCH_RING 32

enum PortWatchId {
    /* port */
    PW_OS_WAITIRQ = 1,
    PW_C3D_FRAMEBEGIN,
    PW_C3D_FRAMEEND,
    PW_APT_MAINLOOP,
    PW_WORKER2D_DONE,
    PW_WORKER2D_DONE2,
    PW_LOCK_SAVE,
    PW_LOCK_FS,
    PW_RASTER3D_JOB,
    PW_GPU3D_READBACK,
    /* NitroSDK, snd_command.c (patches/nitrosdk/snd_command.c.patch) */
    PW_SND_RECV_BLOCK = 20,
    PW_SND_ALLOC_CMD,
    PW_SND_FLUSH_QUEUE,
    PW_SND_FLUSH_PXI,
    PW_SND_WAIT_PROC,
    PW_SND_WAIT_FREE,
    PW_SND_INIT_PXI,
    PW_SND_REQ_PROC,
};

typedef struct PortWatchMark {
    const char *name;
    uint32_t id;
    uint32_t kind; /* 0 espera, 1 larga (mas de 5 s) */
    uintptr_t caller; /* direccion de retorno de la funcion con el bucle */
    uint32_t beat, lastBeat; /* latido de la primera y la ultima vuelta */
    uint32_t enters, iters;
    uint64_t first, last; /* NtrHost_Ticks */
} PortWatchMark;

typedef struct PortWatchState {
    volatile uint32_t heartbeat;
    volatile uint32_t head; /* marcas escritas; la ultima es ring[(head - 1) % PORT_WATCH_RING] */
    PortWatchMark ring[PORT_WATCH_RING];
    /* La espera en curso del hilo principal. */
    const char *volatile curName;
    volatile uint32_t curId, curActive, curBeat, curIters, curLong;
    volatile uintptr_t curCaller;
    volatile uint64_t curStart;
    /* La ultima espera de la que salio. */
    const char *volatile endName;
    volatile uint32_t endId;
    volatile uint64_t endTick;
} PortWatchState;

#ifdef PORT_FRAMELOG
extern PortWatchState gPortWatch;
#endif

/* Solo en la compilacion de diagnosticos (-DPORT_FRAMELOG); sin ella las marcas no hacen nada. */
#ifdef PORT_FRAMELOG
void PortWatch_SetMainThread(void);
void PortWatch_Spin(uint32_t id, const char *name, void *caller);
void PortWatch_End(uint32_t id);

#define PORT_SPIN(id, name) PortWatch_Spin((id), (name), __builtin_return_address(0))
#define PORT_SPIN_FROM(id, name, caller) PortWatch_Spin((id), (name), (caller))
#define PORT_SPIN_END(id) PortWatch_End(id)
#define PORT_WATCH_BEAT() (gPortWatch.heartbeat++)
#else
#define PortWatch_SetMainThread() ((void)0)
#define PORT_SPIN(id, name) ((void)0)
#define PORT_SPIN_FROM(id, name, caller) ((void)0)
#define PORT_SPIN_END(id) ((void)0)
#define PORT_WATCH_BEAT() ((void)0)
#endif

#endif /* PORT_WATCH_H */
