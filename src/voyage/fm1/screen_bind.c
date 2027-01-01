#include "voyage_app.h"

#define SKY_TOP_DAY 0x529d
#define SKY_BOT_DAY 0xdef5
#define SKY_TOP_NIGHT 0x0008
#define SKY_BOT_NIGHT 0x4a2d
#define GROUND_DAY 0x7da0
#define GROUND_NIGHT 0x18c3
#define SUN 0xffdf
#define MOON 0xe79f
#define STAR 0xffff
#define TRAIN_BODY 0xc618
#define TRAIN_WINDOW 0xffe0
#define PLANE_BODY 0xf800
#define ROCKET_BODY 0xfd20

static uint16_t lerp565(uint16_t a, uint16_t b, uint8_t t)
{
    uint8_t ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    uint8_t br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    uint16_t r = (uint16_t)(ar + (br - ar) * t / 100);
    uint16_t g = (uint16_t)(ag + (bg - ag) * t / 100);
    uint16_t bl = (uint16_t)(ab + (bb - ab) * t / 100);
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

static void fill_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > VOYAGE_FB_W) w = VOYAGE_FB_W - x;
    if (y + h > VOYAGE_FB_H) h = VOYAGE_FB_H - y;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            fb[(y + j) * VOYAGE_FB_W + x + i] = c;
}

static void draw_train(uint16_t *fb, int x, int y, uint16_t body)
{
    fill_rect(fb, x, y, 30, 12, body);
    fill_rect(fb, x + 4, y + 3, 6, 5, TRAIN_WINDOW);
    fill_rect(fb, x + 13, y + 3, 6, 5, TRAIN_WINDOW);
    fill_rect(fb, x + 22, y + 3, 6, 5, TRAIN_WINDOW);
    fill_rect(fb, x + 2, y + 12, 5, 5, 0x0000);
    fill_rect(fb, x + 12, y + 12, 5, 5, 0x0000);
    fill_rect(fb, x + 23, y + 12, 5, 5, 0x0000);
}

static void draw_plane(uint16_t *fb, int x, int y, uint16_t body)
{
    fill_rect(fb, x, y + 4, 26, 6, body);
    fill_rect(fb, x + 8, y, 6, 14, body);
    fill_rect(fb, x - 6, y + 8, 8, 3, body);
    fill_rect(fb, x + 10, y + 3, 5, 4, TRAIN_WINDOW);
}

static void draw_rocket(uint16_t *fb, int x, int y, uint16_t body)
{
    fill_rect(fb, x + 6, y, 8, 22, body);
    fill_rect(fb, x + 8, y - 6, 4, 6, 0xf800);
    fill_rect(fb, x + 2, y + 16, 5, 8, 0xf800);
    fill_rect(fb, x + 13, y + 16, 5, 8, 0xf800);
    fill_rect(fb, x + 8, y + 5, 4, 5, TRAIN_WINDOW);
}

static uint8_t star_x(uint8_t i) { return (uint8_t)((i * 67 + 13) % VOYAGE_FB_W); }
static uint8_t star_y(uint8_t i) { return (uint8_t)((i * 41 + 29) % 140); }

void voyage_app_draw(const voyage_state *st, uint16_t *fb, uint32_t frame)
{
    uint8_t day = st->day_night;
    uint8_t night = (uint8_t)(100 - day);
    uint16_t top = lerp565(SKY_TOP_NIGHT, SKY_TOP_DAY, day);
    uint16_t bot = lerp565(SKY_BOT_NIGHT, SKY_BOT_DAY, day);
    uint16_t ground = lerp565(GROUND_NIGHT, GROUND_DAY, day);

    for (int y = 0; y < VOYAGE_FB_H; y++) {
        uint16_t c = lerp565(top, bot, (uint8_t)(y * 100 / VOYAGE_FB_H));
        for (int x = 0; x < VOYAGE_FB_W; x++)
            fb[y * VOYAGE_FB_W + x] = c;
    }

    if (day > 50) {
        int sx = 180, sy = 40;
        fill_rect(fb, sx - 10, sy - 10, 20, 20, SUN);
    } else {
        int mx = 180, my = 40;
        fill_rect(fb, mx - 8, my - 8, 16, 16, MOON);
        fill_rect(fb, mx - 2, my - 8, 10, 16, top);
    }

    uint8_t nstars = (uint8_t)(night * 40 / 100);
    for (uint8_t i = 0; i < nstars; i++) {
        if ((i + frame / 30) % 3)
            fb[star_y(i) * VOYAGE_FB_W + star_x(i)] = STAR;
    }

    uint8_t zone = voyage_zone(st->height);
    int scroll = (int)((uint32_t)frame * st->cutoff / 200) % VOYAGE_FB_W;

    if (zone == VOYAGE_ZONE_TRAIN) {
        int gy = 190;
        fill_rect(fb, 0, gy, VOYAGE_FB_W, VOYAGE_FB_H - gy, ground);
        for (int x = -scroll; x < VOYAGE_FB_W; x += 40)
            fill_rect(fb, x, gy - 14, 10, 14, 0x4a08);
        draw_train(fb, 60, gy - 17, TRAIN_BODY);
    } else if (zone == VOYAGE_ZONE_PLANE) {
        for (int x = -scroll / 2; x < VOYAGE_FB_W; x += 70)
            fill_rect(fb, x, 60 + (x % 30), 34, 10, 0xfdfe);
        draw_plane(fb, 90, 100, PLANE_BODY);
    } else {
        draw_rocket(fb, 110, 90 + (int)(st->height - 67), ROCKET_BODY);
        if ((frame / 10) % 2)
            fill_rect(fb, 112, 118 + (int)(st->height - 67), 16, 8, 0xfb00);
    }
}
