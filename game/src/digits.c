/* Positions beyond 8th, drawn from the digits of the player's own disc. (Comments below are in French.) */
#include "core.h"
#include "../build/chiffres.inc" /* contours des chiffres, tires du disque par outils/chiffres.py, jamais dans git */

/* Positions au-dela de 8 : le jeu n'a que 8 panneaux. Il garde le panneau 8, on change son image et ses teintes.
   Les chiffres sont des polygones, dessines une fois au chargement (face, relief, contour) ; un rang se compose par collage. */
int getStatus2Kart(int joueur);            JEU(getStatus2Kart, 0x8012460c)
void DCStoreRange(void *, u32);            JEU(DCStoreRange, 0x800e7098)
#define sPreRank ((int *)0x80389de0)       /* par joueur : dernier rang montre */
#define sRankAnm ((int *)0x80389df0)       /* par joueur : animation du changement, le panneau change a 6 */
#define LANGUE U32(0x803d4980, 0)          /* anglais, francais, allemand, italien, espagnol */

extern u8 rangVrai[8];
typedef struct { u8 tete[32], pixels[128 * 128]; } Texture; /* ResTIMG, IA4 */
static struct { Texture tex[4]; u8 neuf[128 * 128], cent[128 * 128], chiffre[10][64 * 112], suffixe[4][64 * 112]; } *m; /* dans le tas de la course */
static void *origine;                      /* image et teintes du panneau 8 du jeu */
static u32 teintesOrigine[4];              /* coins : haut gauche, haut droite, bas gauche, bas droite */
static const u32 nuance[4] = {0xe09cffff, 0x3a10ffff, 0x3408f0ff, 0xf0a0ffff}; /* une seule teinte des la 9e : le rose-violet du 8 vers le violet-bleu */

/* IA4 : blocs de 8 x 4 pixels */
static u8 *pix(u8 *t, int l, int x, int y) { return t + (y & ~3) * l + (x & ~7) * 4 + (y & 3) * 8 + (x & 7); }
static void fondre(u8 *d, int a, int i) { int r = 15 - a; *d = (a + (*d >> 4) * r / 15) << 4 | (i * a + (*d & 15) * r) / 15; }
static void coller(u8 *d, const u8 *s, int h, int x, int y) {
    for (int v = 0; v < h; v++) for (int u = 0; u < 64 && x + u < 128; u++) { u8 c = *pix((u8 *)s, 64, u, v); if (c >> 4) fondre(pix(d, 128, x + u, y + v), c >> 4, c & 15); }
}

/* Dessine un polygone dans la boite x, y, w, h (pixels) avec un relief de rx, ry et un contour de b. Travail en double finesse dans tex. */
enum { FACE = 16, SOMBRE = 1, CLAIR = 2, NOIR = 4 };
static void dessiner(u8 *t, int l, int haut, const u8 *g, f32 x, f32 y, f32 w, f32 h, f32 rx, f32 ry, f32 b) {
    static const f32 tour[] = {1, 0, .924f, .383f, .707f, .707f, .383f, .924f};
    u8 *B = (u8 *)m->tex; int W = 2 * l, H = 2 * haut, i, k, n, pas = 2 * (rx > ry ? rx : ry), recul[24], bord[24];
    f32 ex = 2 * w / 255, ey = 2 * h / 255; zero(B, 65536); x *= 2; y *= 2;
    for (int passe = 0; passe < 2; passe++) { /* 0 : aretes puis remplissage pair-impair ; 1 : teinte des aretes vues */
        const u8 *p = g + 1;
        for (int c = g[0]; c; c--, p += 2 * n) for (n = *p++, i = 0; i < n; i++) {
            const u8 *q = p + 2 * i, *r = p + 2 * ((i + 1) % n); f32 x0 = x + q[0] * ex, y0 = y + q[1] * ey, dx = (r[0] - q[0]) * ex, y1 = y + r[1] * ey, dy = y1 - y0;
            if (!passe) { int v = (int)(y0 + .5f), z = (int)(y1 + .5f); if (v > z) { k = v; v = z; z = k; } /* meme arrondi aux deux bouts : aucune ligne ne fuit */
                for (; v < z; v++) B[v * 256 + (int)(x0 + (v + .5f - y0) * dx / dy + .5f)] ^= FACE;
            } else if (dx * ry - dy * rx > 0) { /* normale vers l'exterieur : (-dy, dx) */
                u8 teinte = dx > 1.15f * (dy < 0 ? -dy : dy) ? SOMBRE : CLAIR; f32 e = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
                for (f32 s = 0; s < e; s += .5f) { u8 *o = B + (int)(y0 + dy * s / e) * 256 + (int)(x0 + dx * s / e); for (k = 0; k < 9; k++) { u8 *z = o + (k / 3 - 1) * 256 + k % 3 - 1; if (*z & FACE) *z = FACE | teinte; } }
            }
        }
        if (!passe) for (int v = 0; v < H; v++) { u8 f = 0; for (int u = 0; u < W; u++) B[v * 256 + u] = f ^= B[v * 256 + u]; }
    }
    for (i = 0; i < pas; i++) recul[i] = (int)(2 * ry * (i + 1) / pas + .5f) * 256 + (int)(2 * rx * (i + 1) / pas + .5f);
    for (i = 0; i < 24; i++) { /* 16 points a b, 8 a b / 2 */
        f32 d = i < 16 ? 2 * b : b, c = tour[2 * (i & 3)] * d, s = tour[2 * (i & 3) + 1] * d; int q = i >> 2 & 3;
        if (i >= 16) { c = tour[4 * (i & 1)] * d; s = tour[4 * (i & 1) + 1] * d; q = i >> 1 & 3; }
        f32 X = q == 0 ? c : q == 1 ? -s : q == 2 ? -c : s, Y = q == 0 ? s : q == 1 ? c : q == 2 ? -s : -c;
        bord[i] = (int)(Y + 64.5f) * 256 + (int)(X + 64.5f) - 64 * 257;
    }
    for (int v = 0; v < H; v++) for (int u = 0; u < W; u++) { /* on remonte vers la face : la premiere arete touchee donne la teinte */
        u8 *o = B + v * 256 + u; if (*o) continue;
        for (i = 0; i < pas; i++) if (o - recul[i] >= B && o[-recul[i]] & FACE) { *o = o[-recul[i]] & 3 ? o[-recul[i]] & 3 : CLAIR; break; }
    }
    for (int v = 0; v < H; v++) for (int u = 0; u < W; u++) {
        u8 *o = B + v * 256 + u; if (*o) continue;
        for (i = 0; i < 24; i++) { u32 z = o + bord[i] - B; if (z < 65536 && (z & 255) + 32 - u < 64 && B[z] & (FACE | 3)) { *o = NOIR; break; } }
    }
    for (int v = 0; v < haut; v++) for (int u = 0; u < l; u++) {
        u8 *o = B + v * 512 + u * 2; int a = 0, s = 0;
        for (k = 0; k < 4; k++) { u8 c = o[(k >> 1) * 256 + (k & 1)]; if (c) a++; s += c & FACE ? 15 : c == SOMBRE ? 5 : c == CLAIR ? 9 : 0; }
        if (a) fondre(pix(t, l, u, v), a * 15 / 4, s / a);
    }
}
static void suffixe(u8 *t, int l, int s, f32 e, f32 droite, f32 haut, f32 bas) { /* reduit de e, cale a droite, en bas (th) ou en haut (le ° italien) */
    const u8 *b = boites[s]; f32 w = b[2] * e, h = b[3] * e, x = droite - w;
    dessiner(t, l, l == 64 ? 112 : 128, glyphes + debut[10 + s], e == 1 && b[0] < x ? b[0] : x, b[1] + b[3] < 60 ? haut : bas - h, w, h, 7 * e, 7 * e, e < 1 ? 3.4f : 4.4f);
}
void preparerChiffres(void) { /* a chaque course a plus de 8, avant les paquets, dans le tas de la course */
    u32 t0 = tb(); int i, langue = LANGUE < 5 ? LANGUE : 0;
    char *p = nouveau(sizeof *m + 31); m = (void *)(p + (-(unsigned long)p & 31)); zero(m, sizeof *m);
    for (i = 0; i < 10; i++) dessiner(m->chiffre[i], 64, 112, glyphes + debut[i], 4, 5, i == 1 ? 38 : 44, 92, 6.5f, 8.5f, 3.8f);
    for (i = 0; i < 4; i++) if (!i || !langue) suffixe(m->suffixe[i], 64, i ? 4 + i : langue, .62f, 53, 6, 97);
    dessiner(m->neuf, 128, 128, glyphes + debut[9], 7, 11, 61, 94, 8.75f, 9.5f, 4.4f); suffixe(m->neuf, 128, langue, 1, 116, 12, 106);
    for (i = 0; i < 3; i++) dessiner(m->cent, 128, 128, glyphes + debut[i == 0], 4 + 28 * i, 13, i ? 28 : 25, 92, 5.5f, 8, 3.4f);
    suffixe(m->cent, 128, langue, .55f, 119, 14, 107);
    zero(m->tex, sizeof m->tex); OSReport("[12] chiffres : %d Ko, %d ms\n", sizeof *m >> 10, (tb() - t0) / 40500);
}
/* Les memes chiffres en relief pour l'ecran du nombre de karts (screen.c) : 40 ms piece, donc faits a la demande, et rendus au tas des que l'ecran se ferme. */
void rendre(void *);                       JEU(rendre, 0x800157a8)     /* operator delete */
static void *brut; static u16 prets; static u8 tetes[10][32];
void ouvrirChiffres(void) {
    prets = 0; brut = 0; OSReport("[12] page : %d Ko libres\n", placeLibre(G(0x803d4aa4)) >> 10); if (placeLibre(G(0x803d4aa4)) < 640 * 1024) return;   /* pas la place : screen.c garde les chiffres de Kart2DCommon */
    brut = nouveau(sizeof *m + 31); m = (void *)((char *)brut + (-(unsigned long)brut & 31));
}
void fermerChiffres(void) { if (brut) rendre(brut); brut = 0; }
int chiffrePret(int d) { return prets >> d & 1; }
void *chiffrePage(int d) {
    if (!brut) return 0;
    if (!chiffrePret(d)) {
        u8 *t = tetes[d], *px = m->chiffre[d]; zero(t, 32); zero(px, 64 * 112); t[0] = 2; t[1] = 2; U16(t, 2) = 64; U16(t, 4) = 112; t[0x14] = t[0x15] = 1; t[0x18] = 1; U32(t, 0x1c) = px - t;   /* ResTIMG : IA4, bords francs, lisse */
        const u8 *g = glyphes + debut[d]; static u8 droit[80];
        if (d == 1) { copier(droit, g, debut[2] - debut[1]); g = droit; for (int i = 2; i < 2 + 2 * droit[1]; i += 2) droit[i] = droit[i] + 27 + ((droit[i + 1] - 128) * 93 >> 8); }   /* le 1 du jeu penche : seul et en grand, on le lirait 7. On le redresse */
        dessiner(px, 64, 112, g, 4, 5, d == 1 ? 38 : 44, 92, 6.5f, 8.5f, 3.8f); DCStoreRange(px, 64 * 112); prets |= 1 << d;
    }
    return tetes[d];
}
static void *composer(int n, int j) {
    static u8 tour[2]; Texture *t = &m->tex[2 * (j & 1) + (tour[j & 1] ^= 1)]; int u = n % 10, d = n / 10; /* deux images par joueur : la carte graphique lit peut-etre l'autre */
    copier(t->tete, origine, 32); U32(t->tete, 0x1c) = 32;
    if (n < 10 || n > 99) copier(t->pixels, n < 10 ? m->neuf : m->cent, sizeof t->pixels);
    else { zero(t->pixels, sizeof t->pixels); coller(t->pixels, m->chiffre[d], 112, 2, 8); coller(t->pixels, m->chiffre[u], 112, 42, 8);
        coller(t->pixels, m->suffixe[!LANGUE && u >= 1 && u <= 3 && d != 1 ? u : 0], 112, 66, 8); } /* 21st, 22nd, 23rd en anglais */
    DCStoreRange(t, sizeof *t); return t;
}
static void poser(void *pic, int n, void *image) {
    u32 *teintes = &U32(pic, 0x150);
    ((void *(*)(void *, void *, u8))PTR(PTR(pic, 0), 0x110))(pic, image, 0); /* J2DPicture::changeTexture */
    copier(teintes, n > 8 ? nuance : teintesOrigine, 16);
}

//@bl! 0x8014adf4 crochetChiffres
void panneaux(void *r2d, int j) {
    static u8 vu[4]; int n = rangVrai[getStatus2Kart(j)]; void *image = origine; if (!actif) return; /* sans paquets, tout reste au jeu */
    if (n != vu[j]) { if (n > 8 || vu[j] > 8) sPreRank[j] = 0; vu[j] = n; } /* de 9 a 10 le jeu ne voit que 8 : on relance son animation */
    if (sRankAnm[j] != 6 || sPreRank[j] != (n > 8 ? 8 : n)) return;
    void *pic = PTR(r2d, 0x5b0 + 0x20 * j), *la = PTR(PTR(pic, 0x100), 0x20);
    if ((u8 *)la < (u8 *)m->tex || (u8 *)la >= m->neuf) { if (n <= 8) return; origine = la; copier(teintesOrigine, &U32(pic, 0x150), 16); } /* panneau intact */
    if (n > 8) image = composer(n, j);
    poser(pic, n, image);
    if (S16(PTR(gRCM, 0x38), 0x20) == 2) poser(PTR(r2d, 0x630 + 0x20 * j), n, image); /* a 2 joueurs, l'arrivee a son propre panneau */
}
__asm__(".section .text.bas,\"ax\"\n.globl crochetChiffres\ncrochetChiffres: stwu 1, -16(1)\n mflr 0\n stw 0, 20(1)\n mr 3, 28\n mr 4, 31\n bl panneaux\n lwz 0, 20(1)\n mtlr 0\n addi 1, 1, 16\n lwz 3, 0xb0(1)\n blr\n.text\n"); /* .text.bas : pose au milieu d'une fonction du jeu, doit rester a portee directe */

#ifdef ESSAI_RANG /* essai : le rang defile, decale d'un kart a l'autre */
int rangEssai(int kart) {
    static const u8 suite[] = {99, 56, 11, 12, 13, 8, 9, 10, 22, 100, 7, 21, 23, 8}; static u32 t; if (!kart) t++;
    if (!kart && t % 60 == 0) OSReport("[12] essai rang %d\n", suite[t / 60 % 14]);
    return suite[(t / 60 + 2 * kart) % 14];
}
#endif
