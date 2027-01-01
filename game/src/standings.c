/* Results page and cup points with every kart. */
/* End of race standings with ALL karts: a page of our own, shown before the game's results screen (fixed at 8 rows).
   We get in front of the call to Result2D::calc and to Result2D::draw: in the game, and in DDD's online code (//@ddd). */
#include "core.h"
#include "draw.h"

void calcResult(void *r2d, void *pad);           GAME(calcResult, 0x8013a6d0)
void drawResult(void *r2d);                        GAME(drawResult, 0x801399e0)
void setForceGoal(void *checker);
int getStatus2Kart(int player);
void drawImage(void *img, int mirrorX, int mirrorY, int turned, f32 x, f32 y, f32 l, f32 h); GAME(drawImage, 0x8002c97c) /* J2DPicture::draw: sets up the graphics chip and restores its state */
#define gRACE2D G(0x803d5580)
#define SECONDS(s) (50 * (s))

typedef struct { u32 timeOf; void *driver[2]; const char *name; u8 player; } Row;
#ifdef DDD
#define row ((Row *)0x9181c400)                    /* MEM2, between the trajectories (ending before 0x9181c020) and the heap of the added karts (0x91820000): MEM1 is full */
#else
static Row row[128];
#endif
static u8 order[128];
static int n, image;
u8 pageNo;                                               /* 0: not yet, 1: the race, 2: the cup, 3: passed. Reset to 0 by create() */

static void append(void *checker, char *info, int player) {
    if (!checker || n == 128) return;
    row[n].timeOf = U32(checker, 0x84); row[n].driver[0] = PTR(info, 8); row[n].driver[1] = PTR(info, 0x10); row[n].player = player; row[n].name = 0; n++;
}
static void rankAll(void) {
    n = 0;
    for (int i = 0; i < 8; i++) { char *k = (char *)PTR(rcmA, 0x38) + 0x30 + 0x18 * i; void *c = PTR(rcmA, 0x48 + 4 * i);
        int j = 0; for (int q = 0; q < S16(PTR(rcmA, 0x38), 0x20) && q < 4; q++) if (getStatus2Kart(q) == i) j = q + 1;
        append(c, k, j); }
#ifdef DDD
    if (ONLINE && n == 8) { /* the server's 8: names of the room, and official order (the time of a remote kart may be a few frames off) */
        for (int i = 0; i < 8; i++) { char *k = (char *)0x8080fbf8 + 0x98 + 16 * i;   /* OnlineInfo::m_karts: local, number of players, number, name */
            row[i].name = k + 3; row[i].player = U8(k, 0) ? 1 + (U8(k, 2) & 3) : k[3] == 'B' && k[4] == 'O' && k[5] < 'A' ? 0 : 2; }
        u32 t[8], *rank = &U32(0x803bad54, 0x2b8);     /* SequenceInfo::m_raceRankedKartIndices */
        for (int i = 0; i < 8; i++) { int k = i; for (; k && t[k - 1] > row[i].timeOf; k--) t[k] = t[k - 1]; t[k] = row[i].timeOf; }
        for (int i = 0; i < 8; i++) if (rank[i] < 8) row[rank[i]].timeOf = t[i];
    }
#endif
    EACH_PACK for (int i = 0; i < NB; i++) { void *c = PTR(rcmB, 0x48 + 4 * i); if (!U8(c, 0x29)) setForceGoal(c); /* not finished yet: the game estimates its time, as for its 8 */
        append(c, (char *)infoB + 0x30 + 0x18 * i, 0); }
    for (int i = 0; i < n; i++) { int k = i; for (; k && row[order[k - 1]].timeOf > row[i].timeOf; k--) order[k] = order[k - 1]; order[k] = i; } /* on a tie, the game's 8 first */
    for (int i = 0; i < n; i++) if (i < 3 || row[order[i]].player) OSReport("[12] classement %d/%d : %d ms, joueur %d\n", i + 1, n, row[order[i]].timeOf, row[order[i]].player);
}

/* Cup points, offline. The game only ranks its 8 karts: 5th out of 24, you got the 6 points of the 3rd. Here the place among ALL karts: 10, 8, 6, 4, 3, 2, 1, then nothing; the added karts score too (cast.c keeps them the same crew for the whole cup).
   SequenceInfo: +0x94 races finished, +0x298 points of the 8, +0x2d8 their order (the first 3 go on the podium), +0x328 + 0x1c*j time of player j, +0x32c + 0x1c*j his place. */
#define SEQ ((char *)0x803bad54)
void gamePoints(char *seq);                             GAME(gamePoints, 0x8013fd14)     /* SequenceInfo::setClrGPCourse */
void setKart(void *info, int i, u32 kart, u32 a, void *, u32 b, void *); GAME(setKart, 0x8018b794)   /* RaceInfo::setKart */
typedef struct { int n; u8 extra[120], order[128]; u32 duo[3][3]; } Cup;   /* n: karts of the cup, 0 if the game is enough; duo: kart and drivers of the first three */
#ifdef DDD
#define cup (*(Cup *)(row + 128))                /* kept from one race to the next */
_Static_assert(0x1c400 + 128 * sizeof(Row) + sizeof(Cup) <= 0x20000, "la coupe deborde sur le tas");
#else
static Cup cup;
#endif
static const u8 POINTS[] = {10, 8, 6, 4, 3, 2, 1};
#define GAIN(r) ((r) < 7 ? POINTS[r] : 0)
static u32 *pointsOf(int o) { return &U32(SEQ, 0x298 + 4 * o); }
static int total(int o) { return o < 8 ? (int)*pointsOf(o) : cup.extra[o - 8]; }
static int overallRank(int o) { int r = 0; while (cup.order[r] != o) r++; return r; }
//@bl 0x801260ac cupPoints
void cupPoints(char *seq) {
    u32 before[8]; int players = S16(PTR(gRCM, 0x38), 0x1e), key[2] = {0, 0}, position[8], freeOnes[8], q = 0;
    if (!active || ONLINE || U32(PTR(gRCM, 0x38), 8) != 2) { cup.n = 0; gamePoints(seq); return; }
    if (!U32(seq, 0x94)) clear(cup.extra, sizeof cup.extra);
    copy(before, pointsOf(0), 32); gamePoints(seq); rankAll(); cup.n = n;
    for (int r = 0; r < n; r++) { int o = order[r]; if (o < 8) *pointsOf(o) = before[o] + GAIN(r); else cup.extra[o - 8] += GAIN(r); }
    if (players == 2) { u32 a = U32(seq, 0x328), b = U32(seq, 0x344); if (a != b) key[a > b] = 1; }   /* like the game: on a tie, the fastest player */
    for (int i = 0; i < n; i++) { int k = i; for (; k; k--) { int o = cup.order[k - 1], d = total(o) - total(i); if (d > 0 || (!d && (i > 1 || o > 1 || key[o] >= key[i]))) break; cup.order[k] = o; } cup.order[k] = i; }   /* on a tie, the game's 8 first, the player at the head */
    /* The game's table has only 8 places: each of the 8 has its own if it is in the first 8; the others fill the gaps, a player never on the podium. */
    for (int r = 0; r < 8; r++) position[r] = cup.order[r] < 8 ? cup.order[r] : -1;
    for (int o = 7; o >= 0; o--) if (overallRank(o) > 7) freeOnes[q++] = o;   /* the players at the end */
    for (int r = 0, k = 0; r < 8; r++) if (position[r] < 0) position[r] = freeOnes[k++];
    for (int r = 0; r < 3; r++) if (position[r] < players && overallRank(position[r]) > 7) for (int k = 7; k > 2; k--) if (position[k] >= players) { int x = position[k]; position[k] = position[r]; position[r] = x; break; }
    for (int r = 0; r < 8; r++) { U32(seq, 0x2d8 + 4 * r) = position[r]; if (position[r] < players) U32(seq, 0x32c + 0x1c * position[r]) = r; }
    for (int r = 0; r < 3; r++) { int o = cup.order[r]; char *k = (char *)PTR(rcmA, 0x38) + 0x30 + 0x18 * o; if (o > 7) EACH_PACK if (o - 8 >= pq->first && o - 8 < pq->first + NB) k = (char *)infoB + 0x30 + 0x18 * (o - 8 - pq->first);
        cup.duo[r][0] = U32(PTR(k, 0), 0); cup.duo[r][1] = U16(PTR(k, 8), 0); cup.duo[r][2] = U16(PTR(k, 0x10), 0); }
    for (int r = 0; r < n; r++) if (r < 3 || cup.order[r] < players) OSReport("[12] coupe %d/%d : kart %d, %d points\n", r + 1, n, cup.order[r] + 1, total(cup.order[r]));
}
int gameRank(void *seq);                                GAME(gameRank, 0x801400fc)       /* SequenceInfo::getPlayerRankGP: 0 for first, decides whether the cup is won */
//@bl 0x8013629c cupRank
int cupRank(void *seq) { if (!cup.n) return gameRank(seq); int r = overallRank(0); if (S16(0x803bb27c, 0x1e) == 2 && overallRank(1) < r) r = overallRank(1); return r > 7 ? 7 : r; }
int gameWins(void *seq);                               GAME(gameWins, 0x80140038)      /* SequenceInfo::isGameClr: does a player have at least the points of the 3rd? */
//@bl 0x801272dc cupWins
int cupWins(void *seq) { if (!cup.n) return gameWins(seq); int p = total(0), t = total(cup.order[2]); if (S16(0x803bb27c, 0x1e) == 2 && total(1) > p) p = total(1); return p >= t; }
//@bl 0x801363ec podium
void podium(void *info, int i, u32 kart, u32 a, void *m, u32 b, void *m2) {   /* an added kart in the first three; the first keeps the parade float */
    if (cup.n && i < 3 && cup.order[i] > 7) { if (i) kart = cup.duo[i][0]; a = cup.duo[i][1]; b = cup.duo[i][2]; }
    OSReport("[12] podium %d : kart %d, %d + %d\n", i + 1, kart, a, b); setKart(info, i, kart, a, m, b, m2);
}

//@bl 0x80126a50 pageUpdate
//@bl 0x80126b24 pageUpdate
//@ddd 0x80311af0 pageUpdate
//@ddd 0x80311b38 pageUpdate
void pageUpdate(void *r2d, void *pad) {
    if (active && !pageNo) { rankAll(); pageNo = 1; image = 0; }
    if (active && pageNo < 3) { /* A to move on, otherwise 12 seconds */
        if (++image < 45 || (!(U32(pad, 0x1c) & 0x100) && image < SECONDS(12))) return;
        image = 0; if (pageNo == 1 && !ONLINE && cup.n) { pageNo = 2; return; }
        if (pageNo == 2) {   /* Result2D::s_state and its counter: we play the last frame of its two tables, which only know 8 karts, and land directly on the "next race" choice */
            U32(0x803d5570, 0) = 0; U32(r2d, 0x197c) = 0x168; calcResult(r2d, pad); U32(r2d, 0x197c) = 0xe6; calcResult(r2d, pad);
        }
        pageNo = 3;
    }
    calcResult(r2d, pad);
}

/* Drawing: we borrow the picture of minimap kart 7 (AI), already set up for tinted textures. */
static void *img; static void *(*change)(void *, void *, int);
void selectBrush(void *image) { img = image; change = (void *(*)(void *, void *, int))PTR(PTR(img, 0), 0x110); }
void tex(void *timg, f32 x, f32 y, f32 l, f32 h, u32 high, u32 low) {
    if (!timg) return;
    change(img, timg, 0); U32(img, 0x150) = U32(img, 0x154) = high; U32(img, 0x158) = U32(img, 0x15c) = low; drawImage(img, 0, 0, 0, x, y, l, h);
}
f32 digit(int c, f32 x, f32 y, f32 h, u32 high, u32 low) { tex(PTR(gCOMMON, 4 + 4 * c), x, y, h * .8f, h, high, low); return x + h * .62f; }
static f32 point(f32 x, f32 y, f32 h) { tex(asciiTexture(gCOMMON, '.'), x - h * .06f, y, h * .8f, h, -1, 0xffe890ff); return x + h * .4f; }
static f32 progress(char c, f32 h) { return h * (c == ' ' ? .36f : c == 'I' ? .47f : .69f); }
static void write(const char *s, f32 x, f32 y, f32 h, u32 high, u32 low) { for (; *s; s++) { if (*s != ' ') tex(asciiTexture(gCOMMON, *s), x, y, h * .86f, h, high, low); x += progress(*s, h); } }
static f32 count(int v, f32 right, f32 y, f32 h, u32 high, u32 low) { do { right -= h * .62f; digit(v % 10, right, y, h, high, low); v /= 10; } while (v); return right; }   /* aligned right; returns its left edge */
static void drawStandings(void *r2d) {
    void *ctx = PTR(r2d, 4); ((void (*)(void *))PTR(PTR(ctx, 0), 0x14))(ctx); /* J2DGrafContext::setPort */
    static const u32 background = 0x000000a8, strip[2] = {0xffffff14, 0xffffff28}, playerBackground[4] = {0xe0304cc0, 0x2c58e0c0, 0x28b040c0, 0xe0b020c0};
    static const u32 tint[4][2] = {{0xfff6a0ff, 0xf0a010ff}, {0xffffffff, 0xa8b4c8ff}, {0xffd0a0ff, 0xc06830ff}, {0xf0dcffff, 0x9080f0ff}};
    int columns = n <= 12 ? 1 : n <= 32 ? 2 : n <= 60 ? 3 : 5, rows = (n + columns - 1) / columns;
    int general = pageNo == 2; f32 top = general ? 58 : 28, step = (420 - top) / rows, l = 580.0f / columns, h; if (step > 32) step = 32; h = step * .86f;
    selectBrush(PTR(gRACE2D, 0x1130 + 4 * 7));
    void *before = PTR(PTR(img, 0x100), 0x20); u32 corners[4]; copy(corners, &U32(img, 0x150), 16);
    u8 visible = U8(img, 0xb0), alpha = U8(img, 0xb2); U8(img, 0xb0) = 1; U8(img, 0xb2) = 255;   /* the game erases the minimap at the finish */
    J2DFillBox(-160, -20, 960, 500, &background);            /* in 16/9, DDD shows from -101 to 710 */
    if (general) write(U32(0x803d4980, 0) == 1 ? "CLASSEMENT DE LA COUPE" : "CUP STANDINGS", 14, 26, 26, 0xffff00ff, -1);
    for (int pass = 0; pass < 2; pass++) for (int r = 0; r < n; r++) { /* strips, then pictures */
        int c = r / rows, v = r % rows, o = general ? cup.order[r] : order[r], j = row[o].player, g = image * 3 - v * 2 - c * 6; /* arriving from the right, row after row */
        if (g < 0) continue;
        f32 x = 14 + c * (l + 6) + (g < 20 ? (20 - g) * (20 - g) * 1.6f : 0), y = top + v * step, q; const u32 *t = tint[r < 3 ? r : 3];
        if (!pass) { J2DFillBox(x, y, l, step - 2, j ? &playerBackground[(j - 1) & 3] : &strip[v & 1]); continue; }
        q = x + 4; { int d = r + 1; f32 z = h * .9f; if (d > 99) q = digit(d / 100, q, y + 1, z, t[0], t[1]); else if (n > 99) q += z * .62f;
            if (d > 9) q = digit(d / 10 % 10, q, y + 1, z, t[0], t[1]); else q += z * .62f; q = digit(d % 10, q, y + 1, z, t[0], t[1]) + h * .35f; }
        for (int k = 0; k < 2; k++) { u32 id = row[o].driver[k] ? U16(row[o].driver[k], 0) - 1 : 99; if (id < 20) tex(PTR(gCOMMON, 0x98 + 4 * id), q, y, h, h, -1, -1); q += h * 1.05f; }
        if (row[o].name) for (int k = 0; k < 3; k++) { tex(asciiTexture(gCOMMON, row[o].name[k]), q, y + h * .14f, h * .6f, h * .72f, -1, j ? 0xffe890ff : 0xb0b8c8ff); q += h * .52f; }
        if (general) { f32 z = h * .8f, d = x + l - 6; if (columns < 4) { d -= z * 1.9f; write("PTS", d + z * .1f, y + h * .14f, z * .8f, 0xd0e4ffff, 0x90b0e0ff); } count(total(o), d, y + h * .1f, z, t[0], t[1]); continue; }
        if (cup.n && !ONLINE && r < 7) { f32 z = h * .72f, d = columns > 3 ? x + l - 4 : x + l - 8.6f * z * .62f - z * .5f; write("+", count(GAIN(r), d, y + h * .16f, z, 0xffff80ff, 0xffb020ff) - z * .66f, y + h * .16f, z, 0xffff80ff, 0xffb020ff); }
        if (columns > 3) continue;                    /* 5 columns: no more room for the times */
        { u32 ms = row[o].timeOf, s = ms / 1000, m = s / 60; f32 z = h * .72f, w = z * .62f, b = y + h * .16f;
            ms %= 1000; s %= 60; q = x + l - 8.6f * w; if (m > 99) m = 99;
            q = digit(m / 10, q, b, z, -1, 0xffe890ff); q = digit(m % 10, q, b, z, -1, 0xffe890ff);
            q = point(q, b, z);
            q = digit(s / 10, q, b, z, -1, 0xffe890ff); q = digit(s % 10, q, b, z, -1, 0xffe890ff);
            q = point(q, b, z);
            q = digit(ms / 100, q, b, z, -1, 0xffe890ff); q = digit(ms / 10 % 10, q, b, z, -1, 0xffe890ff); digit(ms % 10, q, b, z, -1, 0xffe890ff); }
    }
    change(img, before, 0); copy(&U32(img, 0x150), corners, 16); U8(img, 0xb0) = visible; U8(img, 0xb2) = alpha;
}

//@bl 0x80126638 pageDraw
//@ddd 0x80354fa8 pageDraw
void pageDraw(void *r2d) { if (active && (pageNo == 1 || pageNo == 2) && gRACE2D) drawStandings(r2d); else drawResult(r2d); }
