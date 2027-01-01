/* Positions beyond 8th, drawn from the digits of the player's own disc. */
#include "core.h"
#include "../build/digits.inc" /* digit outlines, taken from the disc by outils/chiffres.py, never in git */

/* Positions beyond 8: the game has only 8 panels. It keeps panel 8, we change its picture and tints.
   The digits are polygons, drawn once at load time (face, relief, outline); a rank is composed by pasting them together. */
int getStatus2Kart(int player);            GAME(getStatus2Kart, 0x8012460c)
void DCStoreRange(void *, u32);            GAME(DCStoreRange, 0x800e7098)
#define sPreRank ((int *)0x80389de0)       /* per player: last rank shown */
#define sRankAnm ((int *)0x80389df0)       /* per player: change animation, the panel changes at 6 */
#define LANGUAGE U32(0x803d4980, 0)          /* English, French, German, Italian, Spanish */

extern u8 trueRank[8];
typedef struct { u8 head[32], pixels[128 * 128]; } Texture; /* ResTIMG, IA4 */
static struct { Texture tex[4]; u8 fresh[128 * 128], hundredths[128 * 128], digit[10][64 * 112], suffix[4][64 * 112]; } *m; /* in the race heap */
static void *originalImage;                      /* picture and tints of the game's panel 8 */
static u32 originalTints[4];              /* corners: top left, top right, bottom left, bottom right */
static const u32 shade[4] = {0xe09cffff, 0x3a10ffff, 0x3408f0ff, 0xf0a0ffff}; /* a single tint from 9th on: the pink-purple of the 8 towards purple-blue */

/* IA4: blocks of 8 x 4 pixels */
static u8 *pix(u8 *t, int l, int x, int y) { return t + (y & ~3) * l + (x & ~7) * 4 + (y & 3) * 8 + (x & 7); }
static void blend(u8 *d, int a, int i) { int r = 15 - a; *d = (a + (*d >> 4) * r / 15) << 4 | (i * a + (*d & 15) * r) / 15; }
static void paste(u8 *d, const u8 *s, int h, int x, int y) {
    for (int v = 0; v < h; v++) for (int u = 0; u < 64 && x + u < 128; u++) { u8 c = *pix((u8 *)s, 64, u, v); if (c >> 4) blend(pix(d, 128, x + u, y + v), c >> 4, c & 15); }
}

/* Draws a polygon in the box x, y, w, h (pixels) with a relief of rx, ry and an outline of b. Works at double resolution in tex. */
enum { FACE = 16, DARK = 1, LIGHT = 2, BLACK = 4 };
static void draw(u8 *t, int l, int high, const u8 *g, f32 x, f32 y, f32 w, f32 h, f32 rx, f32 ry, f32 b) {
    static const f32 lap[] = {1, 0, .924f, .383f, .707f, .707f, .383f, .924f};
    u8 *B = (u8 *)m->tex; int W = 2 * l, H = 2 * high, i, k, n, step = 2 * (rx > ry ? rx : ry), back[24], edge[24];
    f32 ex = 2 * w / 255, ey = 2 * h / 255; clear(B, 65536); x *= 2; y *= 2;
    for (int pass = 0; pass < 2; pass++) { /* 0: edges then even-odd fill; 1: tint of the visible edges */
        const u8 *p = g + 1;
        for (int c = g[0]; c; c--, p += 2 * n) for (n = *p++, i = 0; i < n; i++) {
            const u8 *q = p + 2 * i, *r = p + 2 * ((i + 1) % n); f32 x0 = x + q[0] * ex, y0 = y + q[1] * ey, dx = (r[0] - q[0]) * ex, y1 = y + r[1] * ey, dy = y1 - y0;
            if (!pass) { int v = (int)(y0 + .5f), z = (int)(y1 + .5f); if (v > z) { k = v; v = z; z = k; } /* same rounding at both ends: no line leaks */
                for (; v < z; v++) B[v * 256 + (int)(x0 + (v + .5f - y0) * dx / dy + .5f)] ^= FACE;
            } else if (dx * ry - dy * rx > 0) { /* outward normal: (-dy, dx) */
                u8 tint = dx > 1.15f * (dy < 0 ? -dy : dy) ? DARK : LIGHT; f32 e = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
                for (f32 s = 0; s < e; s += .5f) { u8 *o = B + (int)(y0 + dy * s / e) * 256 + (int)(x0 + dx * s / e); for (k = 0; k < 9; k++) { u8 *z = o + (k / 3 - 1) * 256 + k % 3 - 1; if (*z & FACE) *z = FACE | tint; } }
            }
        }
        if (!pass) for (int v = 0; v < H; v++) { u8 f = 0; for (int u = 0; u < W; u++) B[v * 256 + u] = f ^= B[v * 256 + u]; }
    }
    for (i = 0; i < step; i++) back[i] = (int)(2 * ry * (i + 1) / step + .5f) * 256 + (int)(2 * rx * (i + 1) / step + .5f);
    for (i = 0; i < 24; i++) { /* 16 points a b, 8 a b / 2 */
        f32 d = i < 16 ? 2 * b : b, c = lap[2 * (i & 3)] * d, s = lap[2 * (i & 3) + 1] * d; int q = i >> 2 & 3;
        if (i >= 16) { c = lap[4 * (i & 1)] * d; s = lap[4 * (i & 1) + 1] * d; q = i >> 1 & 3; }
        f32 X = q == 0 ? c : q == 1 ? -s : q == 2 ? -c : s, Y = q == 0 ? s : q == 1 ? c : q == 2 ? -s : -c;
        edge[i] = (int)(Y + 64.5f) * 256 + (int)(X + 64.5f) - 64 * 257;
    }
    for (int v = 0; v < H; v++) for (int u = 0; u < W; u++) { /* we go back up towards the face: the first edge hit gives the tint */
        u8 *o = B + v * 256 + u; if (*o) continue;
        for (i = 0; i < step; i++) if (o - back[i] >= B && o[-back[i]] & FACE) { *o = o[-back[i]] & 3 ? o[-back[i]] & 3 : LIGHT; break; }
    }
    for (int v = 0; v < H; v++) for (int u = 0; u < W; u++) {
        u8 *o = B + v * 256 + u; if (*o) continue;
        for (i = 0; i < 24; i++) { u32 z = o + edge[i] - B; if (z < 65536 && (z & 255) + 32 - u < 64 && B[z] & (FACE | 3)) { *o = BLACK; break; } }
    }
    for (int v = 0; v < high; v++) for (int u = 0; u < l; u++) {
        u8 *o = B + v * 512 + u * 2; int a = 0, s = 0;
        for (k = 0; k < 4; k++) { u8 c = o[(k >> 1) * 256 + (k & 1)]; if (c) a++; s += c & FACE ? 15 : c == DARK ? 5 : c == LIGHT ? 9 : 0; }
        if (a) blend(pix(t, l, u, v), a * 15 / 4, s / a);
    }
}
static void suffix(u8 *t, int l, int s, f32 e, f32 right, f32 high, f32 low) { /* reduced by e, aligned right, at the bottom (th) or at the top (the Italian °) */
    const u8 *b = boxes[s]; f32 w = b[2] * e, h = b[3] * e, x = right - w;
    draw(t, l, l == 64 ? 112 : 128, glyphs + start[10 + s], e == 1 && b[0] < x ? b[0] : x, b[1] + b[3] < 60 ? high : low - h, w, h, 7 * e, 7 * e, e < 1 ? 3.4f : 4.4f);
}
void prepareDigits(void) { /* on each race with more than 8, before the packs, in the race heap */
    u32 t0 = tb(); int i, language = LANGUAGE < 5 ? LANGUAGE : 0;
    char *p = allocate(sizeof *m + 31); m = (void *)(p + (-(unsigned long)p & 31)); clear(m, sizeof *m);
    for (i = 0; i < 10; i++) draw(m->digit[i], 64, 112, glyphs + start[i], 4, 5, i == 1 ? 38 : 44, 92, 6.5f, 8.5f, 3.8f);
    for (i = 0; i < 4; i++) if (!i || !language) suffix(m->suffix[i], 64, i ? 4 + i : language, .62f, 53, 6, 97);
    draw(m->fresh, 128, 128, glyphs + start[9], 7, 11, 61, 94, 8.75f, 9.5f, 4.4f); suffix(m->fresh, 128, language, 1, 116, 12, 106);
    for (i = 0; i < 3; i++) draw(m->hundredths, 128, 128, glyphs + start[i == 0], 4 + 28 * i, 13, i ? 28 : 25, 92, 5.5f, 8, 3.4f);
    suffix(m->hundredths, 128, language, .55f, 119, 14, 107);
    clear(m->tex, sizeof m->tex); OSReport("[12] chiffres : %d Ko, %d ms\n", sizeof *m >> 10, (tb() - t0) / 40500);
}
/* The same relief digits for the kart count screen (screen.c): 40 ms each, so made on demand, and given back to the heap as soon as the screen closes. */
void giveBack(void *);                       GAME(giveBack, 0x800157a8)     /* operator delete */
static void *raw; static u16 ready; static u8 heads[10][32];
void openDigits(void) {
    ready = 0; raw = 0; OSReport("[12] page : %d Ko libres\n", freeSpace(G(0x803d4aa4)) >> 10); if (freeSpace(G(0x803d4aa4)) < 640 * 1024) return;   /* no room: screen.c keeps the Kart2DCommon digits */
    raw = allocate(sizeof *m + 31); m = (void *)((char *)raw + (-(unsigned long)raw & 31));
}
void closeDigits(void) { if (raw) giveBack(raw); raw = 0; }
int digitReady(int d) { return ready >> d & 1; }
void *screenDigit(int d) {
    if (!raw) return 0;
    if (!digitReady(d)) {
        u8 *t = heads[d], *px = m->digit[d]; clear(t, 32); clear(px, 64 * 112); t[0] = 2; t[1] = 2; U16(t, 2) = 64; U16(t, 4) = 112; t[0x14] = t[0x15] = 1; t[0x18] = 1; U32(t, 0x1c) = px - t;   /* ResTIMG: IA4, hard edges, smoothed */
        const u8 *g = glyphs + start[d]; static u8 straight[80];
        if (d == 1) { copy(straight, g, start[2] - start[1]); g = straight; for (int i = 2; i < 2 + 2 * straight[1]; i += 2) straight[i] = straight[i] + 27 + ((straight[i + 1] - 128) * 93 >> 8); }   /* the game's 1 leans: alone and large, it would read as 7. We straighten it */
        draw(px, 64, 112, g, 4, 5, d == 1 ? 38 : 44, 92, 6.5f, 8.5f, 3.8f); DCStoreRange(px, 64 * 112); ready |= 1 << d;
    }
    return heads[d];
}
static void *compose(int n, int j) {
    static u8 lap[2]; Texture *t = &m->tex[2 * (j & 1) + (lap[j & 1] ^= 1)]; int u = n % 10, d = n / 10; /* two pictures per player: the graphics chip may be reading the other one */
    copy(t->head, originalImage, 32); U32(t->head, 0x1c) = 32;
    if (n < 10 || n > 99) copy(t->pixels, n < 10 ? m->fresh : m->hundredths, sizeof t->pixels);
    else { clear(t->pixels, sizeof t->pixels); paste(t->pixels, m->digit[d], 112, 2, 8); paste(t->pixels, m->digit[u], 112, 42, 8);
        paste(t->pixels, m->suffix[!LANGUAGE && u >= 1 && u <= 3 && d != 1 ? u : 0], 112, 66, 8); } /* 21st, 22nd, 23rd in English */
    DCStoreRange(t, sizeof *t); return t;
}
static void put(void *pic, int n, void *image) {
    u32 *tints = &U32(pic, 0x150);
    ((void *(*)(void *, void *, u8))PTR(PTR(pic, 0), 0x110))(pic, image, 0); /* J2DPicture::changeTexture */
    copy(tints, n > 8 ? shade : originalTints, 16);
}

//@bl! 0x8014adf4 hookDigits
void panels(void *r2d, int j) {
    static u8 seen[4]; int n = trueRank[getStatus2Kart(j)]; void *image = originalImage; if (!active) return; /* without packs, everything is left to the game */
    if (n != seen[j]) { if (n > 8 || seen[j] > 8) sPreRank[j] = 0; seen[j] = n; } /* from 9 to 10 the game only sees 8: we restart its animation */
    if (sRankAnm[j] != 6 || sPreRank[j] != (n > 8 ? 8 : n)) return;
    void *pic = PTR(r2d, 0x5b0 + 0x20 * j), *la = PTR(PTR(pic, 0x100), 0x20);
    if ((u8 *)la < (u8 *)m->tex || (u8 *)la >= m->fresh) { if (n <= 8) return; originalImage = la; copy(originalTints, &U32(pic, 0x150), 16); } /* panel untouched */
    if (n > 8) image = compose(n, j);
    put(pic, n, image);
    if (S16(PTR(gRCM, 0x38), 0x20) == 2) put(PTR(r2d, 0x630 + 0x20 * j), n, image); /* with 2 players, the finish has its own panel */
}
__asm__(".section .text.low,\"ax\"\n.globl hookDigits\nhookDigits: stwu 1, -16(1)\n mflr 0\n stw 0, 20(1)\n mr 3, 28\n mr 4, 31\n bl panels\n lwz 0, 20(1)\n mtlr 0\n addi 1, 1, 16\n lwz 3, 0xb0(1)\n blr\n.text\n"); /* .text.bas: placed in the middle of a game function, must stay within direct reach */

#ifdef TEST_RANK /* test: the rank scrolls, offset from one kart to the next */
int testRank(int kart) {
    static const u8 restOf[] = {99, 56, 11, 12, 13, 8, 9, 10, 22, 100, 7, 21, 23, 8}; static u32 t; if (!kart) t++;
    if (!kart && t % 60 == 0) OSReport("[12] essai rang %d\n", restOf[t / 60 % 14]);
    return restOf[(t / 60 + 2 * kart) % 14];
}
#endif
