#!/usr/bin/env python3
"""frank-arcade — a CPS-1 game's two files (src/machines/cps/cps1_<game>.[ch]) out of MAME's source:
its ROMs, which graphics are where, its CPS-B registers, its switches.

    tools/gen_cps1.py DIR GAME...      DIR: MAME's cps1.cpp, cps1_v.cpp and kabuki.cpp

What MAME does not say is in GAMES. The files are then the port's own: look at them before
running this again.

Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
SPDX-License-Identifier: GPL-3.0-or-later
"""
import re, sys, os

# title, maker, accent, players, buttons, kabuki key, note
GAMES = {
    'kod': ('The King of Dragons', 'Capcom, 1991', (0xc0, 0x30, 0x30), 3, ('Attack', 'Guard')),
    'knights': ('Knights of the Round', 'Capcom, 1991', (0x40, 0x70, 0xd0), 3, ('Attack', 'Jump')),
    'ghouls': ("Ghouls'n Ghosts", 'Capcom, 1988', (0x70, 0x40, 0xb0), 2, ('Attack', 'Jump')),
    'strider': ('Strider', 'Capcom, 1989', (0x20, 0x80, 0xc0), 2, ('Attack', 'Jump', 'Unused')),
    'mercs': ('Mercs', 'Capcom, 1990', (0x70, 0x90, 0x30), 3, ('Attack', 'Mega Crash')),
    '1941': ('1941: Counter Attack', 'Capcom, 1990', (0x30, 0x90, 0xc0), 2, ('Attack', 'Special')),
    'msword': ('Magic Sword', 'Capcom, 1990', (0xc0, 0x90, 0x30), 2, ('Attack', 'Jump', 'Unused')),
    'wof': ('Warriors of Fate', 'Capcom, 1992', (0xb0, 0x70, 0x20), 3, ('Attack', 'Jump')),
    'slammast': ('Saturday Night Slam Masters', 'Capcom, 1993', (0xd0, 0x40, 0x20), 4, ('Hold', 'Attack', 'Jump')),
}
HELP = {
    'Difficulty': 'How hard the game is.', 'Lives': 'Lives a credit gives.', 'Bonus life': 'Points a life is given for.',
    'Demo sounds': 'Sound while nobody plays.', 'Continue': 'A lost game can be gone on with, for a coin.',
    'Free play': 'No coins needed.', 'Coin slot 1': 'Credits a coin gives.', 'Coin slot 2': 'Credits a coin gives.',
    'Coins': 'Credits a coin gives.', '2 coins to start': 'Two for a new game, one to continue.',
    'Test mode': "The board's own test screens. Reset the game to enter or leave.",
    'Coin slots': 'One for all, or each player their own.', 'Players': 'How many can play at once.',
    'Enemy attacks': 'How often the enemies attack.', 'Enemy power': 'How hard they hit.',
    'Vitality loss': 'How fast it runs down by itself.', 'Stage select': 'A stage to begin with can be chosen.',
    'Vitality packs': 'What a credit gives.', 'Level timer': 'How soon the game gets harder.',
    'Bullet speed': "The enemies' bullets.", 'Vitality': 'What a plane starts with.',
    'After a lost life': 'How much easier it gets.',
}
NAME = {
    'Bonus_Life': 'Bonus life', 'Demo_Sounds': 'Demo sounds', 'Allow_Continue': 'Continue', 'Free_Play': 'Free play',
    'Coin_A': 'Coin slot 1', 'Coin_B': 'Coin slot 2', 'Coinage': 'Coins', '2 Coins to Start, 1 to Continue': '2 coins to start',
    'Game Mode': 'Test mode', 'Coin Slots': 'Coin slots', 'Play Mode': 'Players', "Enemy's attack frequency": 'Enemy attacks',
    "Enemy's attack power": 'Enemy power', "Player's vitality consumption": 'Vitality loss',
    "Enemy's vitality and attacking power": 'Enemy power', 'Stage Select': 'Stage select', 'Vitality Packs': 'Vitality packs',
    'Level Up Timer': 'Level timer', "Bullet's Speed": 'Bullet speed', 'Initial Vitality': 'Vitality',
    'Internal Diff. on Life Loss': 'After a lost life',
}
ORDER = ['Difficulty', 'Enemy attacks', 'Vitality loss', 'Enemy power', 'Lives', 'Vitality packs', 'Vitality', 'Bonus life', 'Players',
         'Level timer', 'Bullet speed', 'After a lost life', 'Stage select', 'Demo sounds', 'Continue', 'Free play', 'Coins',
         'Coin slot 1', 'Coin slot 2', 'Coin slots', '2 coins to start', 'Test mode']
SKIP = {'Freeze', 'Flip_Screen', 'Cabinet', 'Unused', 'Throttle Game Speed'}
HEAD = '''/*
 * frank-arcade — %s on the CPS-1 board: %s.
 *
 * After MAME's cps1.cpp and cps1_v.cpp (Paul Leaman and others; BSD-3-Clause).
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
'''
num = lambda s: int(s, 0)


def block(src, pat, end):
    m = re.search(pat, src)
    assert m, pat
    return src[m.start():src.index(end, m.end())]


def roms(src, g):
    """(name, size, crc, region, group, skip, offset)..., region sizes; the program: little-endian words"""
    out, region, main_end, be = [], None, 0, None
    for l in block(src, r'ROM_START\( *%s *\)' % g, 'ROM_END').splitlines():
        l = l.split('//')[0]
        m = re.search(r'ROM_REGION\( *(\w+), *"(\w+)"', l)
        if m:
            region, size = m[2], m[1]
            if region == 'gfx': gfx = num(size)
            if region == 'qsound': samples = num(size)
            continue
        m = re.search(r'(ROM_LOAD\w*)\( *"([^"]+)", *(\w+), *(\w+), *CRC\((\w+)\)', l)
        if not m or region not in ('maincpu', 'gfx', 'audiocpu', 'oki', 'qsound'): continue
        kind, name, at, size, crc = m[1], m[2], num(m[3]), num(m[4]), '0x' + m[5]
        grp, skip = 1, 0
        if region == 'maincpu':
            main_end = max(main_end, (at & ~1) + (size * 2 if kind == 'ROM_LOAD16_BYTE' else size))
            if kind == 'ROM_LOAD16_BYTE': skip, at = 1, at ^ 1
            elif kind == 'ROM_LOAD16_WORD': be = (at, size)
            else: assert kind == 'ROM_LOAD16_WORD_SWAP', kind
            r = 'R_MAIN'
        elif region == 'gfx':
            grp, skip = {'ROM_LOAD64_WORD': (2, 6), 'ROM_LOAD64_BYTE': (1, 7)}[kind]
            r = 'R_GFX'
        else:
            r = {'audiocpu': 'R_Z80', 'oki': 'R_OKI', 'qsound': 'R_OKI'}[region]
            if region == 'audiocpu': assert at == 0; size = 0x20000 if QS else 0x10000
        out.append((name, size, crc, r, grp, skip, at))
    return out, dict(main=(main_end + 0xffff) & ~0xffff, gfx=gfx, samples=samples if QS else 0, be=be)


def dips(src, g):
    body = block(src, r'INPUT_PORTS_START\( *%s *\)' % g, 'INPUT_PORTS_END')
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    def macro(m):
        return re.sub(r'\\\n', '\n', re.search(r'#define %s\(diploc\).*?\n\n' % m[1], src, re.S)[0]).split('\n', 1)[1]
    body = re.sub(r'(CPS1_(?:COINAGE|DIFFICULTY)_\d)\([^)]*\)', macro, body)
    out, port, cur = [], None, None
    text = lambda s: (re.search(r'DEF_STR\( *(\w+) *\)', s) or re.search(r'"([^"]*)"', s))[1]
    for l in body.splitlines():
        if l.lstrip().startswith('//'): continue
        m = re.search(r'PORT_START\( *"DSW([ABC])"', l)
        if m: port = 'ABC'.index(m[1]); continue
        if 'PORT_START' in l or 'PORT_INCLUDE' in l: port = None; continue
        if port is None: continue
        m = re.search(r'PORT_DIPNAME\( *(\w+), *(\w+), *(.*)', l)
        if m: cur = [text(m[3]), port, num(m[1]), num(m[2]), []]; out.append(cur); continue
        m = re.search(r'PORT_DIPSETTING\( *(\w+), *(.*)', l)
        if m: cur[4].append((num(m[1]), text(m[2]))); continue
        m = re.search(r'PORT_SERVICE_DIPLOC\( *(\w+)', l)
        if m: out.append(['Game Mode', port, num(m[1]), num(m[1]), [(num(m[1]), 'Game'), (0, 'Test')]])
    res = []
    for name, port, mask, dflt, opts in out:
        if name in SKIP: continue
        name = NAME.get(name, name)
        def t(s):
            m = re.fullmatch(r'(\d)C_(\d)C', s)
            if m: return '%s coin%s %s credit%s' % (m[1], 's' * (m[1] > '1'), m[2], 's' * (m[2] > '1'))
            s = {'No': 'Off', 'Yes': 'On', 'Game': 'Off', 'Test': 'On', '2 Players': '2', '3 Players': '3', 'Default': 'None'}.get(s, s)
            s = re.sub(r'(\d)0?[kK]\b', lambda m: m[0][:-1] + ',000', s)
            s = re.sub(r'^(\d) \(Easiest\)', r'\1, easiest', s); s = re.sub(r'^(\d) \(Normal\)', r'\1, normal', s)
            s = re.sub(r'^(\d) \(Hardest\)', r'\1, hardest', s)
            return s.replace('2 Coins/1 Credit (1 to continue)', '2 coins 1 credit, 1 to continue')
        o = [(v, t(s)) for v, s in opts]
        if name == 'Difficulty' and o[0][1].startswith('0'):
            o = [(v, re.sub(r'^\d', lambda m: str(int(m[0]) + 1), s)) for v, s in o]
        if name.startswith('Coin') and name != 'Coin slots': o = o[3:] + o[:3][::-1] if len(o) == 8 else o
        if [s for _, s in o] == ['On', 'Off']: o = o[::-1]
        i = [v for v, _ in o].index(dflt)
        res.append((name, port, mask, i, o))
    return sorted(res, key=lambda d: ORDER.index(d[0]))


def cps_b(src, g):
    m = re.search(r'\{"%s", *(CPS_B_\w+), *mapper_(\w+)(?:, *([^}]*?))? *\}' % g, src)
    b = re.search(r'#define %s +(.*)' % m[1], src)[1].split('//')[0].replace('__not_applicable__', ','.join(['-1'] * 7))
    v = [num(x) for x in re.findall(r'-?\w+', b)]
    assert len(v) == 20, (m[1], v)
    ex = [num(x) for x in re.findall(r'\w+', m[3] or '')] + [0] * 3
    tab = re.search(r'#define mapper_%s +\{([^}]*)\}.*?_table\[\] *=\s*\{(.*?)\n\};' % m[2], src, re.S)
    sizes = [num(x) for x in tab[1].split(',')]
    rows = [(r[0], num(r[1]), num(r[2]), int(r[3])) for r in re.findall(r'^\s*\{ *([A-Z0-9_ |]+?), *(\w+), *(\w+), *(\d) *\}', tab[2], re.M)]
    return m[1], v, ex, m[2], sizes, rows


def tiles(sizes, rows, kind):
    e = 'GFX_NONE'
    for t, a, z, bank in rows[::-1]:
        if kind not in t: continue
        base, size = sum(sizes[:bank]), sizes[bank]
        n = '(n)' if base == 0 and z < size else '((n) & %#x)' % (size - 1) if base == 0 else '(%#x + ((n) & %#x))' % (base, size - 1)
        if base == a == z + 1 - size: n = '(n)'
        c = ' && '.join(([] if a == 0 else ['(n) >= %#x' % a]) + ['(n) <= %#x' % z])
        e = '%s ? %s : %s' % (c, n, e)
    return e


def main():
    global QS
    d, games = sys.argv[1], sys.argv[2:]
    s1, sv = open(d + '/cps1.cpp').read(), open(d + '/cps1_v.cpp').read()
    dst = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../src/machines/cps/')
    for g in games:
        title, maker, acc, players, buttons = GAMES[g]
        line = re.search(r'GAME\( *\d+, *%s, *\w+, *(\w+),.*?ROT(\d+),.*?"Capcom", *"[^"]*?\(([^"]*)\)"' % g, s1)
        QS = line[1] == 'qsound'
        files, z = roms(s1, g)
        ds = [] if QS else dips(s1, g)
        bname, b, ex, pal, sizes, rows = cps_b(sv, g)
        i = 'g' + g if g[0].isdigit() else g
        note = re.sub(r'^(\w+) (\d\d)(\d\d)(\d\d)$', lambda m: '%s, %d %s 19%s' % (m[1], int(m[4]), ['', 'January', 'February', 'March', 'April', 'May', 'June', 'July',
                      'August', 'September', 'October', 'November', 'December'][int(m[3])], m[2]), line[3])
        c = HEAD % (title, 'its ROMs and switches') + '#include "cps1.h"\n\n/* (the program is little-endian words: turned round in cps1_init) */\n'
        c += 'static const rom_file_t %s_files[] = {\n' % i
        for n, size, crc, r, grp, skip, at in files: c += '    {"%s", %#x, %s, %s, 0, %d, %d, %#x},\n' % (n, size, crc, r, grp, skip, at)
        if QS: c += '    {"dl-1425.bin", 0x6000, DSP_CRC, R_DSP, ROM_OPTIONAL, 1, 0, 0x0},\n'
        c += '};\n\nconst rom_set_t cps1_sets[] = {\n    {"%s", GAME_TITLE, "%s", %s_files, sizeof %s_files / sizeof *%s_files},\n};\n' % (g, note, i, i, i)
        c += '_Static_assert(sizeof cps1_sets / sizeof *cps1_sets == GAME_SETS, "GAME_SETS");\n\n'
        if QS: c += "/* its settings are in the EEPROM: the game's own test menu has them */\nconst machine_dip_t cps1_dips[1] = {{0}};\n"
        else:
            seen, tab = {}, ''
            for k, (name, port, mask, dflt, o) in enumerate(ds):
                texts, vals = tuple(s for _, s in o), tuple(v for v, _ in o)
                if texts not in seen:
                    seen[texts] = 'opt_%d' % len(seen)
                    c += 'static const char *const %s[] = {%s};\n' % (seen[texts], ', '.join('"%s"' % s for s in texts))
                c += 'static const uint16_t val_%d[] = {%s};\n' % (k, ', '.join('%#x' % v if v else '0' for v in vals))
                tab += '    {"%s", "%s", %d, %d, %d, %#04x, %s, val_%d},\n' % (name, HELP[name], port, dflt, len(o), mask, seen[texts], k)
            c += 'const machine_dip_t cps1_dips[] = {\n%s};\n_Static_assert(sizeof cps1_dips / sizeof *cps1_dips == GAME_DIPS, "GAME_DIPS");\n' % tab
        open(dst + 'cps1_%s.c' % g, 'w').write(c)
        h = HEAD % (title, 'what is its own') + '#pragma once\n\n'
        mhz = 12 if QS or line[1] == 'cps1_12MHz' else 10
        h += '#define GAME_ID "%s"\n#define GAME_TITLE "%s"\n#define GAME_MAKER "%s"\n#define GAME_HARDWARE "CPS-1: 68000 %d MHz, Z80, %s"\n' % (
            g, title, maker, mhz, 'QSound' if QS else 'YM2151, MSM6295' if any(f[3] == 'R_OKI' for f in files) else 'YM2151')
        h += '#define GAME_ACCENT {%s}\n#define GAME_PLAYERS %d\n#define GAME_SETS 1\n#define GAME_DIPS %d\n#define GAME_BUTTONS %d\n#define GAME_BUTTON {%s}\n' % (
            ', '.join('%#04x' % x for x in acc), players, len(ds), len(buttons), ', '.join('"%s"' % x for x in buttons))
        if line[2] == '270': h += '#define GAME_UPRIGHT 1              /* the monitor stands on its side */\n'
        h += '\n#define M68K_HZ %d000000u\n#define MAIN_SIZE %#xu\n#define GFX_SIZE %#xu\n' % (mhz, z['main'], z['gfx'])
        if z['be']: h += '#define MAIN_BE_AT %#xu            /* this ROM is big-endian already */\n#define MAIN_BE_SIZE %#xu\n' % z['be']
        if QS:
            m = re.search(r'%s_decode\(.*?cps1_decode\(src,dst,(\w+),(\w+),(\w+),(\w+)\)' % g, open(d + '/kabuki.cpp').read())
            h += "#define SAMPLES_SIZE %#xu\n/* the sound program's key (cps1_kabuki.c) */\n#define KABUKI_KEYS %s\n" % (z['samples'], ', '.join(m.groups()))
        ident, val, m1, m2, lo, hi = b[:6]
        reg = lambda r: 'B_NONE' if r < 0 else '%#x / 2' % r if r else '0'
        h += "\n/* the CPS-B registers (MAME's %s) */\nenum {\n" % bname
        if m1 < 0: h += '    B_MUL1 = 0, B_MUL2 = 0, B_MUL_LO = B_NONE, B_MUL_HI,\n'
        else: h += '    B_MUL1 = %s, B_MUL2 = %s, B_MUL_LO = %s, B_MUL_HI = %s,\n' % tuple(map(reg, (m1, m2, lo, hi)))
        h += '    B_LAYERS = %s, B_PAL = %s,\n};\n#define B_FRONTS {%s}\n' % (reg(b[9]), reg(b[14]), ', '.join('%#04x / 2' % x for x in b[10:14]))
        h += '#define LAYER_ON {%s}\n' % ', '.join('%#04x' % x for x in b[15:18])
        if any('STARS' in r[0] for r in rows) and b[18] and g == 'strider': h += '#define STARS_ON {%#04x, %#04x}\n' % tuple(b[18:20])
        if ident >= 0: h += '#define B_ID (%#x / 2)              /* reads as */\n#define B_ID_IS %#06x\n' % (ident, val)
        if ex[0] and players > 2:
            h += '#define B_IN2 (%#x / 2)             /* players 3 and 4 */\n' % ex[0]
            if ex[1] and players > 3: h += '#define B_IN3 (%#x / 2)\n' % ex[1]
        h += "\n/* PAL %s: which numbers, in 64 bytes, are there for the layers of 8x8, 16x16 and 32x32 and the objects */\n" % pal
        for mac, kind in (('TILE8', 'SCROLL1'), ('TILE16', 'SCROLL2'), ('TILE32', 'SCROLL3'), ('CELL', 'SPRITES')):
            h += '#define GAME_%s(n) (%s)\n' % (mac, tiles(sizes, rows, kind))
        open(dst + 'cps1_%s.h' % g, 'w').write(h)
        print(g, note, 'ROT' + line[2], z)


main()
