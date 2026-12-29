#!/usr/bin/env python3
"""frank-arcade — a CPS-2 game's two files (src/machines/cps/cps2_<game>.[ch]) out of MAME's source:
its ROMs and what its sizes are.

    tools/gen_cps2.py DIR GAME...      DIR: MAME's cps2.cpp

What MAME does not say is in GAMES. The files are then the port's own: look at them before
running this again.

Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
SPDX-License-Identifier: GPL-3.0-or-later
"""
import re, sys, os

SIX = ('Jab punch', 'Strong punch', 'Fierce punch', 'Short kick', 'Forward kick', 'Roundhouse kick')
VS = ('Light punch', 'Medium punch', 'Heavy punch', 'Light kick', 'Medium kick', 'Heavy kick')
# title, maker, accent, players, buttons, MAME's set
GAMES = {
    'avsp': ('Alien vs. Predator', 'Capcom, 1994', (0x3a, 0xa0, 0x4a), 3, ('Shot', 'Attack', 'Jump')),
    'ddtod': ('Dungeons & Dragons: Tower of Doom', 'Capcom, 1993', (0xb0, 0x50, 0x20), 4, ('Attack', 'Jump', 'Choose', 'Use')),
    'batcir': ('Battle Circuit', 'Capcom, 1997', (0x30, 0x90, 0xd0), 4, ('Attack', 'Jump')),
    '19xx': ('19XX: The War Against Destiny', 'Capcom, 1996', (0x30, 0x70, 0xc0), 2, ('Shot', 'Bomb')),
    '1944': ('1944: The Loop Master', 'Eighting/Raizing, 2000', (0x90, 0x80, 0x40), 2, ('Shot', 'Bomb'), '1944u'),
    'ssf2': ('Super Street Fighter II', 'Capcom, 1993', (0xd0, 0x40, 0x30), 2, SIX),
    'xmvsf': ('X-Men vs. Street Fighter', 'Capcom, 1996', (0xe0, 0xb0, 0x20), 2, VS),
    'mvsc': ('Marvel vs. Capcom', 'Capcom, 1998', (0xd0, 0x30, 0x40), 2, VS),
    'vsav': ('Vampire Savior', 'Capcom, 1997', (0x90, 0x30, 0xb0), 2, VS),
    'sfa3': ('Street Fighter Alpha 3', 'Capcom, 1998', (0x40, 0x60, 0xd0), 2, VS),
    'ssf2t': ('Super Street Fighter II Turbo', 'Capcom, 1994', (0xe0, 0x80, 0x20), 2, SIX),
}
HEAD = '''/*
 * frank-arcade — %s on the CPS-2 board: %s.
 *
 * After MAME's cps2.cpp (Paul Leaman, Razoola and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
'''
MONTHS = 'January February March April May June July August September October November December'.split()
num = lambda s: int(s, 0)


def main():
    src = open(sys.argv[1] + '/cps2.cpp').read()
    dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../src/machines/cps/')
    for g in sys.argv[2:]:
        title, maker, acc, players, buttons = GAMES[g][:5]
        mame = GAMES[g][5] if len(GAMES[g]) > 5 else g
        m = re.search(r'ROM_START\( *%s *\)' % mame, src)
        body = src[m.start():src.index('ROM_END', m.end())]
        line = re.search(r'GAME\( *(\d+), *%s, .*?ROT(\d+),.*?\((\w+ \d{6})\)" *,' % mame, src)
        place, yymmdd = line[3].rsplit(' ', 1)
        year = int(yymmdd[:2])
        note = '%s, %d %s %d' % (place, int(yymmdd[4:]), MONTHS[int(yymmdd[2:4]) - 1], year + (1900 if year > 50 else 2000))
        files, end, region = [], {}, None
        for l in body.splitlines():
            r = re.search(r'ROM_REGION\( *(\w+), *"(\w+)"', l)
            if r: region = r[2]; continue
            r = re.search(r'(ROM_LOAD\w*)\( *"([^"]+)", *(\w+), *(\w+), *CRC\((\w+)\)', l)
            if not r: continue
            kind, name, at, size, crc = r[1], r[2], num(r[3]), num(r[4]), '0x' + r[5]
            grp, skip = 1, 0
            if region == 'gfx':
                assert kind == 'ROM_LOAD64_WORD'
                grp, skip = 2, 6
                last = (at & ~7) + size * 4
            elif region == 'audiocpu':     # the file whole: 0-7fff, then the banks
                size, at = 0x20000, 0 if at == 0 else at - 0x8000
                last = at + size
            else: last = at + size
            end[region] = max(end.get(region, 0), last)
            files.append((name, size, crc, region, grp, skip, at))
        mb = 1 << 20
        z = {'main': (end['maincpu'] + 0xfffff) & ~0xfffff if end['maincpu'] % 0x80000 else end['maincpu'], 'gfx': (end['gfx'] + 2 * mb - 1) & ~(2 * mb - 1),
             'pcm': end['qsound'], 'z80': end['audiocpu']}
        i = 'g' + g if g[0].isdigit() else g
        c = HEAD % (title, 'its ROMs') + '#include "cps2.h"\n\n/* (the programs and the samples are little-endian words: turned round as they are put in place) */\n'
        c += 'static const rom_file_t %s_files[] = {\n' % i
        for name, size, crc, region, grp, skip, at in files:
            r = {'maincpu': 'R_MAIN', 'gfx': 'R_GFX', 'qsound': 'R_GFX', 'audiocpu': 'R_Z80', 'key': 'R_KEY'}[region]
            where = 'TILES_SIZE + %#x' % at if region == 'qsound' else '%#x' % at
            c += '    {"%s", %#x, %s, %s, 0, %d, %d, %s},\n' % (name, size, crc, r, grp, skip, where)
        c += '    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},\n};\n\n'
        c += 'const rom_set_t cps2_sets[CPS2_SETS] = {\n    {"%s", GAME_TITLE, "%s", %s_files, sizeof %s_files / sizeof *%s_files},\n};\n' % (g, note, i, i, i)
        open(dst + 'cps2_%s.c' % g, 'w').write(c)
        h = HEAD % (title, 'what is its own') + '#pragma once\n\n'
        h += '#define GAME_ID "%s"\n#define GAME_TITLE "%s"\n#define GAME_MAKER "%s"\n#define GAME_ACCENT {%s}\n' % (g, title, maker, ', '.join('%#04x' % x for x in acc))
        h += '#define GAME_PLAYERS %d\n#define GAME_BUTTONS %d\n#define GAME_BUTTON {%s}\n' % (players, len(buttons), ', '.join('"%s"' % x for x in buttons))
        if g == 'ssf2': h += '#define SAMPLES_PLAIN 1            /* its samples are bytes in their order, not words */\n'
        if line[2] == '270': h += '#define GAME_UPRIGHT 1              /* the monitor stands on its side */\n'
        h += '\n#define CPS2_SETS 1\n#define MAIN_SIZE %#xu\n#define TILES_SIZE %#xu\n#define SAMPLES_SIZE %#xu\n#define Z80_SIZE %#xu\n' % (z['main'], z['gfx'], z['pcm'], z['z80'])
        if g == '1944': h += '#define LAYER_CELLS 1               /* or there is no room for it all: its layers are in pieces of 128 bytes, too, and those that can do are 96 */\n'
        if z['gfx'] > 0x1400000: h += '#define PACKED_CELLS %d               /* its graphics are deflated by so many cells, and unpacked as they come */\n' % (8 if z['pcm'] <= 0x400000 else 16)
        if z['pcm'] > 0x400000: h += '#define PAUSE_ASIDE 1                /* little memory is left: the menus put aside the work RAM only */\n'
        open(dst + 'cps2_%s.h' % g, 'w').write(h)
        print(g, note, 'ROT' + line[2], {k: hex(v) for k, v in z.items()})


main()
