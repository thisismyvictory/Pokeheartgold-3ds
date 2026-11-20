#!/usr/bin/env python3
"""Resuelve choques de declaraciones del decomp con el SDK de ntrtwl."""
import os, re, sys
HG = os.path.expanduser("~/Documentos/pokeheartgold/pokeheartgold")
log = open(sys.argv[1], errors="replace").read()
pat = re.compile(r"^(\S+?):(\d+):\d+: error: (?:conflicting types for|redefinition of) '([^']+)'", re.M)
todo, manual = {}, []
for path, line, name in pat.findall(log):
    if name.startswith("struct "):
        continue
    if path.startswith("../pokeheartgold/"):
        real = os.path.join(HG, path[len("../pokeheartgold/"):])
    elif path.startswith("build-3ds/gamesrc/"):
        real = os.path.join(HG, "src", path[len("build-3ds/gamesrc/"):])
    elif path.startswith("platform/include/hgshim/"):
        real = os.path.realpath(path)
    else:
        continue
    if os.path.exists(real):
        todo.setdefault(real, set()).add((int(line), name))
n = 0
for real, items in todo.items():
    lines = open(real).read().split("\n")
    for line, name in sorted(items, reverse=True):
        text = lines[line - 1]
        if text.startswith("// hgport"):
            continue
        if re.match(r"^[A-Za-z_].*\)\s*;\s*$", text) and "{" not in text:
            lines[line - 1] = "// hgport: " + text; n += 1
        elif re.match(r"^static\s+inline\b", text):
            j, depth, seen = line - 1, 0, False
            while j < len(lines):
                depth += lines[j].count("{") - lines[j].count("}")
                seen = seen or "{" in lines[j]
                if seen and depth <= 0:
                    break
                j += 1
            for k in range(line - 1, j + 1):
                lines[k] = "// hgport: " + lines[k]
            n += 1
        else:
            manual.append("%s:%d %s" % (real.replace(HG + "/", ""), line, name))
    open(real, "w").write("\n".join(lines))
open("/tmp/hg_defs.txt", "w").write("\n".join(sorted(set(manual))) + "\n")
print("arregladas:", n, " a mano:", len(set(manual)))
