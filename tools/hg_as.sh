#!/bin/bash
# uso: hg_as.sh <fuente.s> <salida.o> <dir decomp>
src=$1; out=$2; D=$(cd "$3" && pwd)
INC="-I$D -I$D/include -I$D/asm/include -I$D/files -I$D/files/msgdata -I$D/asm -I$D/lib/include -I$D/lib/asm/include -I$D/lib/NitroDWC/asm/include -I$D/lib/MSL_C/asm/include -I$D/lib/NitroSDK/asm/include -I$D/lib/syscall/asm/include"
DEFS="-DHEARTGOLD -DGAME_REMASTER=0 -DENGLISH -DPM_KEEP_ASSERTS -DSDK_ARM9 -DSDK_FINALROM -DSDK_ASM -DPM_ASM -include hg_asm_pre.h"
sed -E 's|//.*$||; s|;[^"]*$||; s|/\*.*\*/||g; s/^[[:space:]]*\.include[[:space:]]+"([^"]+)"/#include "\1"/' "$src" \
 | arm-none-eabi-gcc -E -x assembler-with-cpp -P $DEFS -I/home/rigomar73/Documentos/pokeheartgold/hg3ds/game $INC - \
 | sed -E 's/^([[:space:]]*)\.public[[:space:]]+/\1.global /; s/^([[:space:]]*)\.rodata[[:space:]]*$/\1.section .rodata/; s/^([[:space:]]*)\.section[[:space:]]+\.version,4/\1.section .version/; s/^([[:space:]]*)\.section[[:space:]]+(\.bss[^,[:space:]]*),[0-9,]+/\1.section \2,"aw",%nobits/; s/^([[:space:]]*)\.section[[:space:]]+(\.rodata[^,[:space:]]*),[0-9,]+/\1.section \2,"a",%progbits/; s/^([[:space:]]*)\.section[[:space:]]+(\.data[^,[:space:]]*),[0-9,]+/\1.section \2,"aw",%progbits/; s/@object/%object/g; s/@function/%function/g' \
 | arm-none-eabi-as -march=armv6k -mfpu=vfp -mfloat-abi=hard $INC -o "$out" -
# alinear a 4 las secciones de datos (gas las deja en 1)
args=$(arm-none-eabi-objdump -h "$out" | awk '$1 ~ /^[0-9]+$/ && $2 ~ /^\.(text|rodata|data|bss|sdata|sbss)/ && ($7=="2**0" || $7=="2**1") {printf "--set-section-alignment %s=4 ", $2}')
[ -n "$args" ] && arm-none-eabi-objcopy $args "$out"
