/*
 * Vigilante de cuelgues (diag46): el anillo de marcas de las esperas del
 * hilo principal (platform/include/port_watch.h). Solo escribe memoria; lo
 * lee y lo vuelca el vigilante del front end.
 */
#include "ntr_shim.h"

#ifdef PORT_FRAMELOG

PortWatchState gPortWatch;

static _Thread_local int tMain;

void PortWatch_SetMainThread(void)
{
    tMain = 1;
}

static PortWatchMark *LastMark(void)
{
    u32 head = gPortWatch.head;
    return head != 0 ? &gPortWatch.ring[(head - 1) % PORT_WATCH_RING] : NULL;
}

static PortWatchMark *PushMark(u32 id, const char *name, uintptr_t caller, u32 kind, u64 first, u64 last, u32 iters)
{
    u32 head = gPortWatch.head;
    PortWatchMark *m = &gPortWatch.ring[head % PORT_WATCH_RING];
    m->name = name;
    m->id = id;
    m->kind = kind;
    m->caller = caller;
    m->beat = m->lastBeat = gPortWatch.heartbeat;
    m->enters = 1;
    m->iters = iters;
    m->first = first;
    m->last = last;
    __atomic_store_n(&gPortWatch.head, head + 1, __ATOMIC_RELEASE);
    return m;
}

static int IsLong(u64 from, u64 now)
{
    return now - from > 5 * NtrHost_TicksPerSecond();
}

void PortWatch_Spin(uint32_t id, const char *name, void *caller)
{
    if (!tMain) {
        return;
    }
    u64 now = NtrHost_Ticks();
    u32 beat = gPortWatch.heartbeat;
    uintptr_t from = (uintptr_t)caller;
    PortWatchMark *m = LastMark();
    if (gPortWatch.curActive && gPortWatch.curId == id && gPortWatch.curCaller == from && gPortWatch.curBeat == beat) {
        /* Otra vuelta del mismo bucle. */
        gPortWatch.curIters++;
        if (m != NULL && m->kind == 0 && m->id == id && m->caller == from) {
            m->iters++;
            m->last = now;
        }
        if (!gPortWatch.curLong && IsLong(gPortWatch.curStart, now)) {
            gPortWatch.curLong = 1;
            PushMark(id, name, from, 1, gPortWatch.curStart, now, gPortWatch.curIters);
        }
        return;
    }
    /* Una espera nueva. */
    gPortWatch.curActive = 0;
    gPortWatch.curName = name;
    gPortWatch.curId = id;
    gPortWatch.curCaller = from;
    gPortWatch.curBeat = beat;
    gPortWatch.curStart = now;
    gPortWatch.curIters = 1;
    gPortWatch.curLong = 0;
    gPortWatch.curActive = 1;
    if (m != NULL && m->kind == 0 && m->id == id && m->caller == from) {
        m->enters++;
        m->iters++;
        m->lastBeat = beat;
        m->last = now;
    } else {
        PushMark(id, name, from, 0, now, now, 1);
    }
}

void PortWatch_End(uint32_t id)
{
    if (!tMain || !gPortWatch.curActive || gPortWatch.curId != id) {
        return;
    }
    u64 now = NtrHost_Ticks();
    if (!gPortWatch.curLong && IsLong(gPortWatch.curStart, now)) {
        PushMark(id, gPortWatch.curName, gPortWatch.curCaller, 1, gPortWatch.curStart, now, gPortWatch.curIters);
    }
    gPortWatch.curActive = 0;
    gPortWatch.endName = gPortWatch.curName;
    gPortWatch.endId = id;
    gPortWatch.endTick = now;
}

#endif /* PORT_FRAMELOG */
