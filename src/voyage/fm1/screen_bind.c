#include "voyage_app.h"

#define VW 120
#define VH 120
#define WORLD_H 360

#define CREAM 0xe71c
#define NAVY 0x10a2
#define INK 0x1863
#define TRAIN_GREEN 0x65ac
#define PLANE_BLUE 0x2dd8
#define ROCKET_RED 0xd840
#define WINDOW 0xfff8
#define STAR 0xffff
#define GROUND 0x9bd4
#define CLOUD 0xf7bd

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
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++)
            fb[(y * 2 + j) * VOYAGE_FB_W + x * 2 + i] = c;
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

static void draw_train(uint16_t *fb, int x, int y)
{
    rect_px(fb, x, y + 4, 8, 6, TRAIN_GREEN);
    rect_px(fb, x + 8, y, 6, 10, TRAIN_GREEN);
    rect_px(fb, x + 14, y + 3, 8, 7, TRAIN_GREEN);
    rect_px(fb, x + 21, y, 3, 10, TRAIN_GREEN);
    rect_px(fb, x + 10, y + 2, 3, 3, WINDOW);
    rect_px(fb, x + 16, y + 5, 4, 3, WINDOW);
    rect_px(fb, x + 2, y + 10, 4, 3, INK);
    rect_px(fb, x + 9, y + 10, 4, 3, INK);
    rect_px(fb, x + 16, y + 10, 4, 3, INK);
    rect_px(fb, x + 22, y - 2, 1, 2, 0x7b8c);
}

static void draw_plane(uint16_t *fb, int x, int y)
{
    rect_px(fb, x, y + 3, 16, 4, PLANE_BLUE);
    rect_px(fb, x + 5, y, 4, 9, PLANE_BLUE);
    rect_px(fb, x - 4, y + 5, 5, 2, PLANE_BLUE);
    rect_px(fb, x + 6, y + 4, 3, 2, WINDOW);
}

static void draw_rocket(uint16_t *fb, int x, int y, uint32_t frame)
{
    rect_px(fb, x + 4, y, 5, 12, ROCKET_RED);
    rect_px(fb, x + 5, y - 3, 3, 3, WINDOW);
    rect_px(fb, x + 1, y + 9, 3, 5, NAVY);
    rect_px(fb, x + 9, y + 9, 3, 5, NAVY);
    if ((frame / 8) % 2) {
        rect_px(fb, x + 5, y + 12, 3, 2, 0xfb40);
        rect_px(fb, x + 6, y + 14, 1, 2, 0xffe0);
    }
}

static void checker_border(uint16_t *fb, uint8_t day)
{
    uint16_t c = day > 50 ? NAVY : CREAM;
    for (int x = 0; x < VW; x++)
        for (int y = 0; y < 6; y++)
            if ((x + y) % 2 == 0)
                px(fb, x, y, c);
    for (int x = 0; x < VW; x++)
        for (int y = VH - 6; y < VH; y++)
            if ((x + y) % 2 == 0)
                px(fb, x, y, c);
}

void voyage_app_draw(const voyage_state *st, uint16_t *fb, uint32_t frame)
{
    uint8_t day = st->day_night;
    int cam_y = (100 - st->height) * (WORLD_H - VH) / 100;
    int scroll = (int)((uint32_t)frame * (1 + st->cutoff / 10) / 2) % (VW * 4);

    uint16_t sky = day > 50 ? CREAM : NAVY;
    uint16_t sky2 = day > 50 ? 0xd6b8 : 0x0008;
    uint16_t gnd = day > 50 ? GROUND : 0x1041;

    for (int sy = 0; sy < VH; sy++) {
        int wy = cam_y + sy;
        int layer = wy / VH;
        for (int sx = 0; sx < VW; sx++) {
            uint16_t c;
            if (layer >= 2) {
                c = lerp565(gnd, sky2, (uint8_t)((wy % VH) * 100 / VH));
                int lx = (sx + scroll) % VW;
                if (wy % VH > 100) {
                    if ((lx % 12) < 2) c = INK;
                    else if ((lx % 12) < 4 && (wy % VH) > 106) c = INK;
                }
                if (wy % VH > 96 && (lx % 6) < 3)
                    c = INK;
            } else if (layer == 1) {
                c = lerp565(sky, sky2, (uint8_t)((wy % VH) * 100 / VH));
                int lx = (sx * 2 + scroll) % (VW * 2);
                if ((wy % VH) > 30 && (wy % VH) < 44 && (lx % 47) < 14)
                    c = day > 50 ? CLOUD : 0x2a3a;
            } else {
                c = sky2;
                int lx = (sx + scroll / 2) % VW;
                if (((lx * 67 + (wy % VH) * 41) % 23) == 0)
                    c = (frame / 30 + lx) % 3 ? STAR : sky2;
            }
            px(fb, sx, sy, c);
        }
    }

    int base = cam_y;
    int ty = 300 - base;
    if (ty > -14 && ty < VH)
        draw_train(fb, 30, ty);
    int py = 170 - base;
    if (py > -12 && py < VH)
        draw_plane(fb, 40, py);
    int ry = 40 - base;
    if (ry > -16 && ry < VH)
        draw_rocket(fb, 50, ry, frame);

    checker_border(fb, day);

    char buf[16];
    uint16_t t = st->tempo_bpm;
    buf[0] = (char)('0' + t / 100);
    buf[1] = (char)('0' + (t / 10) % 10);
    buf[2] = (char)('0' + t % 10);
    buf[3] = ' '; buf[4] = 'b'; buf[5] = 'p'; buf[6] = 'm'; buf[7] = 0;
    draw_text(fb, 2, 7, buf, day > 50 ? INK : CREAM);
    draw_heart(fb, 36, 7, day > 50 ? 0xf800 : 0x841f);
    buf[0] = (char)('0' + day / 100);
    buf[1] = (char)('0' + (day / 10) % 10);
    buf[2] = (char)('0' + day % 10);
    buf[3] = 0;
    draw_text(fb, 43, 7, buf, day > 50 ? INK : CREAM);
}
