#!/bin/bash
# frank-arcade — flash the board with nobody at it: ./flash.sh BOARD machine|image.uf2
# ~BOOT~ over the board's USB CDC console, picotool load -v -x by serial, verify.
# Boards and serials: ~/.config/frank/bench.yaml
# SPDX-License-Identifier: GPL-3.0-or-later
set -e
cd "$(dirname "$0")"
BOARD=$(echo "${1:?BOARD machine}" | tr a-z A-Z); W=${2:?a machine (tmnt, umk3, sf2ce, ...) or an image}
b=$(echo "$BOARD" | tr A-Z a-z)
IMG=$W; [ -f "$IMG" ] || IMG=build-$b/${b}_frank-arcade-$W.uf2
[ -f "$IMG" ] || { echo "no image: ./build.sh $BOARD $W" >&2; exit 1; }
F=${FRANK_SDK:-frank-sdk}/mcp/.venv/bin/frank
[ -x "$F" ] || F=../frank-sdk/mcp/.venv/bin/frank   # the sibling checkout's
exec "$F" flash "$BOARD" "$IMG"
