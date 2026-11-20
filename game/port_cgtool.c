/*
 * Texture matrix calculators. The decomp keeps them in its NitroSystem
 * sources; ntrtwl has the same functions but static, so the decomp's copies
 * are compiled here. The NNSi_G3dSendTexSRT* senders are already provided by
 * ntrtwl and are renamed out of the way.
 */
#include <nitro.h>
#include <nnsys.h>
#include <nnsys/g3d_anm_mat_internal.h>

#define NNSi_G3dSendTexSRT3dsMax NNSi_G3dSendTexSRT3dsMax_decomp
#define NNSi_G3dSendTexSRTXsi    NNSi_G3dSendTexSRTXsi_decomp
#define NNSi_G3dSendTexSRTMaya   NNSi_G3dSendTexSRTMaya_decomp

#include "lib/NitroSystem/src/g3d_cgtool_maya_texmtx.c"
#include "lib/NitroSystem/src/g3d_cgtool_maya_texmtx_r.c"
#include "lib/NitroSystem/src/g3d_cgtool_maya_texmtx_s.c"
#include "lib/NitroSystem/src/g3d_cgtool_maya_tex.c"
#include "lib/NitroSystem/src/g3d_cgtool_3dsmax_texmtx.c"
#include "lib/NitroSystem/src/g3d_cgtool_3dsmax.c"
#include "lib/NitroSystem/src/g3d_cgtool_xsi_texmtx.c"
#include "lib/NitroSystem/src/g3d_cgtool_xsi_texmtx_sr.c"
#include "lib/NitroSystem/src/g3d_cgtool_xsi_texmtx_t.c"
#include "lib/NitroSystem/src/g3d_cgtool_xsi.c"
