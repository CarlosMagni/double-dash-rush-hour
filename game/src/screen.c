/* The "how many karts" screen, drawn with the pictures of the player's disc. */
/* "How many karts?" screen, before the cup choice (and the course choice online): stick left/right, A confirms, B goes back. In DDD, up/down: the difficulty.
   It hides the whole scene; while it is open, the scene receives no button.
   Everything seen on it belongs to the game: its animated background and banner, pictures from race2d.arc, always in memory, and the panel
   from courseselect.arc, which DDD also loads for the course screen (SceneFactory::loadData, MapSelect). */
#include "core.h"
#include "draw.h"

void setPort(void *port);                              GAME(setPort, 0x800270a0)     /* J2DOrthoGraph::setPort */
void drawScreen2D(void *, f32 x, f32 y, void *port);  GAME(drawScreen2D, 0x80030f4c)  /* J2DScreen::draw */
void *image2d(const char *name, void *archive);         GAME(image2d, 0x80014594)     /* JKRFileLoader::getGlbResource: searches all open archives */
void menuSound(void *, u32);                             GAME(menuSound, 0x80115ea4)
void *ctImage(void *);                                 GAME(ctImage, 0x8002aa38)     /* J2DPicture::J2DPicture */
#define PAD(i) (((char **)0x8035c638)[i])          /* gpaGamePad: +0x18 held buttons, +0x1c pressed buttons */
#define LEFT 0x01010001                              /* stick, C stick, D-pad */
#define RIGHT 0x02020002
#define DOWN 0x04040004
#define UP 0x08080008
#define SOUND(n) menuSound(G(0x803d5498), 0x20000 + (n))

int opened;                                           /* 0: to be shown, 1: on screen, 2: passed */
int screenLevel;                                           /* chosen difficulty: 0 to 3, -1: ORIGINAL */
static int image, chosen, since;
static struct { u32 brush[0x168 / 4]; f32 x[100], y[100], e[100]; } *p;   /* e: 0 absent, 1 in place, negative: waiting its turn */
static void *box, *frameImage, *triangle, *mushrooms, *corner, *button[2];
static f32 jump, hit[4]; static int seen;               /* the number and the pushed arrow react: left, right, down, up */

#ifdef DDD
#define BACKGROUND (ONLINE ? G(0x8080fbf0) : G(0x803d5cd0)) /* OnlineBackground, MenuBackground */
#define MOST (ONLINE ? 24 : 80)                      /* 80: memory. Online 24: checked with two games; at 48 the emulated console saturates and the screens diverge */
#define STEP (ONLINE ? 2 : 1)                         /* the vote only carries even numbers */
#define LEVELS 1
#define LEVEL_MIN (ONLINE ? 0 : -1)                    /* online, no ORIGINAL */
#define LEVEL_MAX (ONLINE || U32(0x803bb27c, 0x10) == 2 ? 3 : -1)   /* RaceInfo::mRaceLevel: the trajectories are recorded in 150. In 50 and 100 they would go faster than the player, in mirror they are reversed */
#define GREEN 121                                       /* height of the green panel, from 73 to 194; the difficulty goes from 199 to 231 */
#define HEADS 236                                      /* top of the heads panel, which ends at 392 */
#define SIZE .95f                                    /* digits */
#else
#define BACKGROUND G(0x803d5cd0)
#define MOST 100
#define STEP 1
#define LEVELS 0
#define LEVEL_MIN -1
#define LEVEL_MAX -1
#define GREEN 146
#define HEADS 226
#define SIZE 1.2f
#endif

void openScreen(int n, int level) {
    opened = 1; image = since = 0; chosen = seen = n; screenLevel = level; jump = hit[0] = hit[1] = hit[2] = hit[3] = 0;
    OSReport("[12] page ouverte, %d karts\n", n);
    openDigits();                                  /* before p: their place, given back on closing, is reused as is */
    p = allocate(sizeof *p); clear(p, sizeof *p); ctImage(p->brush);     /* rebuilt on each opening: it lives in the screen's heap */
    PSMTXIdentity(&p->brush[0x80 / 4]); U8(p->brush, 0xb3) = 255;    /* position and opacity, which J2DPicture::drawTexCoord takes as is */
    for (int i = 0; i < n; i++) p->e[i] = -(f32)i * (n < 20 ? .25f : 5.0f / n);   /* on opening, they arrive one after the other */
    box = image2d("LanNumBox01.bti", 0); frameImage = image2d("Chara_Window1.bti", 0); triangle = image2d("CoomonTriangle00.bti", 0); 
    button[0] = image2d("FS_BTA_S3TC.bti", 0); button[1] = image2d("FS_BTB_S3TC.bti", 0);
    mushrooms = image2d("SelCourse_Kinoko1.bti", 0); corner = image2d("CommonWindow05.bti", 0);   /* the green panel of the cup screen; without its archive, we rebuild it with the box */
    if (!box || !frameImage || !triangle || !mushrooms || !corner || !button[0] || !button[1]) OSReport("[12] page : image manquante\n");
}

int fanCourses;
/* One more frame. Returns the chosen number (and screenLevel); ouverte goes to 2 when confirmed or when going back. */
int updateScreen(void) {
    static int side, heldFor, remaining, sound, axe, slope; int direction = 0, rises = 0, n = chosen, step = 0;
    image++; since++; sound++;
    for (int i = 0; i < 4; i++) {
        u32 t = U32(PAD(i), 0x1c), l = U32(PAD(i), 0x18);
        if (l & RIGHT) direction = 1; else if (l & LEFT) direction = -1;
        if (l & UP) rises = 1; else if (l & DOWN) rises = -1;
        if (t & 0x100) { opened = 2; SOUND(0x28); OSReport("[12] page : %d karts, niveau %d\n", chosen, screenLevel); }
        if (t & 0x200) opened = 2;
#ifdef DDD
        if (t & 0x800 && !ONLINE) { opened = 2; fanCourses = 1; SOUND(0x28); }   /* Y: the packs of DDD instead of the cups (menu.c) */
#endif
    }
    if (opened == 2) { closeDigits(); return chosen; }
    if (LEVELS) {
        if (!direction && !rises) axe = 0; else if (!axe) axe = direction ? 1 : 2;   /* diagonal stick: the first direction pushed keeps control until back to the center */
        if (axe == 1) rises = 0; else direction = 0;
        if (rises != slope) { slope = rises; if (rises && LEVEL_MAX > 0 && screenLevel + rises >= LEVEL_MIN && screenLevel + rises <= LEVEL_MAX) { screenLevel += rises; hit[rises > 0 ? 3 : 2] = 1; SOUND(0); } }
    }
    if (direction != side) { side = direction; heldFor = remaining = 0; }
    if (direction && ++heldFor == 1) step = 1;                 /* one flick of the stick: one more. Stick held: faster and faster, one per frame after a second */
    else if (heldFor > 18) { int v = 8 + (heldFor - 18) * 2; remaining += v < 100 ? v : 100; step = remaining / 100; remaining %= 100; }
    n += direction * step * STEP; n = n < 8 ? 8 : n > MOST ? MOST : n;
    if (n != chosen) { chosen = n; if (heldFor == 1) since = 0; if (sound > 4) { SOUND(0); sound = 0; } }
    return chosen;
}

/* A piece of picture, from (s0, t0) to (s1, t1) in 256ths, tinted from top to bottom. noir and blanc: what the picture's black and white become. */
static void ink(u32 black, u32 white) { p->brush[0x14c / 4] = black; p->brush[0x148 / 4] = white; }
static void corners(u32 a, u32 b, u32 c, u32 d) { u32 *q = &p->brush[0x150 / 4]; q[0] = a; q[1] = b; q[2] = c; q[3] = d; }
static void selectImage(void *timg) { ((void *(*)(void *, void *, int))PTR(PTR(p, 0), 0x110))(p, timg, 0); }
static void paste4(f32 x, f32 y, f32 l, f32 h, int s0, int t0, int s1, int t1, int s2, int t2, int s3, int t3) {   /* the four corners: top left, top right, bottom left, bottom right */
    static f32 straight[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};      /* in 16/9, DDD already widens the coordinate system (System::SetAspectRatio): nothing to correct here */
    ((void (*)(void *, f32, f32, f32, f32, s16, s16, s16, s16, s16, s16, s16, s16, void *))PTR(PTR(p, 0), 0x144))(p, x, y, l, h, s0, t0, s1, t1, s2, t2, s3, t3, straight);
}
static void piece(f32 x, f32 y, f32 l, f32 h, int s0, int t0, int s1, int t1) { paste4(x, y, l, h, s0, t0, s1, t0, s0, t1, s1, t1); }
static void putImage(void *timg, f32 cx, f32 cy, f32 l, f32 h, int mirror) { if (timg) { selectImage(timg); piece(cx - l / 2, cy - h / 2, l, h, mirror ? 256 : 0, 0, mirror ? 0 : 256, 256); } }
/* An orange arrow and its black edge. vers: 0 left (like the game's picture), 1 right, 2 down, 3 up. vive: one can still go that way; otherwise, dimmed, in the color of its panel (green or blue). */
static void arrow(f32 cx, f32 cy, f32 t, int towards, int bright) {
    for (int i = 0; i < 2; i++) { f32 l = i ? t : t * 1.16f, x = cx - l / 2, y = cy - l / 2; int a = towards & 1 ? 256 : 0;
        if (i) ink(bright ? 0xff8a0000 : towards < 2 ? 0x34640800 : 0x10306800, bright ? 0xffffa0ff : towards < 2 ? 0x5a8c30ff : 0x3c60a0ff); else ink(0, bright ? 0x000000ff : towards < 2 ? 0x1c3c08ff : 0x000c28ff);
        if (!triangle) return; selectImage(triangle);
        if (towards < 2) piece(x, y, l, l, a, 0, 256 - a, 256); else paste4(x, y, l, l, 256 - a, 0, 256 - a, 256, a, 0, a, 256); }
}
static u32 between(u32 a, u32 b, f32 k) { u32 r = 0; for (int i = 0; i < 32; i += 8) r |= (u32)((a >> i & 255) * (1 - k) + (b >> i & 255) * k) << i; return r; }
/* Panel: the corners of the picture keep their size, the rest stretches. */
static void panel(f32 x, f32 y, f32 l, f32 h, f32 c, u32 high, u32 low) {
    f32 X[4] = {x, x + c, x + l - c, x + l}, Y[4] = {y, y + c, y + h - c, y + h}; static const s16 T[4] = {0, 80, 176, 256};
    selectImage(box);
    for (int j = 0; j < 3; j++) { u32 a = between(high, low, (Y[j] - y) / h), b = between(high, low, (Y[j + 1] - y) / h); corners(a, a, b, b);
        for (int i = 0; i < 3; i++) piece(X[i], Y[j], X[i + 1] - X[i], Y[j + 1] - Y[j], T[i], T[j], T[i + 1], T[j + 1]); }
}
/* The cup panel, green or blue: its repeated mushrooms, its frame (an 8 x 8 corner, flipped and stretched). */
static void cupPanel(f32 x, f32 y, f32 l, f32 h, u32 dark, u32 light) {
    if (!mushrooms || !corner) { ink(dark, -1); for (int i = 0; i < 2; i++) panel(x, y, l, h, 24, 0xfff0b0ff, 0xf0d890ff); return; }
    corners(-1, -1, -1, -1); ink(dark, light); selectImage(mushrooms); piece(x + 3, y + 3, l - 6, h - 6, 0, 0, (int)(l * 2), (int)(h * 4));
    f32 X[4] = {x, x + 8, x + l - 8, x + l}, Y[4] = {y, y + 8, y + h - 8, y + h}; static const s16 T[4] = {0, 240, 240, 0};
    ink(0x18000000, 0xe8d090ff); selectImage(corner);
    for (int i = 0; i < 9; i++) { int a = i % 3, b = i / 3; if (i != 4) piece(X[a], Y[b], X[a + 1] - X[a], Y[b + 1] - Y[b], a == 2 ? 256 : T[a], b == 2 ? 256 : T[b], a == 0 ? 256 : T[a + 1], b == 0 ? 256 : T[b + 1]); }
}
static f32 step(char c, f32 h) { return h * (c == ' ' ? .36f : c == 'I' ? .47f : .69f); }
static f32 width(const char *s, f32 h) { f32 l = 0; for (; *s; s++) l += step(*s, h); return l; }
static void word(const char *s, f32 x, f32 cy, f32 h, u32 high, u32 low) {
    corners(high, high, low, low); for (; *s; s++) { f32 l = step(*s, h); if (*s != ' ') putImage(asciiTexture(gCOMMON, *s), x + l / 2, cy, h * .86f, h, 0); x += l; }
}

void drawScreen(void *port) {
    int n = chosen, fr = U32(0x803d4980, 0) == 1;      /* 1: French */
    f32 t0 = image < 12 ? 1 - image / 12.0f : 0, entrance = t0 * t0;       /* arrival: the title comes down, the panel comes up */
    char *banner = G(0x803d5cd8); void *background = BACKGROUND;   /* MenuTitleLine */
    if (n != seen) { jump = 1; hit[n > seen] = 1; seen = n; }
    if (background) drawScreen2D(background, 0, 0, port);
    if (banner) { u8 *v = &U8(PTR(banner, 0x120), 0xb0), before = *v; *v = 0; drawScreen2D(banner + 8, 0, 0, port); *v = before; }   /* the banner without its title */
    setPort(port); ink(0, -1);
    { const char *title = fr ? "COMBIEN DE KARTS ?" : "HOW MANY KARTS?"; f32 h = 38, l = width(title, h), x = 304 - l / 2;
        if (ONLINE) { if (l > 440) { h *= 440 / l; l = 440; } x = 304 - l / 2; if (x + l > 472) x = 472 - l; }   /* on the right, the vote timer */
        word(title, x, 40 - 70 * entrance, h, 0xffff00ff, 0xffffffff); }

    /* The number and its two arrows, on the green cup panel. Online, the vote timer comes down to 72: the panel starts below it. */
    f32 low = 330 * entrance, middle = 73 + GREEN / 2.0f + low;
    cupPanel(17, 73 + low, 574, GREEN, 0x407900ff, 0x4e9000ff);
    { f32 f = (image % 50) / 50.0f, breath = 4 * f * (1 - f); corners(-1, -1, -1, -1);
        for (int i = 0; i < 2; i++) { int bright = i ? n < MOST : n > 8; f32 d = 196 + (bright ? 5 * breath + 8 * hit[i] : 0), t = 70 + (bright ? 12 * hit[i] : 0), x = i ? 304 + d : 304 - d;
            arrow(x, middle, t, i, bright); hit[i] *= .8f; } }
    ink(0, -1);
    { int c[3], k = 0; f32 s = SIZE + .06f * jump, x; if (n > 99) c[k++] = n / 100; if (n > 9) c[k++] = n / 10 % 10; c[k++] = n % 10;
        x = 304 - (43 * (k - 1) + 60) * s / 2; jump *= .82f;
        corners(0xffffa0ff, 0xffc020ff, 0xff9a10ff, 0xffd848ff);
        for (int i = 0; i < k; i++, x += 43 * s) { void *g = screenDigit(c[i]); if (g) putImage(g, x + 32 * s, middle + 3, 64 * s, 112 * s, 0); else putImage(PTR(gCOMMON, 4 + 4 * c[i]), x + 30 * s, middle + 3, 80 * s, 100 * s, 0); }
        if (!(image & 7)) for (int i = 0; i < 10; i++) if (!digitReady(i)) { screenDigit(i); break; } }   /* the other digits, one by one, so as never to make anyone wait */

    /* The bots' difficulty, between the two panels: one line, the down arrow for easier, the up one for harder. */
    if (LEVELS) { static const struct { const char *fr, *en; u32 high, low; } N[] = {{"ORIGINAL", "ORIGINAL", -1, 0xa8d0ffff}, {"FACILE", "EASY", 0xd0ffa0ff, 0x50d030ff}, {"MOYEN", "MEDIUM", 0xffffa0ff, 0xffd020ff}, {"DIFFICILE", "HARD", 0xffe0a0ff, 0xff9010ff}, {"EXPERT", "EXPERT", 0xffa080ff, 0xff2818ff}};
        int v = LEVEL_MAX < 0 ? -1 : screenLevel; f32 y = 215 + low; const char *m = fr ? N[v + 1].fr : N[v + 1].en;
        cupPanel(17, 199 + low, 574, 32, 0x001440ff, 0x001c56ff);
        for (int i = 2; i < 4 && LEVEL_MAX > 0; i++) { corners(-1, -1, -1, -1); arrow(i == 2 ? 200 : 408, y, 22 + 4 * hit[i], i, i == 2 ? v > LEVEL_MIN : v < LEVEL_MAX); hit[i] *= .8f; }
        ink(0, -1); word("BOTS", 36, y, 18, -1, 0xa8d0ffff); word(m, 304 - width(m, 25) / 2, y, 25, N[v + 1].high, N[v + 1].low);
        if (LEVEL_MAX < 0) { m = fr ? "NIVEAUX EN 150CC" : "LEVELS IN 150CC"; word(m, 572 - width(m, 16), y, 16, -1, 0xa8d0ffff); } }   /* why the stick changes nothing there */

    /* The field: one box per kart, 8, 12, 16 or 20 per row depending on the number, always over the same width. */
    { int m = n <= 16 ? 8 : n <= 36 ? 12 : n <= 64 ? 16 : 20, ranks = (n + m - 1) / m; f32 t = 536.0f / m, gx = 36 + t / 2, gy = (HEADS + 392) / 2.0f - ranks * t / 2 + t / 2, c = m < 20 ? t * .97f : 0, g = m < 20 ? .86f : 1.0f;   /* at 20 per row, no more frames: bigger heads */
        cupPanel(17, HEADS + low, 574, 392 - HEADS, 0x001440ff, 0x001c56ff);
        corners(-1, -1, -1, -1); ink(0x04102800, 0x2c447860); for (int i = n; c && i < m * ranks; i++) putImage(frameImage, gx + i % m * t, gy + i / m * t + low, c, c, 0);
        ink(0x0c38b000, 0x74aaf4ff);
        for (int i = 0; i < 100; i++) { f32 x = gx + i % m * t, y = gy + i / m * t;
            if (i >= n) { if (p->e[i] > 1) p->e[i] = 1; p->e[i] -= .25f; if (p->e[i] < 0) p->e[i] = 0; } else if (p->e[i] < 1) p->e[i] += .125f;
            if (p->e[i] <= 0 || (i < n && p->e[i] <= .125f)) { p->x[i] = x; p->y[i] = y; } else { p->x[i] += (x - p->x[i]) * .45f; p->y[i] += (y - p->y[i]) * .45f; }
            if (i < n && c) putImage(frameImage, p->x[i], p->y[i] + low, c, c, 0); }
        ink(0, -1);
        for (int q = 0; q < 20; q++) for (int j = 0; j < 100; j += 20) { int i = j + (q + j / 20 * 7) % 20; if (p->e[i] <= 0) continue;   /* shifted by 7 per turn: never twice the same column */
            f32 e = p->e[i], s = (e < .6f ? e * 2.1f : e < 1 ? 1.26f - (e - .6f) * .65f : 1) * t * g;
            putImage(PTR(gCOMMON, 0x98 + 4 * q), p->x[i] + .03f * t, p->y[i] - .04f * t + low, s, s, 0); } }

    { const char *r = fr ? "RETOUR" : "BACK"; f32 h = 25, l = 30 + width("OK", h) + 44 + 30 + width(r, h), x = 304 - l / 2, y = 412 + low;
#ifdef DDD
        if (!ONLINE) { const char *f = fr ? "Y CIRCUITS DE FANS" : "Y FAN COURSES"; f32 k = width(f, 20); x -= k / 2 + 14; word(f, x + l + 28, y, 20, 0xffffa0ff, 0xffd020ff); }
#endif
        for (int i = 0; i < 2; i++) { corners(-1, -1, -1, -1); putImage(button[i], x + 13, y, 28, 28, 0); word(i ? r : "OK", x + 32, y, h, -1, 0xa8d0ffff); x += 30 + width("OK", h) + 44; } }
}
