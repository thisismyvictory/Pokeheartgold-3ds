/*
 * NitroSystem pieces the decomp keeps that ntrtwl's reconstruction leaves
 * static or does not build: the default VRAM allocators (never installed, but
 * referenced by the decomp's data tables) and the CPU OAM transfers the g2d
 * OAM manager calls through gOamLoadFuncs.
 */
#include <nitro.h>
#include <nnsys.h>

NNSGfdTexKey AllocTexVram_(u32 szByte, BOOL is4x4comp, u32 opt)
{
    (void)szByte;
    (void)is4x4comp;
    (void)opt;
    return NNS_GFD_ALLOC_ERROR_TEXKEY;
}

int FreeTexVram_(NNSGfdTexKey key)
{
    (void)key;
    return -1;
}

NNSGfdPlttKey AllocPlttVram_(u32 szByte, BOOL is4pltt, u32 opt)
{
    (void)szByte;
    (void)is4pltt;
    (void)opt;
    return NNS_GFD_ALLOC_ERROR_PLTTKEY;
}

int FreePlttVram_(NNSGfdPlttKey key)
{
    (void)key;
    return -1;
}

void CpuLoadOAMMain_(const void *pSrc, u32 offset, u32 szByte)
{
    MIi_CpuCopy16(pSrc, (void *)(HW_OAM + offset), szByte);
}

void CpuLoadOAMSub_(const void *pSrc, u32 offset, u32 szByte)
{
    MIi_CpuCopy16(pSrc, (void *)(HW_DB_OAM + offset), szByte);
}
