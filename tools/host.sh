#!/bin/bash
# frank-arcade — a machine on this computer (tools/host.c): ./tools/host.sh MACHINE [ui] [extra cc flags]
# Output: build-host/host-MACHINE; ui: its menus (tools/ui_render.c), build-host/ui-MACHINE
# Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
# SPDX-License-Identifier: GPL-3.0-or-later
set -e
cd "$(dirname "$0")/.."
M=${1:?machine}; shift || true
KIND=host; [ "$1" = ui ] && { KIND=ui; shift; }
O=build-host/$KIND-$M.o; mkdir -p "$O"
INC="-Isrc -Isrc/ui -Isrc/cores/m68k -Isrc/cores/z80 -Isrc/cores/ymfm -Ithird_party/miniz"
CF="-O2 -g -fwrapv -Wall -Wextra -DMINIZ_NO_STDIO -DMINIZ_NO_TIME $*"
C="tools/host.c src/app/romset.c src/machines/machine.c"
[ $KIND = ui ] && C="tools/ui_render.c $(ls src/ui/*.c | tr '\n' ' ') src/app/settings.c src/machines/machine.c"
QUIET="third_party/miniz/miniz.c"; CXX_SRC=""
case $M in
tmnt)
    INC="$INC -Isrc/machines/tmnt"
    CF="$CF -DM68K_CONST_TABLES=1 -DM68K_FAST_MEM=1 -DZ80_CONFIG_H=\"z80_config.h\""
    C="$C src/machines/tmnt/tmnt.c src/machines/tmnt/tmnt_video.c src/machines/tmnt/tmnt_sound.c
       src/machines/tmnt/tmnt_roms.c src/cores/konami/k007232.c src/cores/konami/upd7759.c src/cores/z80/z80_core.c src/cores/z80/z80_run.c"
    QUIET="$QUIET src/cores/m68k/m68kcpu.c src/cores/m68k/m68kops_neo.c src/cores/m68k/m68k_state.c"
    CXX_SRC="src/cores/ymfm/opm.cpp src/cores/ymfm/ymfm_opm.cpp" ;;
tmnt2|ssriders)
    INC="$INC -Isrc/machines/gx063"
    CF="$CF -DM68K_CONST_TABLES=1 -DM68K_FAST_MEM=1 -DOPM_FAST=1 -DGX_GAME=\"gx_$M.h\" -DZ80_CONFIG_H=\"z80_config.h\""
    C="$C src/machines/gx063/gx063.c src/machines/gx063/gx_video.c src/machines/gx063/gx_sound.c src/machines/gx063/gx_$M.c
       src/cores/konami/k053260.c src/cores/z80/z80_core.c src/cores/z80/z80_run.c"
    QUIET="$QUIET src/cores/m68k/m68kcpu.c src/cores/m68k/m68kops_neo.c src/cores/m68k/m68k_state.c"
    CXX_SRC="src/cores/ymfm/opm.cpp src/cores/ymfm/ymfm_opm.cpp" ;;
xmen)
    INC="$INC -Isrc/machines/gx063"
    CF="$CF -DM68K_CONST_TABLES=1 -DM68K_FAST_MEM=1 -DOPM_FAST=1 -DGX_GAME=\"gx_$M.h\" -DZ80_CONFIG_H=\"z80_config.h\""
    C="$C src/machines/gx063/gx065.c src/machines/gx063/gx_video.c src/machines/gx063/gx065_sound.c src/machines/gx063/gx_$M.c
       src/cores/konami/k054539.c src/cores/z80/z80_core.c src/cores/z80/z80_run.c"
    QUIET="$QUIET src/cores/m68k/m68kcpu.c src/cores/m68k/m68kops_neo.c src/cores/m68k/m68k_state.c"
    CXX_SRC="src/cores/ymfm/opm.cpp src/cores/ymfm/ymfm_opm.cpp" ;;
sf2ce|ffight|captcomm|kod|knights|ghouls|strider|mercs|1941|msword)
    INC="$INC -Isrc/machines/cps"
    CF="$CF -DM68K_CONST_TABLES=1 -DM68K_FAST_MEM=1 -DCPS1_GAME=\"cps1_$M.h\" -DZ80_CONFIG_H=\"z80_config.h\""
    C="$C src/machines/cps/cps1.c src/machines/cps/cps1_$M.c src/machines/cps/cps1_sound.c src/machines/cps/cps_video.c
       src/machines/cps/cps_gfx.c src/cores/oki/okim6295.c src/cores/z80/z80_core.c src/cores/z80/z80_run.c"
    QUIET="$QUIET src/cores/m68k/m68kcpu.c src/cores/m68k/m68kops_neo.c src/cores/m68k/m68k_state.c"
    CXX_SRC="src/cores/ymfm/opm.cpp src/cores/ymfm/ymfm_opm.cpp" ;;
dino|punisher|wof|slammast)
    INC="$INC -Isrc/machines/cps"
    CF="$CF -DM68K_CONST_TABLES=1 -DM68K_FAST_MEM=1 -DARC_Z80_SPLIT=1 -DCPS1_GAME=\"cps1_$M.h\" -DZ80_CONFIG_H=\"z80_config.h\""
    C="$C src/machines/cps/cps1.c src/machines/cps/cps1_$M.c src/machines/cps/cps1_kabuki.c src/machines/cps/cps2_sound.c src/machines/cps/cps_video.c
       src/machines/cps/cps_gfx.c src/cores/qsound/qsound.c src/cores/z80/z80_core.c src/cores/z80/z80_run.c"
    QUIET="$QUIET src/cores/m68k/m68kcpu.c src/cores/m68k/m68kops_neo.c src/cores/m68k/m68k_state.c" ;;
avsp|ddtod|batcir|19xx|1944|ssf2|ssf2t|xmvsf|mvsc|vsav|sfa3)
    case $M in xmvsf|mvsc|vsav|sfa3) CF="$CF -DTDEFL_LESS_MEMORY=1 -DQSOUND_RICE=1 -DM68K_FAST_SHIFT=16"; C="$C src/cores/inflate/inflate.c" ;; esac
    INC="$INC -Isrc/machines/cps"
    CF="$CF -DM68K_CONST_TABLES=1 -DM68K_FAST_MEM=1 -DM68K_SPLIT_OPS=1 -DCPS2=1 -DHOST_FLASH=0xef0000 -DQSOUND_PACKED=1 -DCPS2_GAME=\"cps2_$M.h\" -DZ80_CONFIG_H=\"z80_config.h\""
    C="$C src/machines/cps/cps2.c src/machines/cps/cps2_sound.c src/machines/cps/cps2_$M.c src/machines/cps/cps_video.c
       src/machines/cps/cps2_gfx.c src/machines/cps/cps2crypt.c src/cores/qsound/qsound.c src/cores/z80/z80_core.c src/cores/z80/z80_run.c"
    QUIET="$QUIET src/cores/m68k/m68kcpu.c src/cores/m68k/m68kops_neo.c src/cores/m68k/m68k_state.c" ;;
1942|1943)
    INC="$INC -Isrc/machines/cap8"
    CF="$CF -DCAP8_GAME=\"cap8_$M.h\" -DZ80_CONFIG_H=\"z80_config.h\""
    C="$C src/machines/cap8/cap8.c src/machines/cap8/cap8_$M.c src/machines/cap8/cap8_video.c src/machines/cap8/cap8_sound.c
       src/cores/ssg/ssg.c src/cores/z80/z80_core.c src/cores/z80/z80_run.c"
    [ $M = 1943 ] && CXX_SRC="src/cores/ymfm/opn.cpp src/cores/ymfm/ymfm_opn.cpp" ;;
umk3|mk3|mk2|mk|nbajam)
    INC="$INC -Isrc/machines/wolf"
    CF="$CF -DOKI_BANKED=1 -DWOLF_GAME=\"wolf_$M.h\""
    C="$C src/machines/wolf/wolf_$M.c $(ls src/machines/wolf/*.c | grep -v '/wolf_[umn]') src/cores/tms34010/tms34010.c src/cores/inflate/inflate.c"
    case $M in
    mk|nbajam) CF="$CF -DOPM_FAST=1"; C="$C src/cores/m6809/m6809.c src/cores/oki/okim6295.c"; CXX_SRC="src/cores/ymfm/opm.cpp src/cores/ymfm/ymfm_opm.cpp" ;;
    *) C="$C src/cores/dcs/adsp2105.c src/cores/dcs/dcs.c" ;;
    esac
    case "$*" in *WOLF_STATS*) C="$C tools/wolf_trace.c" ;; esac ;;
*) echo "no machine $M"; exit 1 ;;
esac
OBJ=""; J=()
cc_one() { local o="$O/$(echo "$2" | tr / _).o"; $1 -c "$2" -o "$o"; }
for f in $C; do cc_one "cc $CF $INC" "$f" & J+=($!); OBJ="$OBJ $O/$(echo $f | tr / _).o"; done
for f in $QUIET; do cc_one "cc $CF -w $INC" "$f" & J+=($!); OBJ="$OBJ $O/$(echo $f | tr / _).o"; done
for f in $CXX_SRC; do cc_one "c++ -std=c++17 $CF -w $INC" "$f" & J+=($!); OBJ="$OBJ $O/$(echo $f | tr / _).o"; done
for j in "${J[@]}"; do wait "$j"; done
c++ $* $OBJ -lm -o "build-host/$KIND-$M"
echo "build-host/$KIND-$M"
