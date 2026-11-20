#ifndef HG_G3D_ANM_MAT_INTERNAL_H
#define HG_G3D_ANM_MAT_INTERNAL_H

/* Shim for the decomp's nnsys/g3d_anm_mat_internal.h. The port uses ntrtwl's
 * NNSG3dMatAnmResult, which has the same layout and field names; only the
 * texture matrix helpers from the decomp's NitroSystem sources are needed. */

#include <nitro.h>
#include <nnsys.h>

typedef NNSG3dMatAnmResult G3dMatAnmResult;

#define G3D_MATANM_FLAG_TEXMTX_SCALEONE  NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SCALEONE
#define G3D_MATANM_FLAG_TEXMTX_ROTZERO   NNS_G3D_MATANM_RESULTFLAG_TEXMTX_ROTZERO
#define G3D_MATANM_FLAG_TEXMTX_TRANSZERO NNS_G3D_MATANM_RESULTFLAG_TEXMTX_TRANSZERO
#define G3D_MATANM_FLAG_TEXMTX_SET       NNS_G3D_MATANM_RESULTFLAG_TEXMTX_SET

/* three geometry commands packed into one command word */
#define G3D_GE_PACK_OP3(op0, op1, op2) ((op0) | ((op1) << 8) | ((op2) << 16))

/* texture matrix packet of the 3ds Max / XSI senders */
typedef struct G3dTexMtx44Packet {
    u32 cmd;
    u32 mtxMode;
    MtxFx44 mtx;
    u32 restoreMtxMode;
} G3dTexMtx44Packet;

typedef void (*G3dFuncTexMtxCalc)(MtxFx44 *pMtx, const G3dMatAnmResult *pResult);

extern G3dFuncTexMtxCalc gTexMtxCalcFuncs3dsMax[8];
extern G3dFuncTexMtxCalc gTexMtxCalcFuncsMaya[8];
extern G3dFuncTexMtxCalc gTexMtxCalcFuncsXsi[8];

#endif
