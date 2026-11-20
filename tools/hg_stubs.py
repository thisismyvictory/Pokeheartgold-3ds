#!/usr/bin/env python3
import re, sys
undef, out = sys.argv[1], sys.argv[2]
syms = sorted({l.strip() for l in open(undef) if l.strip()})
data_re = re.compile(r"^(g[A-Z]|ov\d+_[0-9A-Fa-f]{8}$|s[A-Z])")
func_override = re.compile(r"^gs[A-Z]")
f = open(out, "w")
f.write("/* Generado por tools/hg_stubs.py; no editar. */\n")
for s in syms:
    if data_re.match(s) and not func_override.match(s):
        size = 256 if s.startswith("gChatStr") or s.startswith("gLobbyStr") else 4096
        f.write("char %s[%d] __attribute__((aligned(16)));\n" % (s, size))
    else:
        f.write('__asm__(".text\\n.arm\\n.global %s\\n.type %s,%%function\\n%s:\\n'
                ' push {r0-r4,lr}\\n ldr r0,=.LS_%s\\n bl HgStubHit\\n pop {r0-r4,lr}\\n'
                ' mov r0,#0\\n mov r1,#0\\n bx lr\\n .ltorg\\n'
                '.section .rodata\\n.LS_%s: .asciz \\"%s\\"\\n.text\\n");\n' % (s, s, s, s, s, s))
