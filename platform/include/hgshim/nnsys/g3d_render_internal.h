#ifndef HG_G3D_RENDER_INTERNAL_H
#define HG_G3D_RENDER_INTERNAL_H
#include <nnsys/g3d_internal.h>
static inline G3dResMat *G3dGetResMat(const NNSG3dResMdl *pResMdl) {
    return (G3dResMat *)((u8 *)pResMdl + pResMdl->ofsMat);
}
static inline G3dResMatData *G3dGetResMatDataByIdx(void *pResMat, u32 idx) {
    return (G3dResMatData *)NNS_G3dGetResDataByIdx((const NNSG3dResDict *)pResMat, idx);
}
#endif
