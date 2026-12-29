#!/usr/bin/env python3
"""src/cores/tms34010/34010hot.inc: the opcodes' handlers that run from SRAM.

tools/gen_tms_hot.py COUNTS...   (each written by tools/wolf_trace.c, TRACE_OPS=FILE)
Taken: all that run more than once in 5000 instructions, in any of the traces.

Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
SPDX-License-Identifier: GPL-3.0-or-later
"""
import pathlib, re, sys

D = pathlib.Path(__file__).resolve().parent.parent / "src/cores/tms34010"
t = (D / "34010tbl.inc").read_text()
def array(name):
    s = t[re.search(r"\b" + name + r"\[\d+\] =", t).start():]
    return [x.strip() for x in s[s.index("{") + 1:s.index("}")].split(",") if x.strip()]
group = [array(f"s_group{g:X}") for g in range(16)]
table = [group[k >> 8][int(h)] for k, h in enumerate(array("s_opcode"))]
assert len(table) == 4096, len(table)
hot = set()
for f in sys.argv[1:]:
    n = {}
    for line in open(f):
        op, c = line.split()
        h = table[int(op, 16)]
        n[h] = n.get(h, 0) + int(c)
    hot |= {h for h, c in n.items() if c * 5000 > sum(n.values())}
(D / "34010hot.inc").write_text("/* made by tools/gen_tms_hot.py: the opcodes a game runs, in SRAM */\n" + "".join(
    f'static void {h}(uint32_t op) ARC_HOT("tms");\n' for h in sorted(hot)))
print(len(hot), "handlers")
