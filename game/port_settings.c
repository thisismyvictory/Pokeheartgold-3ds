/*
 * The port's own options (port_settings.h), as "name=value" lines.
 */
#include "port_settings.h"

#include <stdio.h>
#include <string.h>

#include "constants/charcode.h"
#include "string_util.h"

static const char *const sNames[PORT_SETTING_COUNT] = {
    "3d_edges",
    "salto_vblank",
    "fs_directo",
    "fs_ventana",
    "fs_banco",
};

static int sValues[PORT_SETTING_COUNT] = { /* los que no estan en el fichero */
    [PORT_SETTING_VBLANK_SKIP] = 1,
    [PORT_SETTING_FS_DIRECT] = 1,
    [PORT_SETTING_FS_WINDOW] = 64,
};
static char sPath[256];

void Port_SetSettingsFile(const char *path)
{
    snprintf(sPath, sizeof(sPath), "%s", path);
    FILE *f = fopen(sPath, "r");
    if (f == NULL) {
        return;
    }
    char line[128];
    while (fgets(line, sizeof(line), f) != NULL) {
        char *eq = strchr(line, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = '\0';
        for (int i = 0; i < PORT_SETTING_COUNT; i++) {
            if (strcmp(line, sNames[i]) == 0) {
                sscanf(eq + 1, "%d", &sValues[i]);
            }
        }
    }
    fclose(f);
}

int Port_SettingByName(const char *name)
{
    for (int i = 0; i < PORT_SETTING_COUNT; i++) {
        if (strcmp(name, sNames[i]) == 0) {
            return i;
        }
    }
    return -1;
}

int Port_GetSetting(int setting)
{
    return sValues[setting];
}

void Port_SetSetting(int setting, int value)
{
    if (sValues[setting] == value) {
        return;
    }
    sValues[setting] = value;
    if (sPath[0] == '\0') {
        return;
    }
    FILE *f = fopen(sPath, "w");
    if (f == NULL) {
        return;
    }
    for (int i = 0; i < PORT_SETTING_COUNT; i++) {
        fprintf(f, "%s=%d\n", sNames[i], sValues[i]);
    }
    fclose(f);
}
