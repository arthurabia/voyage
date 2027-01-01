#include "voyage_app.h"

#ifdef VOYAGE_HIRES
#define SS 1
#define VW 240
#define VH 240
#else
#define SS 2
#define VW 120
#define VH 120
#endif
#define WORLD_H (VH * 3)

#define CREAM 0xe71c
#define NAVY 0x10a2
#define INK 0x1863
#define LOCO 0x65ac
#define LOCO_DARK 0x3a6b
#define PLANE 0x2dd8
#define SHIP 0xc638
#define WINDOW 0xfff8
#define STAR 0xffff
#define GROUND 0x9bd4
#define GROUND_DARK 0x6aa2
#define CLOUD 0xf7bd
#define SKY_NIGHT 0x0008
#define SKY2_NIGHT 0x18a3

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
    for (int j = 0; j < SS; j++)
        for (int i = 0; i < SS; i++)
            fb[(y * SS + j) * VOYAGE_FB_W + x * SS + i] = c;
}

static void rect_px(uint16_t *fb, int x, int y, int w, int h, uint16_t c)
{
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++)
            px(fb, x + i, y + j, c);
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
    rect_px(fb, x, y + 1, 2, 1, c);
    rect_px(fb, x + 3, y + 1, 2, 1, c);
    rect_px(fb, x, y + 2, 5, 1, c);
    rect_px(fb, x + 1, y + 3, 3, 1, c);
    px(fb, x + 2, y + 4, c);
}

static void draw_loco(uint16_t *fb, int x, int y, uint32_t frame, uint8_t day)
{
    uint16_t body = LOCO, dark = LOCO_DARK, win = WINDOW, wheel = 0xf800;
    if (day <= 50) { body = 0x8fce; dark = 0x5a8c; win = 0xdef5; wheel = 0xd840; }
    rect_px(fb, x, y + 9, 13, 11, dark);
    rect_px(fb, x + 2, y + 6, 9, 3, INK);
    rect_px(fb, x + 14, y, 10, 20, body);
    rect_px(fb, x + 13, y - 2, 12, 2, dark);
    rect_px(fb, x + 16, y + 3, 5, 5, win);
    rect_px(fb, x + 24, y + 7, 22, 11, body);
    rect_px(fb, x + 46, y + 6, 4, 12, dark);
    rect_px(fb, x + 43, y + 1, 5, 2, dark);
    rect_px(fb, x + 44, y + 3, 3, 4, dark);
    rect_px(fb, x + 34, y + 4, 4, 3, dark);
    rect_px(fb, x + 14, y + 18, 34, 2, INK);
    rect_px(fb, x + 50, y + 16, 5, 1, dark);
    rect_px(fb, x + 51, y + 17, 4, 1, dark);
    rect_px(fb, x + 52, y + 18, 3, 1, dark);
    rect_px(fb, x + 53, y + 19, 2, 1, dark);
    rect_px(fb, x + 28, y + 20, 8, 8, wheel);
    rect_px(fb, x + 37, y + 20, 8, 8, wheel);
    rect_px(fb, x + 31, y + 23, 2, 2, INK);
    rect_px(fb, x + 40, y + 23, 2, 2, INK);
    rect_px(fb, x + 47, y + 24, 4, 4, wheel);
    rect_px(fb, x + 48, y + 25, 2, 2, INK);
    rect_px(fb, x + 4, y + 22, 4, 4, wheel);
    rect_px(fb, x + 10, y + 22, 4, 4, wheel);
    rect_px(fb, x + 5, y + 23, 2, 2, INK);
    rect_px(fb, x + 11, y + 23, 2, 2, INK);
    int p = (int)(frame / 6) % 4;
    rect_px(fb, x + 44 + p, y - 1 - p, 3, 3, 0x7b8c);
    rect_px(fb, x + 47 + p * 2, y - 3 - p, 2, 2, 0x7b8c);
}

static void draw_plane(uint16_t *fb, int x, int y, uint32_t frame, uint8_t day)
{
    uint16_t body = PLANE, dark = 0xf800, win = WINDOW;
    if (day <= 50) { body = 0x6fde; dark = 0xd840; win = 0xdef5; }
    rect_px(fb, x, y + 8, 34, 7, body);
    rect_px(fb, x + 30, y + 7, 5, 9, dark);
    rect_px(fb, x + 12, y + 2, 6, 13, body);
    rect_px(fb, x + 14, y + 4, 3, 4, win);
    rect_px(fb, x - 8, y + 10, 9, 4, body);
    rect_px(fb, x - 7, y + 4, 3, 6, dark);
    rect_px(fb, x + 8, y + 15, 18, 3, dark);
    rect_px(fb, x + 12, y + 18, 4, 3, dark);
    rect_px(fb, x + 22, y + 18, 4, 3, body);
    if ((frame / 4) % 2) {
        rect_px(fb, x + 36, y + 4, 1, 13, INK);
    } else {
        rect_px(fb, x + 35, y + 5, 3, 1, INK);
        rect_px(fb, x + 35, y + 14, 3, 1, INK);
    }
}

static void draw_ship(uint16_t *fb, int x, int y, uint32_t frame, uint8_t day)
{
    uint16_t body = SHIP, dark = day > 50 ? 0x8418 : 0x5a8c;
    rect_px(fb, x + 6, y + 4, 14, 4, body);
    rect_px(fb, x + 8, y + 2, 4, 3, day > 50 ? WINDOW : 0xdef5);
    rect_px(fb, x, y, 6, 3, dark);
    rect_px(fb, x + 20, y, 6, 3, dark);
    rect_px(fb, x, y + 9, 6, 3, dark);
    rect_px(fb, x + 20, y + 9, 6, 3, dark);
    rect_px(fb, x + 2, y + 3, 2, 6, dark);
    rect_px(fb, x + 22, y + 3, 2, 6, dark);
    if ((frame / 6) % 2) {
        rect_px(fb, x + 26, y + 1, 2, 2, 0xfb40);
        rect_px(fb, x + 26, y + 9, 2, 2, 0xfb40);
    }
}

static void checker_border(uint16_t *fb, uint8_t day)
{
    uint16_t c = day > 50 ? NAVY : CREAM;
    for (int x = 0; x < VW; x++)
        for (int y = 0; y < 5; y++)
            if ((x + y) % 2 == 0)
                px(fb, x, y, c);
    for (int x = 0; x < VW; x++)
        for (int y = VH - 5; y < VH; y++)
            if ((x + y) % 2 == 0)
                px(fb, x, y, c);
}

void voyage_app_draw(const voyage_state *st, uint16_t *fb, uint32_t frame)
{
    uint8_t day = st->day_night;
    int cam_y = (100 - st->height) * (WORLD_H - VH) / 100;
    static uint32_t scroll_acc;
    scroll_acc += 1 + st->cutoff / 25;
    int scroll = (int)(scroll_acc >> 4) % (VW * 3);

    uint16_t sky = day > 50 ? CREAM : SKY_NIGHT;
    uint16_t sky2 = day > 50 ? 0xd6b8 : SKY2_NIGHT;
    uint16_t gnd = day > 50 ? GROUND : 0x1041;

    for (int sy = 0; sy < VH; sy++) {
        int wy = cam_y + sy;
        int layer = wy / VH;
        int ly = wy % VH;
        for (int sx = 0; sx < VW; sx++) {
            uint16_t c;
            if (layer >= 2) {
                c = ly > 88 ? gnd : lerp565(sky, sky2, (uint8_t)(ly * 100 / 88));
                int lx = (sx + scroll) % VW;
                int lx2 = (sx + scroll / 2) % VW;
                if (ly > 88) {
                    if ((lx % 8) < 1 && ly > 96) c = GROUND_DARK;
                    if ((lx2 % 23) < 6 && ly > 70 && ly <= 88) c = day > 50 ? 0x86c5 : 0x2a3a;
                }
                if (ly >= 92 && ly <= 95 && (lx % 4) < 2) c = INK;
            } else if (layer == 1) {
                c = lerp565(sky, sky2, (uint8_t)(ly * 100 / VH));
                int lx = (sx * 2 + scroll) % (VW * 2);
                if (ly > 22 && ly < 34 && (lx % 67) < 8)
                    c = day > 50 ? CLOUD : 0x2a3a;
                if (ly > 40 && ly < 48 && (lx % 89) < 6)
                    c = day > 50 ? CLOUD : 0x2a3a;
            } else {
                c = sky2;
                int lx = (sx + scroll / 3) % VW;
                if (((lx * 67 + ly * 41) % 19) == 0)
                    c = (frame / 30 + lx) % 3 ? STAR : sky2;
            }
            px(fb, sx, sy, c);
        }
    }

    int base = cam_y;
    int ty = VH * 2 + VH - 30 - base;
    if (ty > -32 && ty < VH)
        draw_loco(fb, 20, ty, frame, day);
    int py = VH + VH - 56 - base;
    if (py > -24 && py < VH)
        draw_plane(fb, 34, py, frame, day);
    int ry = VH - 72 - base;
    if (ry > -14 && ry < VH)
        draw_ship(fb, 42, ry, frame, day);

    checker_border(fb, day);

    char buf[16];
    uint16_t t = st->tempo_bpm;
    buf[0] = (char)('0' + t / 100);
    buf[1] = (char)('0' + (t / 10) % 10);
    buf[2] = (char)('0' + t % 10);
    buf[3] = ' '; buf[4] = 'b'; buf[5] = 'p'; buf[6] = 'm'; buf[7] = 0;
    draw_text(fb, 2, 6, buf, day > 50 ? INK : CREAM);
    draw_heart(fb, 36, 6, day > 50 ? 0xf800 : 0x841f);
    buf[0] = (char)('0' + day / 100);
    buf[1] = (char)('0' + (day / 10) % 10);
    buf[2] = (char)('0' + day % 10);
    buf[3] = 0;
    draw_text(fb, 43, 6, buf, day > 50 ? INK : CREAM);
}
