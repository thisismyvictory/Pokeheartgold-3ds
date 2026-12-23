/*
 * Options of the 3DS port itself (not in the DS game), shown in the game's
 * OPTIONS menu and kept in a text file of their own beside the save data, so
 * saves stay as the DS game writes them.
 */
#ifndef PORT_SETTINGS_H
#define PORT_SETTINGS_H

#include <nitro.h>

enum PortSetting {
    PORT_SETTING_3D_EDGES, /* 0: as on the DS, 1: smooth (3D drawn at twice the size) */
    PORT_SETTING_VBLANK_SKIP, /* "salto_vblank": 1 (por defecto): un paso de logica largo se salta su primera
                                 espera de VBlank, como en la DS (ntr_shim.h); 0: siempre las dos */
    PORT_SETTING_FS_DIRECT, /* "fs_directo": 1 (por defecto): lecturas de la ROM en peticiones grandes a la SD (ntr_sys.c);
                               0: en trozos de 8 KB, como antes. En Azahar hace falta 0 (NTR_FILE_PIECE, ntr_shim.h); los
                               guiones de prueba no leen settings.txt: "setting fs_directo 0" en el guion */
    PORT_SETTING_FS_WINDOW, /* "fs_ventana": con fs_directo=1, KB que se leen en un fallo de la cache: 8, 32, 64 (por
                               defecto) o 128 */
    PORT_SETTING_FS_BENCH, /* "fs_banco": 1: al arrancar mide la SD y prueba fs_directo (solo en el build de diagnostico,
                              10-15 s); 0 (por defecto): no */
    PORT_SETTING_COUNT,
};

/* The settings file; read now, written when a setting changes. */
void Port_SetSettingsFile(const char *path);

int Port_GetSetting(int setting);
void Port_SetSetting(int setting, int value);
/* The setting a settings file calls `name` ("3d_edges"), or -1. */
int Port_SettingByName(const char *name);

/* A game string from plain ASCII text (letters, digits, space, newline and
 * the punctuation .,!?-:/'), for the port's own menu text. */
struct String;
struct String *Port_NewString(const char *ascii, u32 heapID);

#endif
