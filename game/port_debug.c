/* Vistas de solo lectura para las pruebas (simplificadas para HeartGold). */
#include <nitro.h>

void Port_DebugTouchState(u16 *x, u16 *y, u16 *pressed, u16 *held, BOOL *autoSampling)
{
    *x = 0;
    *y = 0;
    *pressed = 0;
    *held = 0;
    *autoSampling = FALSE;
}

void Port_DebugVBlankTasks(int *freeSlots, int *locked)
{
    *freeSlots = 0;
    *locked = 0;
}

BOOL Port_DebugPlayerPos(int *map, int *x, int *z, int *dir)
{
    *map = 0;
    *x = 0;
    *z = 0;
    *dir = 0;
    return FALSE;
}
