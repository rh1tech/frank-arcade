# frank-arcade — arcade machines for RP2350 boards with PSRAM, on frank-sdk: a firmware for each
# SPDX-License-Identifier: GPL-3.0-or-later
#
# ./build.sh BOARD [machine...]   (BOARD: M2; FRANK_SDK may point at another frank-sdk)
cmake_minimum_required(VERSION 3.19)

set(FRANK_BOARD "M2" CACHE STRING "Board: M2")
if(NOT FRANK_SDK)
    set(FRANK_SDK ${CMAKE_CURRENT_LIST_DIR}/frank-sdk)
endif()
include(${FRANK_SDK}/cmake/board.cmake)
include(${FRANK_SDK_DIR}/pico_sdk_import.cmake)

project(frank_arcade C CXX ASM)

# what a machine keeps in the flash after its firmware ends at 0x10FB0000:
# the last 260 KB are frank-kickstart's, when it was installed from there
add_link_options(-Wl,--defsym=__frank_flash_reserve=0xFB0000)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# 504 MHz at 1.65 V; the memories start at their safe 66 MHz and move to the
# settings' clocks once they are read (src/app/speed.c)
add_compile_definitions(FRANK_CPU_MHZ=504 FRANK_VREG=VREG_VOLTAGE_1_65 FRANK_PSRAM_MHZ=66 FRANK_FLASH_MHZ=66)
# core 1: the video's interrupts and the sound's synthesis between them
add_compile_definitions(FRANK_CORE1_STACK=4096)
add_compile_definitions(FRANK_HDMI_AUDIO_RING=2048)
# no PS/2 mouse: on M2 its pins are the UART console's
add_compile_definitions(FRANK_INPUT_NO_MOUSE=1)

add_subdirectory(${FRANK_SDK_DIR} frank-sdk)

file(READ ${CMAKE_CURRENT_LIST_DIR}/version.txt FW_VERSION)
string(STRIP "${FW_VERSION}" FW_VERSION)

set(CORES ${CMAKE_CURRENT_LIST_DIR}/src/cores)
set(MINIZ ${CMAKE_CURRENT_LIST_DIR}/third_party/miniz)
file(GLOB UI_SRC CONFIGURE_DEPENDS src/ui/*.c)
set(SHELL_SRC
    src/app/main.c src/app/library.c src/app/romset.c src/app/settings.c src/app/settings_io.c
    src/app/speed.c src/app/states.c
    src/platform/video.c src/platform/sound.c src/platform/input.c src/platform/ui_hal.c src/platform/flash_store.c
    src/machines/machine.c ${UI_SRC})

# arcade_add_machine(<name> WIDTH <picture's> SOURCES <its own, src/machines>...
#                    [CORES <chips'>...] [INCLUDES <dir>...] [DEFS <def>...])
# -> <board>_frank-arcade-<name>.uf2. Adding a machine: its folder and one call.
function(arcade_add_machine name)
    cmake_parse_arguments(A "" "WIDTH" "SOURCES;CORES;INCLUDES;DEFS" ${ARGN})
    set(t frank-arcade-${name})
    add_executable(${t} ${SHELL_SRC} ${A_SOURCES} ${A_CORES} ${MINIZ}/miniz.c)
    set_source_files_properties(${A_CORES} ${A_SOURCES} PROPERTIES
        COMPILE_OPTIONS "-O2;-fwrapv;-fno-tree-loop-distribute-patterns")   # (no loops made calls of flash's memcpy)
    set_source_files_properties(src/platform/video.c src/platform/sound.c PROPERTIES
        COMPILE_OPTIONS "-O2;-fno-tree-loop-distribute-patterns")
    set_source_files_properties(${MINIZ}/miniz.c PROPERTIES COMPILE_OPTIONS "-O2;-w")
    target_include_directories(${t} PRIVATE src src/ui ${MINIZ} ${A_INCLUDES})
    target_compile_definitions(${t} PRIVATE FW_NAME="frank-arcade-${name}" FW_VERSION="${FW_VERSION}"
        ARC_W=${A_WIDTH} MINIZ_NO_STDIO MINIZ_NO_TIME MINIZ_NO_ARCHIVE_APIS MINIZ_NO_ZLIB_APIS
        MINIZ_NO_ZLIB_COMPATIBLE_NAMES ${A_DEFS})
    target_link_libraries(${t} frank_video frank_audio frank_storage frank_input frank_flash)
    frank_firmware(${t} NAME frank-arcade-${name})
    frank_linker_script(${t} STACK_KB 16)
endfunction()

set(M68K_SRC ${CORES}/m68k/m68kcpu.c ${CORES}/m68k/m68kops_neo.c ${CORES}/m68k/m68k_state.c)
set(M68K_DEFS M68K_CONST_TABLES=1 M68K_FAST_MEM=1)
set(Z80_SRC ${CORES}/z80/z80_core.c ${CORES}/z80/z80_run_m33.S)
set(OPM_SRC ${CORES}/ymfm/opm.cpp ${CORES}/ymfm/ymfm_opm.cpp)

arcade_add_machine(tmnt WIDTH 320
    SOURCES src/machines/tmnt/tmnt.c src/machines/tmnt/tmnt_video.c src/machines/tmnt/tmnt_sound.c
            src/machines/tmnt/tmnt_roms.c
    CORES ${M68K_SRC} ${Z80_SRC} ${OPM_SRC} ${CORES}/konami/k007232.c ${CORES}/konami/upd7759.c
    INCLUDES src/machines/tmnt ${CORES}/m68k ${CORES}/z80 ${CORES}/ymfm
    DEFS ${M68K_DEFS} Z80_CONFIG_H="z80_config.h" MINIZ_NO_DEFLATE_APIS)

# Konami's boards with the 053245
foreach(name tmnt2 ssriders)
    arcade_add_machine(${name} WIDTH 320
        SOURCES src/machines/gx063/gx063.c src/machines/gx063/gx_video.c src/machines/gx063/gx_sound.c
                src/machines/gx063/gx_${name}.c
        CORES ${M68K_SRC} ${Z80_SRC} ${OPM_SRC} ${CORES}/konami/k053260.c
        INCLUDES src/machines/gx063 ${CORES}/m68k ${CORES}/z80 ${CORES}/ymfm
        DEFS ${M68K_DEFS} OPM_FAST=1 GX_GAME="gx_${name}.h" Z80_CONFIG_H="z80_config.h" MINIZ_NO_DEFLATE_APIS)
endforeach()
arcade_add_machine(xmen WIDTH 320
    SOURCES src/machines/gx063/gx065.c src/machines/gx063/gx_video.c src/machines/gx063/gx065_sound.c
            src/machines/gx063/gx_xmen.c
    CORES ${M68K_SRC} ${Z80_SRC} ${OPM_SRC} ${CORES}/konami/k054539.c
    INCLUDES src/machines/gx063 ${CORES}/m68k ${CORES}/z80 ${CORES}/ymfm
    DEFS ${M68K_DEFS} OPM_FAST=1 GX_GAME="gx_xmen.h" Z80_CONFIG_H="z80_config.h" MINIZ_NO_DEFLATE_APIS)

# Midway's Wolf Unit and T-Unit: a game is a header and a file of its own
# (WOLF_BENCH: `bench` on the console says where the time goes)
function(wolf_game name)
    set(sound ${CORES}/dcs/adsp2105.c ${CORES}/dcs/dcs.c)
    set(in 640)
    if(ARGN MATCHES ADPCM)
        set(sound ${CORES}/m6809/m6809.c ${CORES}/oki/okim6295.c ${OPM_SRC})
        set(in 1100)
        set(opm OPM_FAST=1)
    endif()
    arcade_add_machine(${name} WIDTH 400
        SOURCES src/machines/wolf/wolf.c src/machines/wolf/wolf_${name}.c src/machines/wolf/wolf_blit.c src/machines/wolf/draw.c
                src/machines/wolf/store.c src/cores/inflate/inflate.c src/machines/wolf/bench.c src/machines/wolf/adpcm.c
        CORES ${CORES}/tms34010/tms34010.c ${sound}
        INCLUDES src/machines/wolf ${CORES}/ymfm
        DEFS WOLF_GAME="wolf_${name}.h" OKI_BANKED=1 ARC_RGB444=1 ARC_IN_MAX=${in} ${opm})   # WOLF_BENCH=1 ARC_BENCH=1: `bench` on the console
endfunction()
wolf_game(umk3)
wolf_game(mk3)
wolf_game(mk2)
wolf_game(mk ADPCM)
wolf_game(nbajam ADPCM)

# Capcom's CPS-1: a game is a header and a file of its own
function(cps1_game name)
    set(width 384)
    set(tall)
    if(ARGN MATCHES UPRIGHT)
        set(width 224)
        set(tall ARC_TALL=1)
    endif()
    arcade_add_machine(${name} WIDTH ${width}
        SOURCES src/machines/cps/cps1.c src/machines/cps/cps1_${name}.c src/machines/cps/cps1_sound.c src/machines/cps/cps_video.c
                src/machines/cps/cps_gfx.c
        CORES ${M68K_SRC} ${Z80_SRC} ${OPM_SRC} ${CORES}/oki/okim6295.c
        INCLUDES src/machines/cps ${CORES}/m68k ${CORES}/z80 ${CORES}/ymfm
        DEFS ${M68K_DEFS} ${tall} CPS1_GAME="cps1_${name}.h" Z80_CONFIG_H="z80_config.h" ARC_RGB444=1 ARC_STORE_AT=0x100000)
endfunction()
cps1_game(sf2ce)
cps1_game(ffight)
cps1_game(captcomm)
foreach(g kod knights ghouls strider msword)
    cps1_game(${g})
endforeach()
cps1_game(mercs UPRIGHT)
cps1_game(1941 UPRIGHT)

# its last ones, with a QSound and a Z80 whose program is encrypted
function(cps1_qsound_game name)
    arcade_add_machine(${name} WIDTH 384
        SOURCES src/machines/cps/cps1.c src/machines/cps/cps1_${name}.c src/machines/cps/cps1_kabuki.c src/machines/cps/cps2_sound.c
                src/machines/cps/cps_video.c src/machines/cps/cps_gfx.c
        CORES ${M68K_SRC} ${Z80_SRC} ${CORES}/qsound/qsound.c
        INCLUDES src/machines/cps ${CORES}/m68k ${CORES}/z80
        DEFS ${M68K_DEFS} CPS1_GAME="cps1_${name}.h" ARC_Z80_SPLIT=1 Z80_CONFIG_H="z80_config.h" ARC_RGB444=1 ARC_IN_MAX=480 ARC_STORE_AT=0x100000)
endfunction()
cps1_qsound_game(dino)
cps1_qsound_game(punisher)
cps1_qsound_game(wof)
cps1_qsound_game(slammast)

# Capcom's CPS-2: a 68000 that runs other words than it reads
function(cps2_game name)
    set(width 384)
    set(tall)
    if(ARGN MATCHES UPRIGHT)
        set(width 224)
        set(tall ARC_TALL=1)
    endif()
    set(at 0x100000)
    if(ARGN MATCHES FULL)      # every bit of the flash is wanted: what does not go in takes memory
        set(at 0xD0000)
    endif()
    set(packed)
    set(less)
    if(ARGN MATCHES PACKED)    # more graphics than any flash holds, deflated (cps2.h)
        set(at 0xD0000)
        set(packed src/cores/inflate/inflate.c)
        set(less QSOUND_RICE=1 TDEFL_LESS_MEMORY=1 M68K_FAST_SHIFT=16)
    endif()
    arcade_add_machine(${name} WIDTH ${width}
        SOURCES src/machines/cps/cps2.c src/machines/cps/cps2_sound.c src/machines/cps/cps2_${name}.c src/machines/cps/cps_video.c
                src/machines/cps/cps2_gfx.c src/machines/cps/cps2crypt.c ${packed}
        CORES ${M68K_SRC} ${Z80_SRC} ${CORES}/qsound/qsound.c
        INCLUDES src/machines/cps ${CORES}/m68k ${CORES}/z80
        DEFS ${M68K_DEFS} ${tall} M68K_SPLIT_OPS=1 CPS2=1 QSOUND_PACKED=1 CPS2_GAME="cps2_${name}.h" Z80_CONFIG_H="z80_config.h" ARC_RGB444=1
             ARC_IN_MAX=480 ARC_STORE_AT=${at} ${less})
endfunction()
foreach(g avsp ddtod batcir ssf2)
    cps2_game(${g})
endforeach()
cps2_game(19xx UPRIGHT)
cps2_game(1944 FULL)
cps2_game(ssf2t FULL)
foreach(g xmvsf mvsc vsav sfa3)
    cps2_game(${g} PACKED)
endforeach()

# Capcom's boards of two Z80s, before those
function(cap8_game name)
    arcade_add_machine(${name} WIDTH 224
        SOURCES src/machines/cap8/cap8.c src/machines/cap8/cap8_${name}.c src/machines/cap8/cap8_video.c src/machines/cap8/cap8_sound.c
        CORES ${Z80_SRC} ${CORES}/ssg/ssg.c ${ARGN}
        INCLUDES src/machines/cap8 ${CORES}/z80 ${CORES}/ymfm
        DEFS ARC_TALL=1 CAP8_GAME="cap8_${name}.h" Z80_CONFIG_H="z80_config.h" ARC_RGB444=1)
endfunction()
cap8_game(1942)
cap8_game(1943 ${CORES}/ymfm/opn.cpp ${CORES}/ymfm/ymfm_opn.cpp)
