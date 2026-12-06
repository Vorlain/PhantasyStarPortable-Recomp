#ifndef PSP_RETRO_ACHIEVEMENTS_H
#define PSP_RETRO_ACHIEVEMENTS_H

#include <stdint.h>
#include "menu.h"

#define RA_MAX_ACHIEVEMENTS 32

typedef struct {
    uint32_t id;
    int      points;
    int      unlocked;
    char     title[48];
    char     desc[96];
    char     unlocked_at[32];
} ra_achievement;

void ra_init(const char *save_dir, int game_id, const char *user, const char *token);
void ra_shutdown(void);
void ra_update(const uint8_t *psp_ram, uint32_t ram_size);
int  ra_count(void);
int  ra_unlocked_count(void);
int  ra_total_points(void);
int  ra_unlocked_points(void);
const ra_achievement *ra_get(int index);
void ra_draw_toast(menu_image *img);

#endif
