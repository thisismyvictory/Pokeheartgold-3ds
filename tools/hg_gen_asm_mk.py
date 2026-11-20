#!/usr/bin/env python3
import os, re
HG = os.path.expanduser("~/Documentos/pokeheartgold/pokeheartgold")
EXCL = re.compile(r"nintendo_wfc_connect_data|NitroSDK/asm/fx_sincos|lib/NitroDWC|lib/MSL_C|lib/asm/(vct|wifi|msl)")
objs = re.findall(r"Object (\S+)\.o", open(HG + "/main.lsf").read())
s = [o + ".s" for o in objs if not os.path.exists(HG + "/" + o + ".c") and os.path.exists(HG + "/" + o + ".s") and not EXCL.search(o)]
with open("hg_asm_srcs.mk", "w") as f:
    f.write("HG_ASM_SRCS := \\\n" + " \\\n".join("        " + x for x in s) + "\n")
    f.write("HG_ASM_OBJS := $(patsubst %.s,$(BUILD)/obj/hgasm/%.o,$(HG_ASM_SRCS))\n")
    f.write("$(BUILD)/obj/hgasm/%.o: $(DECOMP)/%.s tools/hg_as.sh\n\t@mkdir -p $(dir $@)\n\ttools/hg_as.sh $< $@ $(DECOMP)\n")
print(len(s), "archivos .s")
