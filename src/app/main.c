/*
 * frank-arcade — the firmware of one machine (src/machines/machine.h): the
 * welcome screen, the list of its ROM sets on the card, the machine.
 *
 * Core 0 runs the machine, a frame a display frame, and draws it; core 1
 * runs the video output and makes the sound between its interrupts. The menus
 * take the machine's SRAM (machine_fast): it is put aside in PSRAM under the
 * menu over a paused game. Leaving a game restarts the board, so that every
 * game starts in a clean memory.
 *
 * Console (~C help~): run, stat, shot, k, prof, prof1, fskip, crt, clocks.
 *
 * Copyright (c) 2026 Mikhail Matveev <xtreme@rh1.tech>
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app/library.h"
#include "app/settings.h"
#include "app/speed.h"
#include "app/states.h"
#include "ff.h"
#include "frank/input.h"
#include "frank/platform.h"
#include "frank/storage.h"
#include "frank/video.h"
#include "machines/machine.h"
#include "pico/stdlib.h"
#include "platform/flash_store.h"
#include "platform/input.h"
#include "platform/sound.h"
#include "platform/video.h"
#include "ui/browser.h"
#include "ui/ingame.h"
#include "ui/settings_ui.h"
#include "ui/ui_core.h"
#include "ui/welcome.h"

enum { STAGE_BOOT = 1, STAGE_LOAD, STAGE_RUN, STAGE_MENU };

#define AUTORUN_FILE ARC_DIR "/autorun.txt"   /* the set the board starts into, once */
#define SHOT_FILE ARC_DIR "/shot.raw"

static const char *running;    /* the zip that runs, NULL: none */
static char pending_run[64];
static bool pending_shot;
static bool skip_on = true, skip_all;
static uint32_t machine_frames;   /* since its reset */

static uint32_t busy_n;
void machine_waiting(void) { sound_early(); }
void machine_busy(void) { frank_watchdog_feed(), busy_n++; }

/* PSRAM, but for what the menus over a paused game take: the machine's SRAM put aside, the shot,
 * the slots' pictures, the controls' pad */
#define PSRAM_SPARE ((machine.pause ? 0 : MACHINE_FAST) + SHOT_W * SHOT_H + (1 + INGAME_SLOTS) * THUMB_W * THUMB_H + 160 * 1024u)
void *machine_alloc(size_t n) { return frank_psram_free() >= n + PSRAM_SPARE ? frank_psram_malloc((n + 31) & ~(size_t)31) : NULL; }
uint8_t *machine_lent(uint32_t *bytes) { *bytes = ui_bg ? 2 * GFX_W * GFX_H : 0; return ui_bg; }
uint32_t __not_in_flash_func(machine_us)(void) { return time_us_32(); }

/* ---- the console ---- */

static struct {
    uint32_t since, frames, cpu, cpu_max, draw, draw_max, drawn, skipped;
} st;

static void cmd_run(const char *a) {
    while (*a == ' ') a++;
    snprintf(pending_run, sizeof pending_run, "%s", a);
}

static unsigned long avg(uint32_t sum, uint32_t n) { return n ? sum / n : 0; }

static void cmd_stat(const char *a) {
    (void)a;
    const uint32_t us = time_us_32() - st.since;
    sound_stat_t s;
    sound_stat(&s);
    const uint32_t fps10 = us ? (uint32_t)((uint64_t)st.frames * 10000000u / us) : 0;
    printf("stat: %s: %lu frames in %lu ms (%lu.%lu fps; display %lu.%03lu Hz), %lu drawn, %lu not\n",
           running ? running : "nothing runs", (unsigned long)st.frames, (unsigned long)(us / 1000),
           (unsigned long)(fps10 / 10), (unsigned long)(fps10 % 10), (unsigned long)(video_display_mhz() / 1000),
           (unsigned long)(video_display_mhz() % 1000), (unsigned long)st.drawn, (unsigned long)st.skipped);
    printf("stat: a frame: CPUs avg %lu us max %lu us, drawing avg %lu us max %lu us\n", avg(st.cpu, st.frames),
           (unsigned long)st.cpu_max, avg(st.draw, st.drawn), (unsigned long)st.draw_max);
    printf("stat: sound: %lu made, %lu Hz played, waited %lu, lost %lu; core 1 idle %lu%%\n", (unsigned long)s.pushed,
           (unsigned long)(us ? (uint64_t)s.played * 1000000u / us : 0), (unsigned long)s.waited, (unsigned long)s.lost,
           (unsigned long)(us ? (uint64_t)s.idle_us * 100 / us : 0));
    if (machine.work)
        printf("stat: core 1's drawing: avg %lu us a frame\n", avg(video_work_us(), st.frames));
    if (machine.stat) machine.stat(st.frames ? st.frames : 1);
    printf("stat: free: SRAM %u, PSRAM %u\n", (unsigned)frank_sram_free(), (unsigned)frank_psram_free());
    memset(&st, 0, sizeof st);
    st.since = time_us_32();
}

static void cmd_shot(const char *a) { (void)a, pending_shot = true; }
static void cmd_prof(const char *a) { frank_prof_start((uint32_t)atoi(a)); }
static void cmd_prof1(const char *a) { frank_prof_start_core1((uint32_t)atoi(a)); }
static void cmd_fskip(const char *a) {
    skip_on = atoi(a) != 0, skip_all = atoi(a) == 2;
    printf("fskip: %d\n", atoi(a));
}
static void cmd_crt(const char *a) { video_set_crt(atoi(a)); }

static void shot_save(void) {
    FIL f;
    UINT bw = 0;
    if (f_open(&f, SHOT_FILE, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) {
        f_write(&f, video_front(), (UINT)(machine.w * machine.h * 2), &bw);
        f_close(&f);
    }
    printf("shot: " SHOT_FILE ", frame %lu, %ux%u %s, %u bytes\n", (unsigned long)machine_frames, machine.w, machine.h,
           machine.rgb444 ? "RGB444" : "BGR555", bw);
}

/* ---- the settings at work ---- */

static void settings_apply(void) {
    uint32_t v = 0;
    skip_on = g_set.frameskip == SKIP_AUTO;
    video_set_crt(g_set.crt);
    for (int i = 0; i < machine.n_voices && i < VOICES_MAX; i++) v |= (uint32_t)(g_set.voice[i] != 0) << i;
    machine.set_voices(v);
    if (machine.set_dips) machine.set_dips(g_set.dip);
    sound_apply_volume();
}

static void save_settings(void) { settings_save(); }

static int input_present(int in) {
    if (in == IN_KBD) return frank_input_keyboard() != FRANK_KBD_NONE;
    return -1;
}

/* the board starts again into a set (its zip's name), or the list (NULL) */
static void __attribute__((noreturn)) restart_into(const char *zip) {
    if (zip) {
        FIL f;
        UINT bw = 0;
        f_mkdir(ARC_DIR);
        if (f_open(&f, AUTORUN_FILE, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) {
            f_write(&f, zip, strlen(zip), &bw);
            f_close(&f);
        }
        printf("run: %s after a restart\n", zip);
    }
    if (running) nvram_save();
    speed_boot_done();   /* (a restart of our own: the clocks worked) */
    frank_reboot_clean(false);
    for (;;) tight_loop_contents();
}

static void cmd_clocks(const char *a) {
    int p = 0, f = 0;
    char t[48];
    if (sscanf(a, "%d %d", &p, &f) != 2) {
        speed_text(t, sizeof t);
        printf("clocks: %s now; clocks PSRAM FLASH (MHz) to change\n", t);
        return;
    }
    snprintf(t, sizeof t, "psram_freq = %d", p);
    settings_apply_line(t);
    snprintf(t, sizeof t, "flash_mhz = %d", f);
    settings_apply_line(t);
    settings_save();
    printf("clocks: %u / %u MHz from the restart\n", set_psram_mhz[g_set.psram], set_flash_mhz[g_set.flash]);
    restart_into(running);
}

static void run_settings(void) {
    const settings_ui_ctx_t c = {
        .board = FRANK_BOARD_ID, .version = FW_VERSION, .apply = settings_apply,
        .apply_audio_out = sound_apply_output, .aout_available = sound_output_available, .save = save_settings,
        .input_present = input_present, .psram_steps = speed_psram_steps(), .flash_steps = speed_flash_steps(),
    };
    const uint8_t psram = g_set.psram, flash = g_set.flash, vga = g_set.vga;
    settings_ui_run(&c);
    /* new memory clocks (speed_apply), another display: from a fresh start, into the game again */
    if (g_set.psram != psram || g_set.flash != flash || g_set.vga != vga) restart_into(running);
}

/* ---- the machine ---- */

static uint8_t *region[12];

/* a machine's store (machine_store_t) filled from the card: once, minutes */
static uint32_t inst_at, inst_of, inst_n;
static void inst_progress(uint32_t done, uint32_t of, const char *name) {   /* a window: half of it read, */
    (void)name;
    loading_progress(inst_at + (uint32_t)((uint64_t)inst_n / 2 * done / of), inst_of, "Into the flash, the first time only");
}
static bool install_in(int item, uint8_t *w, void *work, const char **why) {
    const machine_store_t *s = machine.store;
    const int set = library_item(item)->set;
    const uint32_t t0 = to_ms_since_boot(get_absolute_time());
    uint8_t *to[12] = {0};
    to[s->region] = w;
    inst_of = machine.regions[s->region].size, inst_n = s->window;
    for (inst_at = 0; inst_at < inst_of; inst_at += s->window) {
        memset(w, 0, s->window);
        if (!library_load(item, to, inst_at, inst_at + s->window, work, inst_progress, why)) return false;
        /* and half of it packed, a piece at a time for the bar */
        const uint32_t piece = s->window / 32;
        for (uint32_t o = 0; o < s->window && inst_at + o < inst_of; o += piece) {   /* (the last window may be a part of one) */
            flash_store_begin(inst_at + o == 0);
            const bool ok = s->put(set, inst_at + o, w + o, piece, why);
            flash_store_end();
            if (!ok) return false;
            loading_progress(inst_at + s->window / 2 + (o + piece) / 2, inst_of, "Into the flash, the first time only");
            frank_console_poll(NULL, NULL);
        }
        printf("store: %lu of %lu KB, %lu s\n", (unsigned long)((inst_at + s->window) >> 10), (unsigned long)(inst_of >> 10),
               (unsigned long)((to_ms_since_boot(get_absolute_time()) - t0) / 1000));
    }
    if (!flash_store_stamp()) return *why = "The flash could not be written", false;
    return true;
}

static bool install(int item, void *work, const char **why) {
    uint8_t *w = frank_psram_malloc(machine.store->window);
    if (!w) return *why = "Not enough memory", false;
    const bool ok = install_in(item, w, work, why);
    free(w);
    return ok;
}

/* what the store had no room for: into memory, at every start */
static bool install_rest(int item, void *work, const char **why) {
    const machine_store_t *s = machine.store;
    const int set = library_item(item)->set;
    const uint32_t of = machine.regions[s->region].size;
    uint32_t at = s->rest ? s->rest(set) : of;
    if (at >= of) return true;
    uint8_t *to[12] = {0};
    uint8_t *const w = to[s->region] = frank_psram_malloc(s->window);
    if (!w) return *why = "Not enough memory", false;
    bool ok = true;
    for (uint32_t n; ok && at < of; at += n) {
        n = of - at < s->window ? of - at : s->window;
        ok = library_load(item, to, at, at + n, work, loading_progress, why) && s->put_rest(set, at, w, n, why);
    }
    free(w);
    return ok && s->put_rest(set, of, NULL, 0, why);
}

/* the set's ROMs into PSRAM, the machine started; false: the page says why */
static bool start(int item) {
    const library_item_t *it = library_item(item);
    const rom_set_t *set = &machine.sets[it->set];
    const char *why = NULL;
    frank_crumb(STAGE_LOAD, (uint32_t)it->set);
    loading_begin(set->title, FRANK_BOARD_ID, FW_VERSION);
    const uint32_t t0 = to_ms_since_boot(get_absolute_time());
    void *work = frank_psram_malloc(ROMSET_WORK);
    if (work && machine.store && !(machine.store->have(it->set) && flash_store_whole())) {
        const bool in = install(item, work, &why);
        printf("store: %s\n", in ? "written" : why);
        if (!in) {
            free(work);
            loading_error(why);
            return false;
        }
    }
    if (work && machine.store && !install_rest(item, work, &why)) {
        printf("store: the rest: %s\n", why);
        free(work);
        loading_error(why);
        return false;
    }
    bool ok = work != NULL && machine.n_regions <= sizeof region / sizeof *region;
    for (int i = 0; ok && i < machine.n_regions; i++) {
        if (machine.store && machine.store->region == i) continue;
        region[i] = frank_psram_malloc((machine.regions[i].size + 31u) & ~31u);
        ok = region[i] != NULL;
        if (ok) memset(region[i], 0, machine.regions[i].size);   /* (a file that is not there leaves zeros) */
    }
    if (!ok) why = "Not enough memory for its ROMs";
    if (ok) ok = library_load(item, region, 0, ~0u, work, loading_progress, &why);
    free(work);
    printf("run: %s: ROMs %s, %lu ms\n", it->file, ok ? "loaded" : why,
           (unsigned long)(to_ms_since_boot(get_absolute_time()) - t0));
    if (!ok) {
        loading_error(why);
        return false;
    }
    ui_fade_out(8);
    memset(machine_fast, 0, MACHINE_FAST);   /* (the menus' screen, black) */
    video_wait_vblank();
    machine_error = NULL;
    if (!machine.init(it->set, region)) {
        printf("run: %s: %s; PSRAM free %lu\n", it->file, machine_error ? machine_error : "init failed", (unsigned long)frank_psram_free());
        memset(machine_fast, 0, MACHINE_FAST);
        loading_error(machine_error);
        return false;
    }
    states_begin(set->name);
    nvram_load();
    settings_apply();
    machine.reset();
    memset(machine_fast, 0, (size_t)machine.w * machine.h * 2 * machine.n_fb);
    video_set_ui(false);
    running = it->file;
    printf("run: %s runs after %lu ms; SRAM free %u, PSRAM free %u\n", it->file,
           (unsigned long)(to_ms_since_boot(get_absolute_time()) - t0), (unsigned)frank_sram_free(),
           (unsigned)frank_psram_free());
    memset(&st, 0, sizeof st);
    st.since = time_us_32();
    return true;
}

static void run_frame(void) {
    static uint32_t frames;
    static int skips;
    machine_in_t in;
    frank_crumb(STAGE_RUN, frames);
    input_frame(&in);
    /* behind the display: the frame runs (its sound made) but is not drawn,
     * up to 3 in a row, so the picture still moves */
    while (video_early() && (sound_early() || (machine.idle && machine.idle()))) {}
    const bool late = video_frame_begin() > 0;
    /* (core 1 draws it meanwhile: nothing is saved by leaving it out) */
    const bool skip = ((late && !machine.work && skip_on && skips < 3) || skip_all) && !pending_shot;
    skips = skip ? skips + 1 : 0;
    uint32_t t = time_us_32();
    machine.frame(&in, !skip);
    machine_frames++;
    uint32_t us = time_us_32() - t;
    st.cpu += us;
    if (us > st.cpu_max) st.cpu_max = us;
    sound_frame();
    if (!skip) {
        uint16_t *fb = video_back();
        t = time_us_32();
        machine.draw(fb);
        us = time_us_32() - t;
        st.draw += us;
        if (us > st.draw_max) st.draw_max = us;
        st.drawn++;
        video_flip();
        if (pending_shot) pending_shot = false, video_work_wait(), shot_save();
    } else {
        st.skipped++;
    }
    st.frames++;
    if (++frames == 600) speed_boot_done();   /* 10 s of a game at the chosen clocks: they work */
}

/* ---- the menu over a paused game ---- */

static uint8_t *shot_px, *aside;   /* PSRAM */
static uint8_t shot_rgb[64][3];

/* the frame shown, in 64 colours (4 levels a channel), fitted to the shot */
static void take_shot(void) {
    for (int i = 0; i < 64; i++) {
        shot_rgb[i][0] = (uint8_t)((i >> 4 & 3) * 85);
        shot_rgb[i][1] = (uint8_t)((i >> 2 & 3) * 85);
        shot_rgb[i][2] = (uint8_t)((i & 3) * 85);
    }
    memset(shot_px, 0, SHOT_W * SHOT_H);
    const uint16_t *fb = video_front();
    uint32_t step = machine.w > SHOT_W ? ((uint32_t)machine.w << 16) / SHOT_W : 1u << 16;
    if (((uint32_t)machine.h << 16) / step > SHOT_H) step = ((uint32_t)machine.h << 16) / SHOT_H + 1;
    const int w = (int)(((uint32_t)machine.w << 16) / step), h = (int)(((uint32_t)machine.h << 16) / step);
    for (int y = 0; y < h && y < SHOT_H; y++) {
        uint8_t *d = shot_px + ((SHOT_H - h) / 2 + y) * SHOT_W + (SHOT_W - w) / 2;
        const uint16_t *s = fb + ((uint32_t)y * step >> 16) * machine.w;
        for (int x = 0; x < w; x++) {
            const unsigned v = s[(uint32_t)x * step >> 16];   /* BGR555, or 0x0RGB */
            if (machine.rgb444) {
                d[x] = (uint8_t)((v >> 10 & 3) << 4 | (v >> 6 & 3) << 2 | (v >> 2 & 3));
                continue;
            }
            d[x] = (uint8_t)((v & 31) >> 3 << 4 | (v >> 5 & 31) >> 3 << 2 | (v >> 10 & 31) >> 3);
        }
    }
}

static void machine_back(void) {
    video_set_ui_palette((const uint8_t[256][3]){{0}});
    video_wait_vblank();
    if (aside) memcpy(machine_fast, aside, MACHINE_FAST);
    else memset(machine_fast, 0, MACHINE_FAST);
}
static void machine_on(void) {
    video_set_ui(false);
    video_back();
    video_flip();   /* the frame it was paused at */
}

static void paused(void) {
    frank_crumb(STAGE_MENU, 1);
    if (!shot_px) shot_px = frank_psram_malloc(SHOT_W * SHOT_H);
    if (!aside && !machine.pause) aside = frank_psram_malloc(MACHINE_FAST);
    if (!shot_px || (!aside && !machine.pause)) {
        printf("menu: no memory for it\n");
        return;
    }
    sound_drain();
    video_work_stop();
    take_shot();
    if (!states_take(shot_px)) printf("menu: no save states now\n");
    nvram_save();
    if (aside) memcpy(aside, machine_fast, MACHINE_FAST);
    video_set_ui(true);
    const ingame_ctx_t ic = {.shot = shot_px, .rgb = (const uint8_t (*)[3])shot_rgb, .title = machine.title,
                             .slot_thumb = states_thumb, .save = states_save, .load = states_load};
    ig_result_t r;
    while ((r = ingame_menu(&ic)) == IG_SETTINGS) run_settings();
    if (r == IG_QUIT) restart_into(NULL);
    machine_back();
    if (states_give()) settings_apply();
    if (r == IG_RESET) machine.reset(), machine_frames = 0;
    machine_on();
    input_menu_pressed();   /* the press that opened it is not a new one */
}

/* ---- */

static bool console_run_pending(void) { return pending_run[0] != 0; }

/* the welcome screen and the list, until a set runs */
static void menus(const char *autorun) {
    bool card;
    video_set_ui(true);
    ui_init();
    if (autorun[0]) {
        library_scan(&card);
        const int i = library_find(autorun);
        if (i < 0) printf("run: %s: not a set of %s in " ROM_DIR "\n", autorun, machine.id);
        else if (start(i)) return;
    } else if (g_set.welcome) {
        char clocks[48];
        speed_text(clocks, sizeof clocks);
        welcome_run(FRANK_BOARD_ID, FW_VERSION, clocks);
    }
    speed_boot_done();   /* the menus are up at the chosen clocks: they work */
    for (;;) {
        int item = 0;
        frank_crumb(STAGE_MENU, 0);
        switch (browser_run(&item, FRANK_BOARD_ID, FW_VERSION, console_run_pending)) {
        case BROWSER_SETTINGS: run_settings(); break;
        case BROWSER_INTERRUPTED: restart_into(pending_run);
        case BROWSER_PLAY:
            settings_save();   /* the set chosen */
            if (start(item)) return;
            restart_into(NULL);   /* what it took of the memory */
        }
    }
}

int main(void) {
    frank_init(FW_NAME, FW_VERSION);
    frank_crumb(STAGE_BOOT, 0);
    frank_console_add("run", cmd_run, "SET: start a set of " ROM_DIR " (its zip's name)");
    frank_console_add("stat", cmd_stat, "frames, times and sound since the last stat");
    frank_console_add("shot", cmd_shot, "the next frame to " SHOT_FILE " (BGR555)");
    frank_console_add("prof", cmd_prof, "US: sample core 0's PC every US microseconds");
    frank_console_add("prof1", cmd_prof1, "US: sample core 1's PC every US microseconds");
    frank_console_add("fskip", cmd_fskip, "0: every frame drawn, 1: late ones not, 2: none");
    frank_console_add("crt", cmd_crt, "N: the CRT look, 0 off, 1 scanlines, 2 grille (not saved)");
    frank_console_add("clocks", cmd_clocks, "[PSRAM FLASH]: the memory clocks now, or new ones (MHz) and a restart");
    const FRESULT sd = frank_sd_mount();
    printf("sd: %s\n", sd == FR_OK ? "mounted" : "no card");
    settings_load();
    /* the clocks the settings choose come before everything that sets its
     * dividers from them; a hang at them restarts with the defaults */
    frank_watchdog_start(4000);
    speed_apply();

    video_init(g_set.vga);
    video_start(sound_idle);
    frank_input_init();
    input_init();
#ifdef ARC_BENCH
    void arc_bench_init(void);
    arc_bench_init();
#endif
    frank_boot_ok();
    sound_apply_volume();

    char autorun[64] = "";
    FIL f;
    UINT br = 0;
    if (sd == FR_OK && f_open(&f, AUTORUN_FILE, FA_READ) == FR_OK) {
        f_read(&f, autorun, sizeof autorun - 1, &br);
        f_close(&f);
        autorun[br] = 0;
        autorun[strcspn(autorun, "\r\n")] = 0;
        f_unlink(AUTORUN_FILE);   /* once: a game that hangs leaves the board to the list */
    }
    menus(autorun);

    for (;;) {
        frank_prof_dump_if_done();
        frank_crumb_tick();
        frank_watchdog_feed();
        frank_console_poll(NULL, NULL);
        frank_input_poll();
        settings_dvi_check();
        if (pending_run[0]) restart_into(pending_run);
        if (input_menu_pressed()) paused();
        else run_frame();
    }
}
