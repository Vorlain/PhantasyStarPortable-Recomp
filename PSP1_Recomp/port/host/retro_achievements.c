#include "retro_achievements.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__has_include)
#if __has_include(<rc_client.h>)
#include <rc_client.h>
#define HAVE_RCHEEVOS 1
#endif
#endif

static ra_achievement g_ach[RA_MAX_ACHIEVEMENTS];
static int g_ach_n = 0;
static int g_game_id = 1;
static char g_json_path[512];
static char g_ra_user[64];
static char g_ra_token[128];

/* Toast animation state */
static int g_toast_idx = -1;
static int g_toast_frames = 0;
#define TOAST_TOTAL_FRAMES 240

static void now_str(char *buf, size_t cap) {
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);
    if (lt) strftime(buf, cap, "%Y-%m-%d %H:%M", lt);
    else snprintf(buf, cap, "UNLOCKED");
}

static void save_state(void) {
    if (!g_json_path[0]) return;
    FILE *f = fopen(g_json_path, "wb");
    if (!f) return;
    fprintf(f, "{\n  \"game_id\": %d,\n  \"user\": \"%s\",\n  \"achievements\": [\n", g_game_id, g_ra_user);
    for (int i = 0; i < g_ach_n; i++) {
        fprintf(f, "    {\"id\": %u, \"points\": %d, \"unlocked\": %d, \"title\": \"%s\", \"desc\": \"%s\", \"unlocked_at\": \"%s\"}%s\n",
                g_ach[i].id, g_ach[i].points, g_ach[i].unlocked, g_ach[i].title, g_ach[i].desc, g_ach[i].unlocked_at,
                (i + 1 < g_ach_n) ? "," : "");
    }
    fprintf(f, "  ]\n}\n");
    fclose(f);
}

static void load_state(void) {
    if (!g_json_path[0]) return;
    FILE *f = fopen(g_json_path, "rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > 65536) { fclose(f); return; }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return; }
    fread(buf, 1, (size_t)sz, f);
    buf[sz] = 0;
    fclose(f);
    for (int i = 0; i < g_ach_n; i++) {
        char pat[48];
        snprintf(pat, sizeof pat, "\"id\": %u", g_ach[i].id);
        char *p = strstr(buf, pat);
        if (!p) continue;
        char *u = strstr(p, "\"unlocked\": ");
        if (u && atoi(u + 12) == 1) {
            g_ach[i].unlocked = 1;
            char *at = strstr(p, "\"unlocked_at\": \"");
            if (at) {
                at += 16;
                char *end = strchr(at, '"');
                if (end && (size_t)(end - at) < sizeof g_ach[i].unlocked_at) {
                    memcpy(g_ach[i].unlocked_at, at, (size_t)(end - at));
                    g_ach[i].unlocked_at[end - at] = 0;
                }
            }
        }
    }
    free(buf);
}

static void add_ach(uint32_t id, int pts, const char *title, const char *desc) {
    if (g_ach_n >= RA_MAX_ACHIEVEMENTS) return;
    ra_achievement *a = &g_ach[g_ach_n++];
    memset(a, 0, sizeof *a);
    a->id = id;
    a->points = pts;
    snprintf(a->title, sizeof a->title, "%s", title);
    snprintf(a->desc, sizeof a->desc, "%s", desc);
}

static void unlock_idx(int idx) {
    if (idx < 0 || idx >= g_ach_n) return;
    if (g_ach[idx].unlocked) return;
    g_ach[idx].unlocked = 1;
    now_str(g_ach[idx].unlocked_at, sizeof g_ach[idx].unlocked_at);
    g_toast_idx = idx;
    g_toast_frames = TOAST_TOTAL_FRAMES;
    save_state();
}

void ra_init(const char *save_dir, int game_id, const char *user, const char *token) {
    memset(g_ach, 0, sizeof g_ach);
    g_ach_n = 0;
    g_game_id = game_id;
    g_toast_idx = -1;
    g_toast_frames = 0;
    snprintf(g_ra_user, sizeof g_ra_user, "%s", user && user[0] ? user : "GUARDIAN");
    snprintf(g_ra_token, sizeof g_ra_token, "%s", token ? token : "");
    if (save_dir && save_dir[0])
        snprintf(g_json_path, sizeof g_json_path, "%s\\achievements_psp%d.json", save_dir, game_id);
    else
        snprintf(g_json_path, sizeof g_json_path, "achievements_psp%d.json", game_id);

    if (game_id == 1) {
        add_ach(10001, 5,  "DUMMY TEST: GURHAL SIGNAL", "Test achievement triggered via F9 or F1 Menu");
        add_ach(10002, 10, "GUARDIAN RECRUIT", "Boot Phantasy Star Portable and initialize save RAM");
        add_ach(10003, 15, "FIELD DEPLOYMENT", "Enter a combat mission block on Parum, Neudaiz, or Moatoob");
        add_ach(10004, 25, "SEED PURIFIER", "Clear Story Act 1 and defeat the SEED vanguard");
        add_ach(10005, 25, "AD-HOC SQUADRON", "Connect with another Guardian in Multi-Mode");
        add_ach(10006, 50, "A-RANK HUNTER", "Reach Character Level 50 in Phantasy Star Portable");
    } else {
        add_ach(20001, 5,  "DUMMY TEST: CLAD-6 LINK", "Test achievement triggered via F9 or F1 Menu");
        add_ach(20002, 10, "LITTLE WING MERCENARY", "Boot Phantasy Star Portable 2 on Clad-6");
        add_ach(20003, 15, "PHOTON CHAIN MASTER", "Enter an active mission field with your partner machinery");
        add_ach(20004, 25, "SUBSPACE EXPLORER", "Complete Episode 1 Chapter 1 with S-Rank clear");
        add_ach(20005, 25, "MULTI-LOBBY PIONEER", "Join or host an Online / Ad-Hoc Multi-Lobby session");
        add_ach(20006, 50, "VETERAN GUARDIAN", "Reach Character Level 100 in Phantasy Star Portable 2");
    }
    load_state();
    save_state();
}

void ra_shutdown(void) { save_state(); }


static uint32_t g_poll_ticks = 0;
void ra_update(const uint8_t *psp_ram, uint32_t ram_size) {
    if (g_toast_frames > 0) g_toast_frames--;
    if (!psp_ram || ram_size < 0x01800000u) return;
    if ((++g_poll_ticks % 60u) != 0u) return;

    /* Check if launcher wrote a remote test trigger flag */
    FILE *tf = fopen("ra_test_trigger.flag", "rb");
    if (tf) {
        fclose(tf);
        remove("ra_test_trigger.flag");
        ra_trigger_dummy();
    }

    /* Live PSP user RAM evaluation (0x08800000..0x0A000000 mapped at offset 0x00800000) */
    uint32_t nonzero = 0;
    for (uint32_t off = 0x00880000u; off < 0x00900000u; off += 4096u) {
        uint32_t v = *(const uint32_t *)(psp_ram + off);
        if (v != 0) nonzero++;
    }
    if (nonzero > 24 && g_ach_n > 1 && !g_ach[1].unlocked) {
        unlock_idx(1);
    }
}

int ra_count(void) { return g_ach_n; }
int ra_unlocked_count(void) {
    int c = 0;
    for (int i = 0; i < g_ach_n; i++) if (g_ach[i].unlocked) c++;
    return c;
}
int ra_total_points(void) {
    int p = 0;
    for (int i = 0; i < g_ach_n; i++) p += g_ach[i].points;
    return p;
}
int ra_unlocked_points(void) {
    int p = 0;
    for (int i = 0; i < g_ach_n; i++) if (g_ach[i].unlocked) p += g_ach[i].points;
    return p;
}
const ra_achievement *ra_get(int index) {
    return (index >= 0 && index < g_ach_n) ? &g_ach[index] : NULL;
}

static void fill_box(menu_image *img, int x, int y, int w, int h, uint32_t argb) {
    for (int j = y; j < y + h; j++) {
        if (j < 0 || j >= img->h) continue;
        for (int i = x; i < x + w; i++) {
            if (i < 0 || i >= img->w) continue;
            img->px[j * img->w + i] = argb;
        }
    }
}

static void border_box(menu_image *img, int x, int y, int w, int h, uint32_t argb) {
    fill_box(img, x, y, w, 1, argb);
    fill_box(img, x, y + h - 1, w, 1, argb);
    fill_box(img, x, y, 1, h, argb);
    fill_box(img, x + w - 1, y, 1, h, argb);
}

void ra_draw_toast(menu_image *img) {
    if (!img || !img->px || g_toast_frames <= 0 || g_toast_idx < 0 || g_toast_idx >= g_ach_n) return;
    const ra_achievement *a = &g_ach[g_toast_idx];
    const int bw = 248, bh = 44;
    int slide = 0;
    if (g_toast_frames > TOAST_TOTAL_FRAMES - 20)
        slide = (g_toast_frames - (TOAST_TOTAL_FRAMES - 20)) * 13;
    else if (g_toast_frames < 20)
        slide = (20 - g_toast_frames) * 13;

    const int x0 = img->w - bw - 10 + slide;
    const int y0 = 10;
    fill_box(img, x0, y0, bw, bh, 0xEC10182Au);
    border_box(img, x0, y0, bw, bh, 0xFFFFD040u);
    fill_box(img, x0 + 5, y0 + 6, 30, 32, 0xFF26385Eu);
    border_box(img, x0 + 5, y0 + 6, 30, 32, 0xFFFFD040u);
    menu_text(img, x0 + 11, y0 + 18, "RA!", 0xFFD040u);

    char hdr[64];
    snprintf(hdr, sizeof hdr, "ACHIEVEMENT UNLOCKED (+%d PTS)", a->points);
    menu_text(img, x0 + 42, y0 + 6, hdr, 0xFFD040u);
    char tline[40], dline[40];
    snprintf(tline, sizeof tline, "%.32s", a->title);
    snprintf(dline, sizeof dline, "%.33s", a->desc);
    menu_text(img, x0 + 42, y0 + 18, tline, 0xFFFFFFu);
    menu_text(img, x0 + 42, y0 + 29, dline, 0x9EB0CEu);
}

