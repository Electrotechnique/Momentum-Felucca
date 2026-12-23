#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Momentum-Felucca: which of the unity build's functions run from ITCM (tightly coupled RAM).

Teensy runs all code from ITCM unless told otherwise, and RAM1 (ITCM + DTCM) cannot hold Felucca's UI, the USB host,
SD and display libraries as well. The audio path stays in ITCM: every function defined in the sources src/felucca_core.c
includes before the UI (engines, voices, FX, the sequencer, the audio block), followed through their own #includes,
plus fel_render. The rest of felucca_core.c runs from flash (through the cache), as Felucca's UI does on the FM-1.

Writes the list between the markers in momentum_felucca.ld. Run after changing the sources:
    python tools/gen_itcm.py"""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'src')
CORE = os.path.join(SRC, 'felucca_core.c')
LD = os.path.join(ROOT, 'momentum_felucca.ld')
STOP = 'port/port_panel.h'            # the first include of the UI part
EXTRA = ['fel_render', 'shed_voice', 'shed_check']

inc_re = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)
fn_re = re.compile(r'^(?:static\s+|inline\s+|__attribute__\s*\(\([^)]*\)\)\s*)*[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{',
                   re.M)


def files_from(path, seen):
    if path in seen or not os.path.exists(path):
        return
    seen.append(path)
    text = open(path, encoding='utf-8', errors='replace').read()
    for m in inc_re.finditer(text):
        files_from(os.path.normpath(os.path.join(os.path.dirname(path), m.group(1))), seen)


def main():
    core = open(CORE, encoding='utf-8').read()
    roots = []
    for m in inc_re.finditer(core):
        if m.group(1) == STOP:
            break
        roots.append(os.path.normpath(os.path.join(SRC, m.group(1))))
    files = []
    for r in roots:
        files_from(r, files)
    names = set(EXTRA)
    for f in files:
        text = open(f, encoding='utf-8', errors='replace').read()
        text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
        for m in fn_re.finditer(text):
            n = m.group(1)
            if n not in ('if', 'for', 'while', 'switch', 'return', 'sizeof'):
                names.add(n)
    lines = []
    for n in sorted(names):
        lines.append('\t\t*felucca_core.c.o(.text.%s .text.%s.*)' % (n, n))
    ld = open(LD, encoding='utf-8').read()
    a = ld.index('/* ITCM-BEGIN')
    a = ld.index('\n', a) + 1
    b = ld.index('\t\t/* ITCM-END')
    ld = ld[:a] + '\n'.join(lines) + '\n' + ld[b:]
    open(LD, 'w', encoding='utf-8', newline='\n').write(ld)
    print('%d functions from %d files' % (len(names), len(files)))


main()
