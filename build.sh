#!/bin/bash
# frank-arcade — build for one board: ./build.sh [BOARD] [machine...] [-clean] [-uart|-usb]
#   BOARD: M2 (default M2); machine: a game as CMakeLists.txt names it (tmnt, umk3, ssf2t) (default: all); -uart: console on the UART
# Output: build-<board>[-uart|-usb]/<board>_frank-arcade-<machine>.uf2
# SPDX-License-Identifier: GPL-3.0-or-later
set -e
cd "$(dirname "$0")"
BOARD=M2; CLEAN=0; CONSOLE=""; T=()
for a in "$@"; do
    case $a in
        -clean) CLEAN=1 ;;
        -uart) CONSOLE="-DFRANK_CONSOLE=uart" ;;
        -usb) CONSOLE="-DFRANK_CONSOLE=usb" ;;
        -h|--help) sed -n 2,4p "$0"; exit 0 ;;
        *) if [ -d "frank-sdk/boards" ] && ls frank-sdk/boards | grep -qix "$a.yaml"; then BOARD=$(echo "$a" | tr a-z A-Z)
           else T+=(--target "frank-arcade-$a"); fi ;;
    esac
done
CON=$(echo "$CONSOLE" | sed -n 's/.*=//p')
B=build-$(echo "$BOARD" | tr A-Z a-z)${CON:+-$CON}
[ -z "$CONSOLE" ] && CONSOLE="-UFRANK_CONSOLE -UFRANK_USB_HOST"
[ $CLEAN = 1 ] && rm -rf "$B"
: "${PICO_SDK_PATH:=$HOME/pico/pico-sdk}"
cmake -S . -B "$B" -G Ninja -DFRANK_BOARD="$BOARD" -DPICO_SDK_PATH="$PICO_SDK_PATH" $CONSOLE ${FRANK_SDK:+-DFRANK_SDK=$FRANK_SDK}
cmake --build "$B" "${T[@]}"
ls -1 "$B"/*.uf2
