/* Port de poke_overlay.c: todo el codigo esta enlazado de forma estatica. */
#include "poke_overlay.h"
void HgDbgInt(const char *s, int v);

void UnloadOverlayByID(FSOverlayID ovyId)
{
    HgDbgInt("OVY unload", (int)ovyId);
}

BOOL HandleLoadOverlay(FSOverlayID ovyId, PMOverlayLoadType loadType)
{
    HgDbgInt("OVY load", (int)ovyId);
    (void)loadType;
    return TRUE;
}

BOOL FS_LoadOverlay(MIProcessor target, FSOverlayID id)
{
    (void)target;
    (void)id;
    return TRUE;
}

BOOL FS_UnloadOverlay(MIProcessor target, FSOverlayID id)
{
    (void)target;
    (void)id;
    return TRUE;
}

u32 FS_TryLoadTable(void *p_mem, u32 size)
{
    (void)p_mem;
    (void)size;
    return 0;
}
