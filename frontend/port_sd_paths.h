/* Paths on the SD card. HeartGold keeps its own folder: the Platinum port used sdmc:/3ds/pokeplat/ (and
 * sdmc:/pokeplat_* for test runs), sharing them would make one game read the other's save and settings. */
#ifndef PORT_SD_PATHS_H
#define PORT_SD_PATHS_H

#define PORT_SD_DIR "sdmc:/3ds/pokehg"
#define PORT_SD_SAVE PORT_SD_DIR "/pokehg.sav"
#define PORT_SD_SETTINGS PORT_SD_DIR "/settings.txt"
#define PORT_SD_FRAMES PORT_SD_DIR "/frames.txt"
#define PORT_SD_HANG PORT_SD_DIR "/cuelgue.txt"
#define PORT_SD_BOTTOM_DIAG PORT_SD_DIR "/bottom_screen_diag.txt"

/* Test runs (frontend/main_3ds.c, LoadTestScript). */
#define PORT_SD_TEST_SCRIPT "sdmc:/pokehg_script.txt"
#define PORT_SD_TEST_SAVE_IN "sdmc:/pokehg_test_save.sav"
#define PORT_SD_TEST_DIR "sdmc:/pokehg_dumps"

#endif
