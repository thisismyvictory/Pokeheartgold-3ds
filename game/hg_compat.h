/* Diferencias entre las cabeceras de ntrtwl y las de HeartGold. */
#ifndef HG_COMPAT_H
#define HG_COMPAT_H
#include <nitro.h>
#include <nnsys.h>
#define GX_PLANEMASK_ALL (GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ)
#define OS_IE_VBLANK OS_IE_V_BLANK
#define OS_IE_HBLANK OS_IE_H_BLANK
#define mapingType mappingType
#define SndArcWaveArcInfo NNSSndArcWaveArcInfo
#define WmParentParam WMParentParam
#define WmScanParam WMScanParam
#define WmScanExParam WMScanExParam
#define WmStatus WMStatus
#define WmCallback WMCallback
#define SndStrm NNSSndStrm
#define G2dCharCanvas NNSG2dCharCanvas
#define G2dTextCanvas NNSG2dTextCanvas
#define G2dFontGlyph NNSG2dFontGlyph
#define G2dFont NNSG2dFont

#endif
