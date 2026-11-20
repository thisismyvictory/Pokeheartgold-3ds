#!/bin/bash
HG=~/Documentos/pokeheartgold/pokeheartgold
S=platform/include/hgshim
for i in 1 2 3 4 5 6 7 8; do
  make -k -j$(nproc) build-3ds/pokeplatinum.elf > /tmp/hgfill.log 2>&1
  grep -oE "fatal error: [^:]+: No such" /tmp/hgfill.log | sed 's/fatal error: //; s/: No such//' | sort -u > /tmp/hgmiss.txt
  [ -s /tmp/hgmiss.txt ] || { echo "sin cabeceras faltantes (ronda $i)"; break; }
  while read h; do
    mkdir -p "$S/$(dirname $h)"
    case "$h" in
      nitro/*|nnsys/*) : > "$S/$h"; echo "vacia  $h";;
      *) src=$(find $HG/include $HG/lib -path "*/$h" 2>/dev/null | head -1)
         if [ -n "$src" ]; then ln -sf "$src" "$S/$h"; echo "enlace $h"; else : > "$S/$h"; echo "vacia  $h (no existe)"; fi;;
    esac
  done < /tmp/hgmiss.txt
done
