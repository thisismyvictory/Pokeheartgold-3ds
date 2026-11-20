/* Declaraciones que HeartGold espera del SDK y que ntrtwl no trae. */
#ifndef HG_DECLS_H
#define HG_DECLS_H
#undef ALIGN
#define ALIGN(n) __attribute__((aligned(n)))
#ifndef FS_DMA_NOT_USE
#define FS_DMA_NOT_USE ((u32)0xffffffff)
#endif
#ifndef CARD_BACKUP_TYPE_FLASH_4MBITS_EX
#define CARD_BACKUP_TYPE_FLASH_4MBITS_EX ((CARDBackupType)(CARD_BACKUP_TYPE_FLASH_4MBITS | (255 << CARD_BACKUP_TYPE_VENDER_SHIFT)))
#endif
u32 FS_TryLoadTable(void *p_mem, u32 size);
struct FSArchive *FS_FindArchive(const char *path, int offset);
BOOL FS_LoadOverlay(MIProcessor target, FSOverlayID id);
BOOL FS_UnloadOverlay(MIProcessor target, FSOverlayID id);
int CARD_SpiWaitGetStatus(void);
#endif
