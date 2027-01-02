#include "voyage_app.h"
#include "sprites.h"

#define VW 240
#define VH 240
#define WORLD_H (VH * 3)

#define PAL00 0xde73
#define PAL03 0x9a89
#define PAL04 0x720a
#define PAL05 0x49e8
#define PAL11 0xacf1
#define PAL13 0xad0b
#define SKY_DAY_TOP PAL00
#define SKY_DAY_BOT PAL11
#define SKY_NIGHT_TOP PAL05
#define SKY_NIGHT_BOT PAL04
#define GROUND_DAY PAL13
#define GROUND_NIGHT PAL05
#define STAR PAL00
#define INK PAL05

static uint16_t lerp565(uint16_t a, uint16_t b, uint8_t t)
{
    uint8_t ar = (a >> 11) & 31, ag = (a >> 5) & 63, ab = a & 31;
    uint8_t br = (b >> 11) & 31, bg = (b >> 5) & 63, bb = b & 31;
    uint16_t r = (uint16_t)(ar + (br - ar) * t / 100);
    uint16_t g = (uint16_t)(ag + (bg - ag) * t / 100);
    uint16_t bl = (uint16_t)(ab + (bb - ab) * t / 100);
    return (uint16_t)((r << 11) | (g << 5) | bl);
}

static void px(uint16_t *fb, int x, int y, uint16_t c)
{
    if (x < 0 || y < 0 || x >= VW || y >= VH)
        return;
    fb[y * VW + x] = c;
}

static void rect(uint16_t *fb, int x, int y, int w, int h, uint16_t c)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            px(fb, x + i, y + j, c);
}

static void blit(uint16_t *fb, const uint16_t *spr, int w, int h, int x, int y)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            uint16_t c = spr[j * w + i];
            if (c != VOYAGE_SPRITE_KEY)
                px(fb, x + i, y + j, c);
        }
}

static uint32_t hash2(uint32_t a, uint32_t b)
{
    uint32_t h = a * 2654435761u + b * 40503u + 12345u;
    h ^= h >> 13;
    h *= 1274126177u;
    return h ^ (h >> 16);
}

static const uint8_t FONT[][5] = {
    ['0'] = {0x7, 0x5, 0x5, 0x5, 0x7},
    ['1'] = {0x2, 0x6, 0x2, 0x2, 0x7},
    ['2'] = {0x7, 0x1, 0x7, 0x4, 0x7},
    ['3'] = {0x7, 0x1, 0x7, 0x1, 0x7},
    ['4'] = {0x5, 0x5, 0x7, 0x1, 0x1},
    ['5'] = {0x7, 0x4, 0x7, 0x1, 0x7},
    ['6'] = {0x7, 0x4, 0x7, 0x5, 0x7},
    ['7'] = {0x7, 0x1, 0x1, 0x2, 0x2},
    ['8'] = {0x7, 0x5, 0x7, 0x5, 0x7},
    ['9'] = {0x7, 0x5, 0x7, 0x1, 0x7},
    ['b'] = {0x6, 0x7, 0x5, 0x5, 0x7},
    ['p'] = {0x7, 0x5, 0x7, 0x4, 0x4},
    ['m'] = {0x0, 0xA, 0xF, 0xF, 0xF},
    [' '] = {0, 0, 0, 0, 0},
};

static void draw_char(uint16_t *fb, int x, int y, char ch, uint16_t c)
{
    const uint8_t *g = FONT[(unsigned char)ch];
    for (int r = 0; r < 5; r++)
        for (int col = 0; col < 3; col++)
            if (g[r] & (4 >> col))
                px(fb, x + col, y + r, c);
}

static void draw_text(uint16_t *fb, int x, int y, const char *s, uint16_t c)
{
    while (*s) {
        draw_char(fb, x, y, *s, c);
        x += 4;
        s++;
    }
}

static void draw_heart(uint16_t *fb, int x, int y, uint16_t c)
{
    rect(fb, x, y + 2, 4, 2, c);
    rect(fb, x + 8, y + 2, 4, 2, c);
    rect(fb, x, y + 4, 12, 3, c);
    rect(fb, x + 2, y + 7, 8, 2, c);
    rect(fb, x + 4, y + 9, 4, 2, c);
    px(fb, x + 5, y + 11, c);
}

void voyage_app_draw(const voyage_state *st, uint16_t *fb, uint32_t frame)
{
    uint8_t day = st->day_night;
    uint8_t night = (uint8_t)(100 - day);
    static const uint8_t WP_H[7] = {0, 32, 33, 65, 66, 99, 100};
    static const int WP_CAM[7] = {480, 440, 240, 200, 40, 10, 0};
    int cam_y;
    {
        uint8_t h = st->height;
        int i = 0;
        while (i < 6 && h > WP_H[i + 1])
            i++;
        uint32_t span = WP_H[i + 1] - WP_H[i];
        uint32_t pos = h - WP_H[i];
        uint32_t u = span ? pos * 100 / span : 0;
        uint32_t e = u * u * (300 - 2 * u) / 10000;
        cam_y = WP_CAM[i] + (int)((int64_t)(WP_CAM[i + 1] - WP_CAM[i]) * e / 100);
    }
    static uint32_t scroll_acc;
    scroll_acc += 1 + st->cutoff / 20;
    int scroll = (int)(scroll_acc >> 3);

    uint16_t sky_top = lerp565(SKY_NIGHT_TOP, SKY_DAY_TOP, day);
    uint16_t sky_bot = lerp565(SKY_NIGHT_BOT, SKY_DAY_BOT, day);
    uint16_t gnd = lerp565(GROUND_NIGHT, GROUND_DAY, day);

    for (int sy = 0; sy < VH; sy++) {
        int wy = cam_y + sy;
        int layer = wy / VH;
        int ly = wy % VH;
        for (int sx = 0; sx < VW; sx++) {
            uint16_t c;
            int lx = (sx + scroll) % VW;
            if (layer >= 2) {
                c = ly > 190 ? gnd : lerp565(sky_top, sky_bot, (uint8_t)(ly * 100 / 190));
                if (ly > 190) {
                    if (hash2(lx, ly) % 17 == 0)
                        c = lerp565(gnd, INK, 20);
                    if (ly >= 214 && ly <= 220 && (lx % 8) < 5)
                        c = PAL05;
                    if (ly >= 222 && (lx % 8) < 6)
                        c = INK;
                } else if (ly > 120 && ly < 190) {
                    int hx = (lx + scroll / 4) % VW;
                    if ((hx % 160) < 70) {
                        int hill = 190 - ly;
                        c = lerp565(sky_bot, gnd, (uint8_t)(30 + hill / 2));
                    }
                }
            } else if (layer == 1) {
                c = lerp565(sky_top, sky_bot, (uint8_t)(ly * 100 / VH));
            } else {
                c = lerp565(SKY_NIGHT_TOP, SKY_NIGHT_BOT, (uint8_t)(ly * 100 / VH));
                uint32_t h = hash2(sx + scroll / 5, ly);
                if (h % 13 == 0)
                    c = ((frame / 25 + sx) % 4) ? STAR : c;
            }
            px(fb, sx, sy, c);
        }
    }

    int base = cam_y;
    if (day > 50)
        blit(fb, spr_sun, SPR_SUN_W, SPR_SUN_H, 180, 24);
    else
        blit(fb, spr_moon, SPR_MOON_W, SPR_MOON_H, 188, 28);

    for (int i = 0; i < 4; i++) {
        int cx = ((i * 173 + scroll / 2) % (VW + 120)) - 60;
        int cy = VH + 40 + (i * 47) % 80 - base;
        if (cy > -SPR_CLOUD_H && cy < VH)
            blit(fb, spr_cloud, SPR_CLOUD_W, SPR_CLOUD_H, cx, cy);
    }

    if (base > VH) {
        for (int i = 0; i < 5; i++) {
            int hx = ((i * 197 + scroll) % (VW + 80)) - 40;
            blit(fb, night > 50 ? spr_house_night : spr_house, SPR_HOUSE_W, SPR_HOUSE_H,
                 hx, VH * 2 + 150 + (i * 13) % 20 - base);
        }
        for (int i = 0; i < 7; i++) {
            int tx = ((i * 149 + scroll / 2) % (VW + 60)) - 30;
            blit(fb, spr_tree, SPR_TREE_W, SPR_TREE_H, tx, VH * 2 + 168 + (i * 7) % 12 - base);
        }
        for (int i = 0; i < 5; i++) {
            int pxp = ((i * 251 + scroll) % (VW + 40)) - 20;
            blit(fb, spr_pole, SPR_POLE_W, SPR_POLE_H, pxp, VH * 2 + 140 - base);
        }
    }

    int ty = VH * 2 + 150 - base;
    if (ty > -SPR_LOCO_H && ty < VH)
        blit(fb, spr_loco, SPR_LOCO_W, SPR_LOCO_H, 25, ty);
    if (ty > -SPR_LOCO_H && ty < VH) {
        int s = (int)(frame / 5) % 3;
        const uint16_t *sm = s == 0 ? spr_smoke0 : s == 1 ? spr_smoke1 : spr_smoke2;
        blit(fb, sm, 24, 24, 25 + 130 + s * 4, ty + 2 - s * 5);
        blit(fb, sm, 24, 24, 25 + 138 + s * 8, ty - 8 - s * 6);
    }
    int py = VH + 130 - base;
    if (py > -SPR_PLANE_H && py < VH)
        blit(fb, spr_plane, SPR_PLANE_W, SPR_PLANE_H, 35, py);
    int ry = 60 - base;
    if (st->height < 100 && ry > -SPR_SHIP_H && ry < VH) {
        const uint16_t *sh = ((frame / 6) % 2) ? spr_ship_glow : spr_ship;
        blit(fb, sh, SPR_SHIP_W, SPR_SHIP_H, 45, ry);
    }

    uint16_t hc = day > 50 ? INK : PAL00;
    char buf[16];
    uint16_t tp = st->tempo_bpm;
    buf[0] = (char)('0' + tp / 100);
    buf[1] = (char)('0' + (tp / 10) % 10);
    buf[2] = (char)('0' + tp % 10);
    buf[3] = ' '; buf[4] = 'b'; buf[5] = 'p'; buf[6] = 'm'; buf[7] = 0;
    draw_text(fb, 4, 5, buf, hc);
    draw_heart(fb, 44, 4, PAL03);
    buf[0] = (char)('0' + day / 100);
    buf[1] = (char)('0' + (day / 10) % 10);
    buf[2] = (char)('0' + day % 10);
    buf[3] = 0;
    draw_text(fb, 62, 5, buf, hc);
}
