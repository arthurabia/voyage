#include "voyage_app.h"

#define SKY_TOP_DAY 0x6d5b
#define SKY_BOT_DAY 0xc7d8
#define SKY_TOP_NIGHT 0x0008
#define SKY_BOT_NIGHT 0x2a10
#define GROUND_DAY 0x39c2
#define GROUND_NIGHT 0x1041
#define FIRE 0xfb40
#define FIRE_HI 0xffe0
#define STAR 0xce79
#define TRAIN_BODY 0xc000
#define PLANE_BODY 0x04d8
#define ROCKET_BODY 0xfd20
#define WINDOW 0xffc0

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
    if (x < 0 || y < 0 || x >= VOYAGE_FB_W / 2 || y >= VOYAGE_FB_H / 2)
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

static void rect_blend(uint16_t *fb, int x, int y, int w, int h, uint16_t c, uint8_t a)
{
    if (!a) return;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            int X = x + i, Y = y + j;
            if (X < 0 || Y < 0 || X >= VOYAGE_FB_W / 2 || Y >= VOYAGE_FB_H / 2)
                continue;
            uint16_t *p = &fb[Y * 2 * VOYAGE_FB_W + X * 2];
            uint16_t cur = *p;
            *p = lerp565(cur, c, a);
            p[1] = *p;
            p[VOYAGE_FB_W] = *p;
            p[VOYAGE_FB_W + 1] = *p;
        }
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

static void draw_train(uint16_t *fb, int x, int y, uint8_t a)
{
    rect_blend(fb, x, y, 15, 6, TRAIN_BODY, a);
    rect_blend(fb, x + 2, y + 1, 3, 2, WINDOW, a);
    rect_blend(fb, x + 7, y + 1, 3, 2, WINDOW, a);
    rect_blend(fb, x + 11, y + 1, 3, 2, WINDOW, a);
    rect_blend(fb, x + 1, y + 6, 3, 2, 0x0000, a);
    rect_blend(fb, x + 6, y + 6, 3, 2, 0x0000, a);
    rect_blend(fb, x + 11, y + 6, 3, 2, 0x0000, a);
}

static void draw_plane(uint16_t *fb, int x, int y, uint8_t a)
{
    rect_blend(fb, x, y + 2, 13, 3, PLANE_BODY, a);
    rect_blend(fb, x + 4, y, 3, 7, PLANE_BODY, a);
    rect_blend(fb, x - 3, y + 4, 4, 2, PLANE_BODY, a);
    rect_blend(fb, x + 5, y + 2, 2, 2, WINDOW, a);
}

static void draw_rocket(uint16_t *fb, int x, int y, uint8_t a, uint32_t frame)
{
    rect_blend(fb, x + 3, y, 4, 11, ROCKET_BODY, a);
    rect_blend(fb, x + 4, y - 3, 2, 3, 0xf800, a);
    rect_blend(fb, x + 1, y + 8, 2, 4, 0xf800, a);
    rect_blend(fb, x + 7, y + 8, 2, 4, 0xf800, a);
    rect_blend(fb, x + 4, y + 2, 2, 3, WINDOW, a);
    if ((frame / 10) % 2)
        rect_blend(fb, x + 4, y + 11, 2, 4, FIRE, a);
}

static uint8_t star_x(uint8_t i) { return (uint8_t)((i * 67 + 13) % (VOYAGE_FB_W / 2)); }
static uint8_t star_y(uint8_t i) { return (uint8_t)((i * 41 + 29) % 70); }

void voyage_app_draw(const voyage_state *st, uint16_t *fb, uint32_t frame)
{
    uint8_t day = st->day_night;
    uint8_t night = (uint8_t)(100 - day);
    uint16_t top = lerp565(SKY_TOP_NIGHT, SKY_TOP_DAY, day);
    uint16_t bot = lerp565(SKY_BOT_NIGHT, SKY_BOT_DAY, day);
    uint16_t ground = lerp565(GROUND_NIGHT, GROUND_DAY, day);

    for (int y = 0; y < VOYAGE_FB_H; y++) {
        uint16_t c = lerp565(top, bot, (uint8_t)(y * 100 / VOYAGE_FB_H));
        uint32_t h = (uint32_t)y * 2654435761u;
        for (int x = 0; x < VOYAGE_FB_W; x++) {
            h = h * 1664525u + (uint32_t)x;
            uint16_t grain = (h >> 28) ? c : lerp565(c, 0x0000, 8);
            fb[y * VOYAGE_FB_W + x] = grain;
        }
    }

    if (day > 50)
        rect_px(fb, 85, 8, 5, 5, 0xffdf);
    else {
        rect_px(fb, 85, 8, 4, 4, 0xe79f);
        rect_px(fb, 88, 8, 3, 4, top);
    }

    uint8_t nstars = (uint8_t)(night * 40 / 100);
    for (uint8_t i = 0; i < nstars; i++)
        if ((i + frame / 30) % 3)
            px(fb, star_x(i), star_y(i), STAR);

    int scroll = (int)((uint32_t)frame * st->cutoff / 400) % (VOYAGE_FB_W / 2);
    int gy = 95;
    rect_px(fb, 0, gy, VOYAGE_FB_W / 2, VOYAGE_FB_H / 2 - gy, ground);
    for (int x = -scroll; x < VOYAGE_FB_W / 2; x += 20)
        rect_px(fb, x, gy - 7, 5, 7, 0x2820);
    for (int x = -scroll / 2; x < VOYAGE_FB_W / 2; x += 35)
        rect_blend(fb, x, 22 + (x % 15), 17, 5, 0xfdfe, night > 50 ? 25 : 50);

    int vx = 45;
    uint8_t h = st->height;
    int vy;
    if (h < 50) {
        uint8_t k = (uint8_t)(h * 2);
        vy = gy - 8 - (int)(k * 62 / 100);
        draw_train(fb, vx, vy, (uint8_t)(100 - k));
        draw_plane(fb, vx, vy, k);
    } else {
        uint8_t k = (uint8_t)((h - 50) * 2);
        vy = gy - 70 - (int)(k * 28 / 100);
        draw_plane(fb, vx, vy, (uint8_t)(100 - k));
        draw_rocket(fb, vx, vy, k, frame);
    }

    uint8_t glow = (uint8_t)(30 + night / 3);
    for (int i = 0; i < 6; i++) {
        int sx = vx + 4 + (int)((frame * 3 + i * 37) % 8) - 4;
        int sy = vy + 8 - (int)((frame / 4 + i * 5) % 12);
        px(fb, sx, sy, (i + frame) % 2 ? FIRE : FIRE_HI);
    }
    rect_blend(fb, vx - 6, vy + 6, 24, 6, FIRE, glow / 4);

    char buf[16];
    uint16_t t = st->tempo_bpm;
    buf[0] = (char)('0' + t / 100);
    buf[1] = (char)('0' + (t / 10) % 10);
    buf[2] = (char)('0' + t % 10);
    buf[3] = ' ';
    buf[4] = 'b'; buf[5] = 'p'; buf[6] = 'm'; buf[7] = 0;
    draw_text(fb, 2, 1, buf, 0xffff);
    draw_heart(fb, 34, 1, day > 50 ? 0xf800 : 0x841f);
    buf[0] = (char)('0' + day / 100);
    buf[1] = (char)('0' + (day / 10) % 10);
    buf[2] = (char)('0' + day % 10);
    buf[3] = 0;
    draw_text(fb, 41, 1, buf, 0xdef5);
}
