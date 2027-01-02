#!/usr/bin/env python3
"""Generate src/voyage/fm1/sprites.h : RGB565 pixel-art sprites for Voyage FM-1."""
import os

TRANSPARENT = 0xF81F
OUT = os.path.join(os.path.dirname(__file__), "..", "src", "voyage", "fm1", "sprites.h")

PALETTE_HEX = ["#ddcf99", "#cca87b", "#b97a60", "#9c524e", "#774251", "#4b3d44",
               "#4e5463", "#5b7d73", "#8e9f7d", "#645355", "#8c7c79", "#a99c8d",
               "#7d7b62", "#aaa25d", "#846d59", "#a88a5e"]
PALETTE = [tuple(int(h[i:i + 2], 16) for i in (1, 3, 5)) for h in PALETTE_HEX]
PALETTE_565 = [((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3) for (r, g, b) in PALETTE]


def rgb(r, g, b):
    d = [(r - pr) ** 2 + (g - pg) ** 2 + (b - pb) ** 2 for (pr, pg, pb) in PALETTE]
    return PALETTE_565[d.index(min(d))]


K = rgb(10, 10, 14)


class C:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.p = [[TRANSPARENT] * w for _ in range(h)]

    def px(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.p[y][x] = c

    def rect(self, x, y, w, h, c):
        for j in range(h):
            for i in range(w):
                self.px(x + i, y + j, c)

    def disc(self, cx, cy, r, c):
        for y in range(-r, r + 1):
            for x in range(-r, r + 1):
                if x * x + y * y <= r * r:
                    self.px(cx + x, cy + y, c)

    def ring(self, cx, cy, r, c):
        for y in range(-r, r + 1):
            for x in range(-r, r + 1):
                d = x * x + y * y
                if (r - 1) * (r - 1) < d <= r * r:
                    self.px(cx + x, cy + y, c)

    def line(self, x0, y0, x1, y1, c):
        dx, dy = abs(x1 - x0), -abs(y1 - y0)
        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1
        err = dx + dy
        while True:
            self.px(x0, y0, c)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                x0 += sx
            if e2 <= dx:
                err += dx
                y0 += sy

    def dither(self, x, y, w, h, c1, c2):
        for j in range(h):
            for i in range(w):
                self.px(x + i, y + j, c1 if (i + j) % 2 == 0 else c2)

    def tri(self, x0, y0, x1, y1, x2, y2, c):
        minx, maxx = min(x0, x1, x2), max(x0, x1, x2)
        miny, maxy = min(y0, y1, y2), max(y0, y1, y2)
        for y in range(miny, maxy + 1):
            for x in range(minx, maxx + 1):
                d = ((y1 - y2) * (x - x2) + (x2 - x1) * (y - y2))
                e = ((y2 - y0) * (x - x2) + (x0 - x2) * (y - y2))
                f = ((y0 - y1) * (x - x2) + (x1 - x2) * (y - y2))
                if (d >= 0 and e >= 0 and f >= 0) or (d <= 0 and e <= 0 and f <= 0):
                    self.px(x, y, c)


GREEN = rgb(62, 160, 70)
GREEN_D = rgb(34, 100, 44)
GREEN_L = rgb(120, 210, 120)
RED = rgb(230, 40, 30)
RED_D = rgb(150, 20, 20)
CREAM = rgb(255, 240, 200)
LIT = rgb(255, 220, 90)
STEEL = rgb(120, 130, 140)
STEEL_D = rgb(70, 75, 85)
SMOKE = rgb(150, 155, 165)
BLUE = rgb(60, 120, 220)
BLUE_D = rgb(30, 70, 150)
CYAN = rgb(140, 220, 255)
GRAY = rgb(190, 195, 205)
GRAY_D = rgb(110, 115, 125)
ORANGE = rgb(255, 150, 40)
YELLOW = rgb(255, 230, 60)
BROWN = rgb(110, 70, 40)
LEAF = rgb(60, 140, 60)
LEAF_D = rgb(35, 95, 40)
WALL = rgb(235, 220, 190)
ROOF = rgb(190, 70, 50)


def wheel(c, cx, cy, r, tire=K, rim=RED, hub=CREAM):
    c.disc(cx, cy, r, tire)
    c.disc(cx, cy, r - 3, rim)
    for a in range(4):
        c.line(cx - r + 4, cy, cx + r - 4, cy, RED_D)
        c.line(cx, cy - r + 4, cx, cy + r - 4, RED_D)
    c.disc(cx, cy, max(2, r // 3), hub)
    c.disc(cx, cy, 2, K)


def sprite_loco():
    c = C(150, 88)
    c.rect(6, 66, 132, 6, K)
    c.rect(8, 67, 128, 4, STEEL_D)
    wheel(c, 22, 72, 8)
    wheel(c, 40, 72, 8)
    wheel(c, 58, 70, 12)
    wheel(c, 82, 70, 14)
    wheel(c, 108, 70, 14)
    wheel(c, 132, 74, 7)
    c.rect(8, 42, 34, 26, K)
    c.rect(10, 44, 30, 22, GREEN_D)
    c.rect(12, 36, 26, 9, K)
    for i in range(5):
        c.px(14 + i * 2, 38 + (i % 2), K)
    c.rect(44, 20, 34, 48, K)
    c.rect(46, 22, 30, 44, GREEN)
    c.dither(46, 50, 30, 16, GREEN, GREEN_D)
    c.rect(44, 14, 38, 8, K)
    c.rect(46, 16, 34, 5, GREEN_D)
    c.rect(50, 28, 22, 16, K)
    c.rect(52, 30, 18, 12, LIT)
    c.line(61, 30, 61, 42, K)
    c.line(52, 36, 70, 36, K)
    c.rect(54, 46, 14, 10, K)
    c.rect(56, 48, 10, 6, CREAM)
    c.line(56, 51, 66, 51, K)
    c.rect(80, 30, 48, 2, GREEN_L)
    for hx in range(84, 126, 8):
        c.rect(hx, 30, 2, 4, GREEN_L)
    c.rect(78, 34, 52, 34, K)
    c.rect(80, 36, 48, 30, GREEN)
    c.rect(80, 36, 48, 6, GREEN_L)
    c.dither(80, 52, 48, 14, GREEN, GREEN_D)
    for bx in (92, 106, 120):
        c.rect(bx, 36, 4, 30, GREEN_D)
    for rx in range(84, 126, 6):
        c.px(rx, 39, GREEN_D)
        c.px(rx + 1, 39, GREEN_D)
    c.rect(80, 62, 48, 3, K)
    c.rect(82, 64, 44, 1, GREEN_D)
    c.rect(128, 32, 14, 36, K)
    c.rect(130, 34, 10, 32, STEEL_D)
    c.disc(135, 50, 5, STEEL)
    c.rect(132, 14, 10, 20, K)
    c.rect(134, 16, 6, 16, STEEL_D)
    c.rect(128, 10, 18, 7, K)
    c.rect(130, 12, 14, 3, STEEL)
    c.disc(102, 30, 8, K)
    c.disc(102, 30, 6, rgb(255, 200, 80))
    c.disc(88, 34, 5, K)
    c.disc(88, 34, 3, rgb(255, 200, 80))
    c.tri(142, 62, 148, 76, 142, 76, K)
    c.tri(144, 64, 147, 74, 144, 74, RED_D)
    c.rect(56, 66, 54, 5, GRAY)
    c.disc(58, 68, 2, CREAM)
    c.disc(108, 68, 2, CREAM)
    c.rect(133, 26, 8, 6, K)
    c.disc(137, 29, 3, LIT)
    return c


def sprite_plane():
    c = C(150, 84)
    c.rect(14, 30, 108, 24, K)
    c.rect(16, 32, 104, 20, BLUE)
    c.rect(16, 32, 104, 6, rgb(120, 170, 250))
    c.dither(16, 44, 104, 8, BLUE, BLUE_D)
    for px_ in range(24, 116, 12):
        c.line(px_, 34, px_, 50, BLUE_D)
    c.rect(118, 28, 18, 28, K)
    c.rect(120, 30, 14, 24, RED)
    c.disc(127, 42, 5, RED_D)
    c.rect(58, 20, 30, 14, K)
    c.rect(60, 22, 26, 10, CYAN)
    c.line(73, 22, 73, 32, K)
    c.rect(48, 6, 60, 8, K)
    c.rect(50, 8, 56, 4, BLUE_D)
    c.rect(44, 54, 66, 9, K)
    c.rect(46, 56, 62, 5, BLUE_D)
    for sx in (56, 96):
        c.line(sx, 14, sx, 32, K)
        c.line(sx, 54, sx, 62, K)
    c.rect(8, 18, 16, 30, K)
    c.rect(10, 20, 12, 26, BLUE)
    c.rect(4, 42, 24, 7, K)
    c.rect(6, 44, 20, 3, BLUE_D)
    c.rect(60, 62, 6, 12, K)
    c.rect(96, 62, 6, 12, K)
    wheel(c, 63, 76, 6)
    wheel(c, 99, 76, 6)
    return c


def sprite_ship():
    c = C(140, 72)
    for (x0, y0, x1, y1) in [(30, 36, 6, 10), (30, 36, 6, 62), (96, 36, 120, 10), (96, 36, 120, 62)]:
        c.line(x0, y0, x1, y1, K)
        c.line(x0 + 2, y0, x1 + 2, y1, GRAY_D)
    c.rect(8, 12, 8, 10, K)
    c.rect(8, 50, 8, 10, K)
    c.rect(122, 12, 8, 10, K)
    c.rect(122, 50, 8, 10, K)
    c.rect(34, 28, 66, 18, K)
    c.rect(36, 30, 62, 14, GRAY)
    c.rect(36, 30, 62, 4, rgb(230, 235, 245))
    c.dither(36, 38, 62, 6, GRAY, GRAY_D)
    for px_ in range(44, 96, 13):
        c.line(px_, 32, px_, 42, GRAY_D)
    c.rect(100, 24, 26, 26, K)
    c.rect(102, 26, 22, 22, RED)
    c.tri(124, 30, 138, 37, 124, 44, RED_D)
    c.rect(48, 18, 22, 12, K)
    c.rect(50, 20, 18, 8, CYAN)
    return c


def sprite_ship_glow():
    c = C(140, 72)
    sprite_ship_into(c)
    c.rect(28, 30, 8, 12, K)
    c.rect(30, 32, 4, 8, ORANGE)
    c.rect(28, 30, 8, 12, K)
    c.rect(30, 32, 4, 8, YELLOW)
    return c


def sprite_ship_into(c):
    src = sprite_ship()
    for y in range(src.h):
        for x in range(src.w):
            if src.p[y][x] != TRANSPARENT:
                c.px(x, y, src.p[y][x])


def sprite_house(lit):
    c = C(64, 60)
    c.rect(6, 24, 52, 34, K)
    c.rect(8, 26, 48, 30, WALL)
    for y in range(0, 7):
        w = 56 - y * 8
        c.rect(4 + y * 4, 24 - y * 3, w, 3, K)
        c.rect(6 + y * 4, 24 - y * 3, w - 4, 2, ROOF)
    c.rect(8, 0, 6, 8, K)
    c.rect(9, 1, 4, 6, ROOF)
    win = LIT if lit else rgb(40, 60, 100)
    c.rect(14, 34, 12, 12, K)
    c.rect(16, 36, 8, 8, win)
    c.rect(38, 34, 12, 12, K)
    c.rect(40, 36, 8, 8, win)
    c.rect(27, 40, 11, 16, K)
    c.rect(29, 42, 7, 14, BROWN)
    c.disc(34, 50, 1, K)
    return c


def sprite_tree():
    c = C(44, 48)
    c.rect(19, 26, 7, 20, K)
    c.rect(20, 28, 5, 16, BROWN)
    c.disc(22, 16, 14, K)
    c.disc(22, 16, 12, LEAF)
    c.disc(12, 26, 8, K)
    c.disc(12, 26, 6, LEAF_D)
    c.disc(32, 26, 8, K)
    c.disc(32, 26, 6, LEAF)
    c.disc(18, 12, 5, GREEN_L)
    return c


def sprite_cloud():
    c = C(96, 44)
    for (x, y, r) in [(24, 26, 12), (46, 18, 15), (70, 24, 13), (48, 30, 16)]:
        c.disc(x, y, r, K)
        c.disc(x, y, r - 2, rgb(255, 255, 255))
    c.rect(14, 30, 68, 10, K)
    c.rect(16, 31, 64, 8, rgb(255, 255, 255))
    c.rect(20, 38, 56, 3, rgb(200, 210, 230))
    return c


def sprite_sun():
    c = C(56, 56)
    for i in range(12):
        import math
        a = i * math.pi / 6
        x0 = int(28 + 22 * math.cos(a))
        y0 = int(28 + 22 * math.sin(a))
        c.line(x0, y0, x0 + int(6 * math.cos(a)), y0 + int(6 * math.sin(a)), YELLOW)
    c.disc(28, 28, 18, K)
    c.disc(28, 28, 16, YELLOW)
    c.disc(22, 22, 6, rgb(255, 245, 180))
    return c


def sprite_moon():
    c = C(44, 44)
    c.disc(22, 22, 18, K)
    c.disc(22, 22, 16, rgb(230, 225, 245))
    c.disc(28, 17, 12, TRANSPARENT)
    c.disc(16, 28, 3, rgb(190, 185, 210))
    c.disc(14, 18, 2, rgb(190, 185, 210))
    return c


def sprite_pole():
    c = C(20, 70)
    c.rect(8, 8, 5, 60, K)
    c.rect(9, 10, 3, 56, BROWN)
    c.rect(2, 12, 17, 4, K)
    c.rect(3, 13, 15, 2, BROWN)
    c.rect(4, 20, 13, 3, K)
    c.rect(5, 21, 11, 1, BROWN)
    return c


def sprite_smoke(i):
    c = C(24, 24)
    c.disc(12, 12, 6 + i * 2, K)
    c.disc(12, 12, 4 + i * 2, SMOKE)
    return c


SPRITES = {
    "loco": sprite_loco(),
    "plane": sprite_plane(),
    "ship": sprite_ship(),
    "ship_glow": sprite_ship_glow(),
    "house": sprite_house(False),
    "house_night": sprite_house(True),
    "tree": sprite_tree(),
    "cloud": sprite_cloud(),
    "sun": sprite_sun(),
    "moon": sprite_moon(),
    "pole": sprite_pole(),
    "smoke0": sprite_smoke(0),
    "smoke1": sprite_smoke(1),
    "smoke2": sprite_smoke(2),
}


def main():
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w") as f:
        f.write("/* Generated by tools/gen_sprites.py. Do not edit by hand. */\n")
        f.write("#ifndef VOYAGE_SPRITES_H\n#define VOYAGE_SPRITES_H\n#include <stdint.h>\n")
        f.write("#define VOYAGE_SPRITE_KEY 0xF81F\n\n")
        for name, c in SPRITES.items():
            f.write(f"#define SPR_{name.upper()}_W {c.w}\n#define SPR_{name.upper()}_H {c.h}\n")
            f.write(f"static const uint16_t spr_{name}[{c.w * c.h}] = {{\n")
            flat = [c.p[y][x] for y in range(c.h) for x in range(c.w)]
            for i in range(0, len(flat), 12):
                f.write("  " + ",".join(f"0x{v:04x}" for v in flat[i:i + 12]) + ",\n")
            f.write("};\n\n")
        f.write("#endif\n")
    print(f"wrote {OUT} ({len(SPRITES)} sprites)")


if __name__ == "__main__":
    main()
