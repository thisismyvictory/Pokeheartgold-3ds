/* Paths on the SD card. HeartGold keeps its own folder: the Platinum port used sdmc:/3ds/pokeplat/ (and
 * sdmc:/pokeplat_* for test runs), sharing them would make one game read the other's save and settings. */
#ifndef PORT_SD_PATHS_H
#define PORT_SD_PATHS_H

/* The folder as FSUSER paths name it (no "sdmc:"), for the hang watcher, which writes without stdio. */
#define PORT_SD_DIR_FS "/3ds/pokehg"
#define PORT_SD_DIR "sdmc:" PORT_SD_DIR_FS
#define PORT_SD_SAVE PORT_SD_DIR "/pokehg.sav"
#define PORT_SD_SETTINGS PORT_SD_DIR "/settings.txt"
#define PORT_SD_FRAMES PORT_SD_DIR "/frames.txt"
#define PORT_SD_HANG_FS PORT_SD_DIR_FS "/cuelgue.txt"
#ifdef PORT_FRAMELOG
#define PORT_SD_BOTTOM_DIAG PORT_SD_DIR "/bottom_screen_diag.txt" /* frontend/gpu2d_3ds.c */
#endif

/* Test runs (frontend/main_3ds.c, LoadTestScript). */
#define PORT_SD_TEST_SCRIPT "sdmc:/pokehg_script.txt"
#define PORT_SD_TEST_SAVE_IN "sdmc:/pokehg_test_save.sav"
#define PORT_SD_TEST_DIR "sdmc:/pokehg_dumps"

#endif
