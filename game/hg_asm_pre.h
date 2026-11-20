#include <nitro/fs/overlay.h>
#undef FS_EXTERN_OVERLAY
#undef FS_OVERLAY_ID
#define FS_EXTERN_OVERLAY(name)
#define FS_OVERLAY_ID(name) 0
