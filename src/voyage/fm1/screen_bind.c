#include "voyage_app.h"

#define VW 240
#define VH 240
#define WORLD_H (VH * 3)

#define CREAM 0xe71c
#define NAVY 0x10a2
#define INK 0x1863
#define SKY_DAY_TOP 0x529d
#define SKY_DAY_BOT 0xdef5
#define SKY_NIGHT_TOP 0x0008
#define SKY_NIGHT_BOT 0x2a10
#define GROUND_DAY 0x7da0
#define GROUND_NIGHT 0x1041
#define STAR 0xffff
#define SUN 0xffdf
#define MOON 0xe79f
#define CLOUD_DAY 0xffff
#define CLOUD_NIGHT 0x3a4c
#define LOCO_GREEN 0x4caf
#define LOCO_DARK 0x2e6b
#define WHEEL_RED 0xf800
#define WINDOW_LIT 0xffe0
#define PLANE_BODY 0x2dd8
#define PLANE_DARK 0xf800
#define SHIP 0xc638
#define SHIP_DARK 0x8418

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

static void disc(uint16_t *fb, int cx, int cy, int r, uint16_t c)
{
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++)
            if (x * x + y * y <= r * r)
                px(fb, cx + x, cy + y, c);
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

static void draw_sun(uint16_t *fb, int cx, int cy)
{
    disc(fb, cx, cy, 16, SUN);
    disc(fb, cx - 4, cy - 4, 10, 0xfff0);
    for (int i = 0; i < 8; i++) {
        int dx = (i % 2 == 0) ? 1 : 0;
        int x0 = cx + (i < 4 ? 22 : -24);
        int y0 = cy + (i % 4 - 1) * 10 - 2;
        rect(fb, x0, y0, 4, 4, SUN);
        (void)dx;
    }
}

static void draw_moon(uint16_t *fb, int cx, int cy, uint16_t sky)
{
    disc(fb, cx, cy, 14, MOON);
    disc(fb, cx + 6, cy - 4, 11, sky);
    disc(fb, cx - 4, cy + 5, 3, 0xce79);
    disc(fb, cx - 8, cy - 2, 2, 0xce79);
}

static void draw_cloud(uint16_t *fb, int x, int y, uint16_t c, uint16_t shade)
{
    disc(fb, x + 10, y + 8, 8, c);
    disc(fb, x + 22, y + 4, 10, c);
    disc(fb, x + 36, y + 8, 9, c);
    disc(fb, x + 24, y + 11, 11, c);
    rect(fb, x + 4, y + 10, 38, 6, c);
    rect(fb, x + 8, y + 15, 30, 3, shade);
}

static void draw_tree(uint16_t *fb, int x, int y, uint16_t trunk, uint16_t leaf)
{
    rect(fb, x + 4, y + 14, 6, 12, trunk);
    disc(fb, x + 7, y + 8, 10, leaf);
    disc(fb, x + 2, y + 13, 6, leaf);
    disc(fb, x + 12, y + 13, 6, leaf);
}

static void draw_house(uint16_t *fb, int x, int y, uint16_t wall, uint16_t roof, uint16_t win, int lit)
{
    rect(fb, x, y + 12, 26, 18, wall);
    rect(fb, x - 3, y + 6, 32, 7, roof);
    rect(fb, x + 4, y, 5, 7, roof);
    rect(fb, x + 4, y + 17, 6, 6, lit ? WINDOW_LIT : win);
    rect(fb, x + 16, y + 17, 6, 6, lit ? WINDOW_LIT : win);
    rect(fb, x + 10, y + 22, 7, 8, roof);
}

static void draw_loco(uint16_t *fb, int x, int y, uint32_t frame, uint8_t day)
{
    uint16_t body = day > 50 ? LOCO_GREEN : 0x8fce;
    uint16_t dark = day > 50 ? LOCO_DARK : 0x5a8c;
    uint16_t win = day > 50 ? WINDOW_LIT : 0xdef5;
    uint16_t wh = day > 50 ? WHEEL_RED : 0xd840;

    rect(fb, x, y + 34, 40, 30, dark);
    rect(fb, x + 4, y + 26, 32, 8, INK);
    rect(fb, x + 42, y + 30, 44, 34, body);
    rect(fb, x + 42, y + 30, 44, 6, dark);
    rect(fb, x + 86, y + 26, 16, 38, dark);
    rect(fb, x + 102, y + 58, 12, 6, dark);
    rect(fb, x + 114, y + 44, 6, 20, dark);
    rect(fb, x + 110, y + 38, 14, 7, dark);
    rect(fb, x + 112, y + 32, 10, 7, dark);
    rect(fb, x + 70, y + 22, 12, 9, dark);
    rect(fb, x + 40, y + 8, 46, 56, body);
    rect(fb, x + 38, y + 4, 50, 6, dark);
    rect(fb, x + 46, y + 16, 12, 12, win);
    rect(fb, x + 64, y + 16, 12, 12, win);
    rect(fb, x + 40, y + 60, 74, 6, INK);
    rect(fb, x + 120, y + 52, 14, 4, dark);
    rect(fb, x + 122, y + 56, 12, 4, dark);
    rect(fb, x + 124, y + 60, 10, 4, dark);
    rect(fb, x + 126, y + 64, 8, 3, dark);
    rect(fb, x + 128, y + 67, 6, 2, dark);
    rect(fb, x + 100, y + 64, 26, 10, wh);
    rect(fb, x + 60, y + 66, 30, 12, wh);
    rect(fb, x + 20, y + 68, 26, 10, wh);
    rect(fb, x + 100, y + 67, 26, 3, INK);
    rect(fb, x + 60, y + 70, 30, 3, INK);
    rect(fb, x + 20, y + 72, 26, 3, INK);
    rect(fb, x + 110, y + 67, 6, 6, INK);
    rect(fb, x + 70, y + 73, 6, 6, INK);
    rect(fb, x + 30, y + 74, 6, 6, INK);
    rect(fb, x + 46, y + 76, 30, 4, dark);
    int p = (int)(frame / 5) % 5;
    disc(fb, x + 117 + p * 4, y + 26 - p * 5, 4 + p, 0x7b8c);
    disc(fb, x + 122 + p * 7, y + 16 - p * 6, 3 + p, 0x6b7c);
    disc(fb, x + 128 + p * 9, y + 6 - p * 6, 2 + p, 0x5a6b);
}

static void draw_plane(uint16_t *fb, int x, int y, uint32_t frame, uint8_t day)
{
    uint16_t body = day > 50 ? PLANE_BODY : 0x6fde;
    uint16_t dark = PLANE_DARK;
    uint16_t win = day > 50 ? 0xbdf7 : 0xdef5;

    rect(fb, x, y + 26, 110, 22, body);
    rect(fb, x + 96, y + 22, 18, 30, dark);
    rect(fb, x + 38, y + 8, 26, 40, body);
    rect(fb, x + 44, y + 16, 14, 12, win);
    rect(fb, x - 30, y + 34, 32, 12, body);
    rect(fb, x - 28, y + 12, 12, 24, dark);
    rect(fb, x + 20, y + 48, 70, 10, dark);
    rect(fb, x + 30, y + 58, 12, 10, dark);
    rect(fb, x + 70, y + 58, 12, 10, dark);
    disc(fb, x + 36, y + 63, 7, INK);
    disc(fb, x + 76, y + 63, 7, INK);
    disc(fb, x + 36, y + 63, 3, 0xdef5);
    disc(fb, x + 76, y + 63, 3, 0xdef5);
    if ((frame / 3) % 2) {
        rect(fb, x + 116, y + 18, 3, 42, INK);
    } else {
        rect(fb, x + 112, y + 20, 12, 3, INK);
        rect(fb, x + 112, y + 56, 12, 3, INK);
        rect(fb, x + 112, y + 38, 12, 3, INK);
    }
}

static void draw_ship(uint16_t *fb, int x, int y, uint32_t frame, uint8_t day)
{
    uint16_t body = day > 50 ? SHIP : 0xa5b8;
    uint16_t dark = day > 50 ? SHIP_DARK : 0x5a8c;
    rect(fb, x + 20, y + 22, 70, 18, body);
    rect(fb, x + 34, y + 12, 22, 12, day > 50 ? WINDOW_LIT : 0xdef5);
    rect(fb, x, y, 20, 14, dark);
    rect(fb, x + 90, y, 20, 14, dark);
    rect(fb, x, y + 26, 20, 14, dark);
    rect(fb, x + 90, y + 26, 20, 14, dark);
    rect(fb, x + 8, y + 14, 10, 12, dark);
    rect(fb, x + 92, y + 14, 10, 12, dark);
    rect(fb, x + 2, y + 12, 6, 4, dark);
    rect(fb, x + 102, y + 12, 6, 4, dark);
    rect(fb, x + 2, y + 24, 6, 4, dark);
    rect(fb, x + 102, y + 24, 6, 4, dark);
    if ((frame / 6) % 2) {
        rect(fb, x + 110, y + 2, 6, 8, 0xfb40);
        rect(fb, x + 110, y + 30, 6, 8, 0xfb40);
        rect(fb, x + 117, y + 4, 4, 4, 0xffe0);
        rect(fb, x + 117, y + 32, 4, 4, 0xffe0);
    }
}

static void draw_hud(uint16_t *fb, const voyage_state *st)
{
    uint8_t day = st->day_night;
    uint16_t c = day > 50 ? INK : CREAM;
    char buf[16];
    uint16_t t = st->tempo_bpm;
    buf[0] = (char)('0' + t / 100);
    buf[1] = (char)('0' + (t / 10) % 10);
    buf[2] = (char)('0' + t % 10);
    buf[3] = ' '; buf[4] = 'b'; buf[5] = 'p'; buf[6] = 'm'; buf[7] = 0;
    draw_text(fb, 4, 6, buf, c);
    draw_heart(fb, 44, 5, day > 50 ? 0xf800 : 0x841f);
    buf[0] = (char)('0' + day / 100);
    buf[1] = (char)('0' + (day / 10) % 10);
    buf[2] = (char)('0' + day % 10);
    buf[3] = 0;
    draw_text(fb, 62, 6, buf, c);
}

void voyage_app_draw(const voyage_state *st, uint16_t *fb, uint32_t frame)
{
    uint8_t day = st->day_night;
    uint8_t night = (uint8_t)(100 - day);
    int cam_y = (100 - st->height) * (WORLD_H - VH) / 100;
    static uint32_t scroll_acc;
    scroll_acc += 1 + st->cutoff / 20;
    int scroll = (int)(scroll_acc >> 3);

    uint16_t sky_top = lerp565(SKY_NIGHT_TOP, SKY_DAY_TOP, day);
    uint16_t sky_bot = lerp565(SKY_NIGHT_BOT, SKY_DAY_BOT, day);
    uint16_t gnd = lerp565(GROUND_NIGHT, GROUND_DAY, day);
    uint16_t cloudc = day > 50 ? CLOUD_DAY : CLOUD_NIGHT;
    uint16_t cloud_shade = day > 50 ? 0xd6b8 : 0x2a3a;

    for (int sy = 0; sy < VH; sy++) {
        int wy = cam_y + sy;
        int layer = wy / VH;
        int ly = wy % VH;
        for (int sx = 0; sx < VW; sx++) {
            uint16_t c;
            if (layer >= 2) {
                c = ly > 190 ? gnd : lerp565(sky_top, sky_bot, (uint8_t)(ly * 100 / 190));
                int lx = (sx + scroll) % VW;
                int lx2 = (sx + scroll / 3) % VW;
                if (ly > 190) {
                    if (hash2(lx, ly) % 17 == 0)
                        c = lerp565(gnd, INK, 20);
                    if ((lx % 24) < 3 && ly > 206)
                        c = 0x5a50;
                    if (ly >= 214 && ly <= 220 && (lx % 8) < 5)
                        c = INK;
                    if (ly >= 222 && (lx % 8) < 6)
                        c = INK;
                } else {
                    int hx = (lx2 * 2 + scroll / 6) % (VW * 2);
                    if (ly > 120 && ly < 190 && (hx % 160) < 70) {
                        int hill = 190 - ly;
                        int hw = 35 - hill / 4;
                        if (hw > 8)
                            c = lerp565(sky_bot, gnd, (uint8_t)(30 + hill));
                    }
                }
            } else if (layer == 1) {
                c = lerp565(sky_top, sky_bot, (uint8_t)(ly * 100 / VH));
                int lx = (sx + scroll / 2) % VW;
                if (ly > 40 && ly < 80 && (lx % 130) < 46)
                    c = cloudc;
                if (ly > 90 && ly < 120 && (lx % 170) < 40)
                    c = cloudc;
                if (ly > 150 && ly < 175 && (lx % 210) < 36)
                    c = lerp565(cloudc, cloud_shade, 40);
            } else {
                c = lerp565(SKY_NIGHT_TOP, SKY_NIGHT_BOT, (uint8_t)(ly * 100 / VH));
                int lx = (sx + scroll / 5) % VW;
                uint32_t h = hash2(lx, ly);
                if (h % 13 == 0)
                    c = ((frame / 25 + lx) % 4) ? STAR : c;
                if (ly > 60 && ly < 90 && (lx % 200) < 40)
                    c = 0x18a3;
            }
            px(fb, sx, sy, c);
        }
    }

    int base = cam_y;
    if (day > 50)
        draw_sun(fb, 196, 40);
    else
        draw_moon(fb, 196, 40, lerp565(SKY_NIGHT_TOP, SKY_NIGHT_BOT, 20));

    for (int i = 0; i < 4; i++) {
        int cx = ((i * 173 + scroll / 2) % (VW + 80)) - 40;
        int cy = 50 + (i * 47) % 90;
        int layer = (cam_y + cy) / VH;
        if (layer == 1)
            draw_cloud(fb, cx, cy - base, cloudc, cloud_shade);
    }

    if (base > VH) {
        for (int i = 0; i < 6; i++) {
            int hx = ((i * 197 + scroll) % (VW + 60)) - 30;
            if (hx > -40 && hx < VW)
                draw_house(fb, hx, VH * 2 + 210 + (i * 13) % 18 - base, day > 50 ? 0xe8d8 : 0x2a3a,
                           day > 50 ? 0xc060 : 0x18a3, 0x8a6b, night > 50);
        }
        for (int i = 0; i < 8; i++) {
            int tx = ((i * 149 + scroll / 2) % (VW + 60)) - 30;
            if (tx > -20 && tx < VW)
                draw_tree(fb, tx, VH * 2 + 196 + (i * 7) % 10 - base, 0x5a3a, day > 50 ? 0x4a8c : 0x2a5a);
        }
        for (int i = 0; i < 5; i++) {
            int pxp = ((i * 251 + scroll) % (VW + 40)) - 20;
            if (pxp > -10 && pxp < VW) {
                int py2 = VH * 2 + 186 - base;
                rect(fb, pxp, py2, 4, 24, 0x5a3a);
                rect(fb, pxp - 6, py2, 16, 3, 0x5a3a);
                rect(fb, pxp - 6, py2 + 8, 16, 2, 0x5a3a);
            }
        }
    }

    int ty = VH * 2 + VH - 80 - base;
    if (ty > -90 && ty < VH)
        draw_loco(fb, 30, ty, frame, day);
    int py = VH + VH - 90 - base;
    if (py > -80 && py < VH)
        draw_plane(fb, 40, py, frame, day);
    int ry = VH - 60 - base;
    if (ry > -50 && ry < VH)
        draw_ship(fb, 50, ry, frame, day);

    draw_hud(fb, st);
}
