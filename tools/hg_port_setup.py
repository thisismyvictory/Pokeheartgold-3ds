#!/usr/bin/env python3
"""Adapta el port de Platino al decomp de HeartGold (idempotente)."""
import os, re, shutil, sys

HOME = os.path.expanduser("~")
HG = os.path.join(HOME, "Documentos/pokeheartgold/pokeheartgold")
POKE = os.path.join(HOME, "Documentos/poke_port")
os.chdir(os.path.join(HOME, "Documentos/pokeheartgold/hg3ds"))

lsf = open(os.path.join(HG, "main.lsf")).read()
objs = re.findall(r"Object (\S+)\.o", lsf)
game = [o[4:] + ".c" for o in objs if o.startswith("src/") and os.path.exists(os.path.join(HG, o + ".c"))]
lib = [o[4:] + ".c" for o in objs if o.startswith("lib/src/") and os.path.exists(os.path.join(HG, o + ".c"))]

def mk_list(name, items):
    out = name + " := \\\n"
    out += " \\\n".join("        " + i for i in items) + "\n"
    return out

with open("hg_game_srcs.mk", "w") as f:
    f.write("# Generado por tools/hg_port_setup.py desde main.lsf de HeartGold.\n")
    f.write(mk_list("HG_GAME_SRCS", game))
    f.write(mk_list("HG_LIB_SRCS", [l[4:] if l.startswith("src/") else l for l in lib]) if False else mk_list("HG_LIB_SRCS", lib))
print("juego:", len(game), "lib/src:", len(lib))

s = open("sources.mk").read()
orig = s

def sub(pattern, repl, flags=0, count=1):
    global s
    new, n = re.subn(pattern, lambda m: repl, s, count=count, flags=flags)
    if n == 0:
        print("AVISO: no encontrado:", pattern[:60])
    s = new

if "hg_game_srcs.mk" not in s:
    sub(r"DECOMP \?= [^\n]*", "DECOMP ?= ../pokeheartgold")
    sub(r"NITROSDK \?= [^\n]*", "NITROSDK ?= " + POKE + "/NitroSDK")
    sub(r"NITROSYSTEM \?= [^\n]*", "NITROSYSTEM ?= " + POKE + "/NitroSystem")
    sub(r"DECOMP_GEN \?= [^\n]*", "DECOMP_GEN ?= ../pokeheartgold")
    sub(r"PORT_REPLACED := [^\n]*", "PORT_REPLACED := heap.c poke_overlay.c")
    sub(r"GAME_SRCS := [^\n]*",
        "include hg_game_srcs.mk\nGAME_SRCS := $(filter-out $(PORT_REPLACED),$(HG_GAME_SRCS))")
    sub(r"LIB_SRCS := [^\n]*", "LIB_SRCS := $(HG_LIB_SRCS)")
    sub(r"\n[^\n]*game/port_boot\.c \\", "")
    sub(r"\n[^\n]*trainer_ai_script\.c \\", "")
    sub(r"\$\(GEN_DIR\)/trainer_ai_script\.c:[^\n]*\n[^\n]*\n", "")
    sub(r"\n[^\n]*species\.h[^\n]*", "")
    sub(r"INCLUDES := -Iplatform/include.*?\$\(WIFI_INCLUDES\)",
        "INCLUDES := -Iplatform/include -Igame $(PATCHED_INCLUDES) -I$(GEN_DIR) -I$(GEN_DIR)/sdkfwd -I$(NITROSYSTEM)/include \\\n"
        "        -I$(DECOMP)/include -I$(DECOMP) -I$(DECOMP)/files -I$(DECOMP)/src/data \\\n"
        "        -I$(DECOMP)/lib/include/dwc -I$(DECOMP)/lib/include/nitrowifi -I$(DECOMP)/lib/include/cps -I$(DECOMP)/lib/include/vct",
        flags=re.S)
    sub(r"PREFIX_HEADER := [^\n]*", "PREFIX_HEADER :=")
    sub(r"-DPOKEPLATINUM_GENERATED_ENUM -DPOKEPLATINUM_REVISION=1 ", "")
    sub(r"-DGAME_VERSION=VERSION_PLATINUM -DGAME_LANGUAGE=LANGUAGE_ENGLISH",
        "-DHEARTGOLD -DGAME_REMASTER=0 -DENGLISH")
    open("sources.mk", "w").write(s)
    print("sources.mk actualizado")

# game/
for p in ("game/port_boot.c", "game/stubs/implicit_stubs.c", "game/stubs/net_stubs.c"):
    if os.path.exists(p):
        os.remove(p)
open("game/port_overlay.c", "w").write('''/* Port de poke_overlay.c: todo el codigo esta enlazado de forma estatica. */
#include "poke_overlay.h"

void UnloadOverlayByID(FSOverlayID ovyId)
{
    (void)ovyId;
}

BOOL HandleLoadOverlay(FSOverlayID ovyId, PMOverlayLoadType loadType)
{
    (void)ovyId;
    (void)loadType;
    return TRUE;
}
''')
open("game/port_debug.c", "w").write('''/* Vistas de solo lectura para las pruebas (simplificadas para HeartGold). */
#include <nitro.h>

void Port_DebugTouchState(u16 *x, u16 *y, u16 *pressed, u16 *held, BOOL *autoSampling)
{
    *x = 0;
    *y = 0;
    *pressed = 0;
    *held = 0;
    *autoSampling = FALSE;
}

void Port_DebugVBlankTasks(int *freeSlots, int *locked)
{
    *freeSlots = 0;
    *locked = 0;
}

BOOL Port_DebugPlayerPos(int *map, int *x, int *z, int *dir)
{
    *map = 0;
    *x = 0;
    *z = 0;
    *dir = 0;
    return FALSE;
}
''')
open("platform/include/MSL.h", "w").write('''/* Sustituto de la cabecera MSL de Metrowerks: usa la libc del port. */
#ifndef PORT_MSL_H
#define PORT_MSL_H
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <wchar.h>
#endif
''')

# parches de juego de Platino: se quitan (se conservan los de SDK/NitroSystem)
if os.path.isdir("patches"):
    for e in os.listdir("patches"):
        p = os.path.join("patches", e)
        if e in ("nitrosdk", "nitrosystem"):
            continue
        shutil.rmtree(p) if os.path.isdir(p) else os.remove(p)
print("listo")
