/* Bots on a shared route, so that every screen shows them in the same place. */
/* Where each added kart must be, from the course, the race frame counter and its number only: online, it is the same computation on both Macs.
   One looped lap per course (outils/boucles.py), worked out on the spot for the fan courses (route.h); the kart drives with the game's physics and a pull keeps it at its place.
   Offline with a chosen difficulty, same thing, and the game's 7 AI karts with them. */
#include "core.h"
#ifdef DDD
#include "pace.h"
#define START_FRAME 409              /* RaceMgr+0x24 at GO: server frame 770, the first simulated frame carries number 361 */
#define FACE 150.0f             /* height left to the physics under the trajectory */
#define A0 (MAX_PACKS * 8 - 8) /* in etats, the last 8 places: the game's karts, offline. The added karts stop at 120 */
typedef struct { s16 x, y, z; u8 left, right; } Point;                     /* units/4 */
#include "route.h"
#define SHOCK 255                /* in elan, while the kart is released: by a crash, not by a cannon */
typedef struct { f32 u0, across, late; int held; u8 released, soft, momentum, far; f32 seen[3]; } Follow;   /* held: frame when the kart was last taken back */
void PSMTXConcat(void *, void *, void *);              GAME(PSMTXConcat, 0x800a9774)
void SetUpRigidBodyPose(void *, f32 *pos, f32 *dir);   GAME(SetUpRigidBodyPose, 0x8029864c)
int givenStart(void *rcm);                            GAME(givenStart, 0x801890c8)    /* RaceMgr::isAbleStart: false until Lakitu's GO */
_Static_assert(sizeof(Pack) * MAX_PACKS <= 0x11000, "the packs run into the routes");
static const u8 SPEEDS[] = {80, 85, 88, 90}; static f32 level;   /* easy, medium, hard, expert: % of the recorded player's pace. 90 is already very hard */
int following; static Follow states[MAX_PACKS * 8]; static Point *pts; static int nPts, start; static f32 step, lap;
static int releasedCount, replaced, heldCount, worstK; static f32 worstE, worstY, worstR, worstD;

int loopsValid(void) { u32 *b = (u32 *)LOOPS, s = 0; for (int i = 1; i < U16(b, 6); i++) s += b[i]; return b[0] == 0x54524a32 && s == b[-1]; }

/* The routes of the 16 recorded courses (two for Luigi Circuit, 50 cc and above), by outils/circuits.py mesure. In the code section: MEM1 has no room left for data. */
static const u32 RECORDED[] __attribute__((section(".text.recorded"))) = {0x9112d4b8, 0x4f5757bf, 0x5ef09057, 0xa4475f0d, 0x2cde49cc, 0x5ecdf8f8, 0xbc6ef68d, 0xda286c16, 0x39c10694, 0x51f85db3, 0x1df56539, 0x3543773d, 0xdf616b5f, 0xdfdbdb8f, 0x76a11e32, 0x36b4827a, 0xbd9bcee0};
/* Fan course: the lap is worked out here, on the spot, in the heap of the packs; it goes away with them at the end of the race. */
static int drawn;
static int drawLap(void) {
    drawn = 0;
    u8 **files = PTR(PTR(rcmA, 0x44), 0x4dc); if (!files || !files[0] || !files[1]) return 0;   /* Course::mCrsData: collisions, objects and routes */
    u32 print = printOf(files[1]), t0 = tb(); int frames = 0; for (u32 i = 0; i < sizeof RECORDED / 4; i++) if (RECORDED[i] == print) return 0;
    Work *w = allocate(sizeof *w); pts = allocate(4096 * sizeof *pts); nPts = w && pts ? route(files[1], files[0], w, pts, 4096, &frames) : 0;
    lap = frames; step = nPts ? lap / nPts : 0; following = drawn = nPts > 0;
    OSReport("[12] circuit de fan %08x : %d points, tour de %d images, calcule en %d us\n", print, nPts, frames, (tb() - t0) * 2 / 81);
    return 1;
}

/* The game's AI drives (ORIGINAL): the lap is only for the grid. */
void gridLap(void) { if (loopsValid()) drawLap(); following = 0; }
/* Fan courses: starting places on the lap itself, behind the start point. The route of the AI has too few points there: its chords cut across the void (Shroom Ridge, Faron Woods). */
int placeOnLap(const f32 *from, f32 *pos, f32 *dir, f32 back, f32 across) {
    if (!drawn) return 0;
    int i = -1, j; f32 m = 1e18f, a[3], b[3], l;
#define AT(k, v) for (int x = 0; x < 3; x++) v[x] = (&pts[k].x)[x] * 4.0f
    for (j = 0; j < nPts; j++) { AT(j, a); f32 x = a[0] - from[0], y = a[1] - from[1], z = a[2] - from[2], r = x * dir[0] + z * dir[2]; if (r < -100 && (r = x * x + y * y + z * z) < m) { m = r; i = j; } }
    if (i < 0) return 0;
    AT(i, a); back += (a[0] - from[0]) * dir[0] + (a[2] - from[2]) * dir[2]; if (back < 0) back = 0;
    for (int n = 0;; n++) { j = (i + nPts - 1) % nPts; AT(i, a); AT(j, b); l = root((a[0] - b[0]) * (a[0] - b[0]) + (a[2] - b[2]) * (a[2] - b[2])) + .01f; if (back <= l || n == nPts) break; back -= l; i = j; }
#undef AT
    dir[0] = (a[0] - b[0]) / l; dir[1] = 0; dir[2] = (a[2] - b[2]) / l; back = back > l ? 1 : back / l;
    pos[0] = a[0] + (b[0] - a[0]) * back + dir[2] * across; pos[1] = a[1] + (b[1] - a[1]) * back + 60; pos[2] = a[2] + (b[2] - a[2]) * back - dir[0] * across;
    return 1;
}

/* Before creating the packs, side A. Without a loop for this course: no added karts. */
int followReady(int levelOf) {
    following = drawn = 0; level = SPEEDS[levelOf] * .01f; clear(states, sizeof states);
    if (drawLap()) return following;
    if (!loopsValid()) { OSReport("[12] trajectoires invalides\n"); return 0; }
    for (int i = 0; i < U16(LOOPS, 4); i++) { char *c = (char *)LOOPS + 8 + 8 * i;
        if (U16(c, 0) == U32(0x803d5b84, 0)) { nPts = U16(c, 2); lap = U16(c, 4); step = lap / nPts; pts = (Point *)((char *)LOOPS + 8 + 8 * U16(LOOPS, 4)) + U16(c, 6); following = 1; }
    }
    return following;
}

static f32 smooth(f32 x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
/* Kart number in pace.h: the game's karts from 0 to 7, the added karts from 8. */
#define RANK(k) ((k) < A0 ? 8 + (k) : (k) - A0)
static f32 pace(int k) { return paceOf(RANK(k), U32(0x803d5b84, 0), level); }
static f32 distance(int k, f32 t) { return pathOf(RANK(k), U32(0x803d5b84, 0), level, k < A0 ? t - 3 * (k / 5) : t); }

/* Point u (in frames of the lap) of the loop: Catmull-Rom, direction per frame, edges of the corridor. */
static void loop(f32 u, f32 *p, f32 *d, f32 *edge) {
    u /= step; while (u < 0) u += nPts; while (u >= nPts) u -= nPts;
    int i = (int)u; f32 s = u - i; Point *q[4]; for (int j = 0; j < 4; j++) q[j] = pts + (i + nPts - 1 + j) % nPts;
    for (int j = 0; j < 3; j++) { f32 a = (&q[0]->x)[j] * 4.0f, b = (&q[1]->x)[j] * 4.0f, c = (&q[2]->x)[j] * 4.0f, e = (&q[3]->x)[j] * 4.0f, m = 2 * a - 5 * b + 4 * c - e, n = 3 * (b - c) + e - a;
        p[j] = b + .5f * s * (c - a + s * (m + s * n)); d[j] = (.5f * (c - a) + s * (m + 1.5f * s * n)) / step; }
    if (edge) for (int j = 0; j < 2; j++) edge[j] = ((&q[1]->left)[j] * (1 - s) + (&q[2]->left)[j] * s) * 4;
}
static void position(int k, f32 t, f32 *p, f32 *d) {
    Follow *s = states + k; f32 b[2], w = k * .618034f, l;
    loop(s->u0 + distance(k, t) - s->late, p, d, b);
    w = ((w - (int)w) * 2 - 1) * .6f + .3f * wave(t / 1300 + k * .7548777f); w *= w < 0 ? b[0] : b[1];
    l = smooth((t - s->held) / 240); l = s->across + (w - s->across) * l;
    f32 r = root(d[0] * d[0] + d[2] * d[2]); if (r < 1) return; /* vertical fall: no crosswise */
    p[0] += d[2] / r * l; p[2] -= d[0] / r * l;
}
/* Attaches the kart to the loop, where it is: online, its delay will melt away along the track, never through the scenery; offline it keeps it (tenir). */
static void attach(int k, f32 *pos, int t) {
    Follow *s = states + k; f32 goal = s->u0 + distance(k, t), m = 1e18f, p[3], d[3], u = 0; int n = 0;
    for (int j = 0; j < nPts; j++) { f32 x = pos[0] - pts[j].x * 4.0f, y = pos[1] - pts[j].y * 4.0f, z = pos[2] - pts[j].z * 4.0f, e = x * x + z * z + 4 * y * y;
        if (t > 0) { x = goal - j * step; while (x > .9f * lap) x -= lap; while (x < -.1f * lap) x += lap; e += 4 * x * x; } /* two pieces of track side by side: the closest in race terms wins */
        if (e < m) { m = e; n = j; } }
    for (int j = 0; j < 3; j++) { f32 c = n * step + u, x; loop(c, p, d, 0); x = ((pos[0] - p[0]) * d[0] + (pos[2] - p[2]) * d[2]) / (d[0] * d[0] + d[2] * d[2] + 1); u += x > step ? step : x < -step ? -step : x; }
    loop(n * step + u, p, d, 0); f32 r = root(d[0] * d[0] + d[2] * d[2]) + .01f;
    s->across = ((pos[0] - p[0]) * d[2] - (pos[2] - p[2]) * d[0]) / r; u += n * step;
    if (t <= 0) { s->u0 = u; s->late = 0; s->held = 0; s->momentum = 60; return; }
    f32 q = goal - u; while (q > .9f * lap) q -= lap; while (q < -.1f * lap) q += lap;
    s->late = q; s->held = t; s->momentum = 0;
}
void onGrid(int k, f32 *pos) { if (following) attach(k, pos, 0); }
void onShock(int k) { if (following) states[k].soft = 90; }   /* contact with a kart of A: the pull slackens then comes back */

/* Frames since GO. Offline, the course intro and the countdown last as long as they want: until the start is given, we stay at 0. */
static int timeOf(void) {
    int t = U32(rcmA, 0x24); if (online) return t - START_FRAME;
    if (!givenStart(rcmA)) start = t;
    return t - start;
}
static int ia(int i) { char *k = (char *)PTR(rcmA, 0x38) + 0x30 + 0x18 * i; return !U32(k, 4) && !U32(k, 0xc); }   /* KartInfo: no controller, neither front nor back */

int heldAI(int i) { return following && !online && ia(i); }

/* n karts of ctrl, between Stage1 (the physics has moved the karts) and Stage2 (which builds the display). premier: their place in etats. */
static void hold(void *ctrl, int n, int first, int t) {
    if (t <= 0) return;
    for (int i = 0; i < n; i++) {
        int k = first + i; if (k >= A0 && !ia(i)) continue;   /* never a player */
        Follow *s = states + k; char *c = PTR(ctrl, 0xa0 + 4 * i); f32 *pos = &F32(c, 0x23c), *v = &F32(c, 0x260), p[3], q[3], d[3], e[3], a = pace(k), g, r; u32 state = U32(c, 0x584);
        if (state && state != 8) { s->released = 30; s->momentum = state == 0xc || state == 0x10 ? 0 : SHOCK; releasedCount++; continue; } /* spin, crushed, cannon, respawn: the game decides. 8: stalled start, drawn at random, so ignored */
        if (s->released) { releasedCount++; if (--s->released) continue;
            int shock = s->momentum == SHOCK; attach(k, pos, t);
            /* Offline, thrown overboard: while it is in the air and far from the corridor, we let it fall; it touches the ground or Lakitu fishes it out. Taken back right away, it flew across the void (Bowser Castle, Rainbow Road). Not at a cannon exit: there, it is still in the air. */
            { f32 b[2]; loop(s->u0 + distance(k, t) - s->late, p, d, b); if (shock && !online && !U32(c, 0x5a4) && (s->across > b[1] + 400 || s->across < -b[0] - 400)) { s->released = 1; s->momentum = SHOCK; continue; } }
            position(k, t, p, d);                             /* it sets off again from the speed it has: stopped after a shell, already launched at a cannon exit */
            r = F32(c, 0x470) * root(v[0] * v[0] + v[2] * v[2]) / (a * root(d[0] * d[0] + d[2] * d[2]) + .01f); s->momentum = r < 1 ? 60 * r : 60; continue; }
        if (s->momentum < 60) s->late += a * (1 - ++s->momentum / 60.0f);
        /* Offline, no other Mac to agree with: lost time stays lost, as for the server bots. Shrunk by lightning (KartThunder +4, bit 0): 30 % less. */
        if (!online) { s->u0 -= s->late + (U8(PTR(c, 0xd8), 4) & 1 ? .3f * a : 0); s->late = 0; }
        r = s->late < 0 ? -s->late : s->late; r = r > 250 ? 250 : r; r = a * (.22f + .0015f * r); /* the farther it is, the more it catches up: a gap between the two Macs melts with */
        s->late = s->late > r ? s->late - r : s->late < -r ? s->late + r : 0;
        position(k, t, p, d); position(k, t + 1, q, d);
        for (int j = 0; j < 3; j++) { e[j] = p[j] - pos[j]; d[j] = q[j] - p[j]; }
        r = root(e[0] * e[0] + e[2] * e[2]);
        if (r > 1500) {
            if (s->far++ < 3) { attach(k, pos, t); continue; }
            r = root(d[0] * d[0] + d[2] * d[2]) + .01f; e[0] = d[0] / r; e[1] = 0; e[2] = d[2] / r; p[1] += 60; SetUpRigidBodyPose(c, p, e); s->far = 0; replaced++; continue;   /* stuck: last resort */
        }
        if (r < 300) s->far = 0;
        if (!s->soft && s->momentum == 60 && s->late == 0) { /* measured */
            heldCount++; if (r > worstE) { worstE = r; worstK = k; }
            if (e[1] > worstY) worstY = e[1];
            if (t > 1) { f32 x = pos[0] - s->seen[0], z = pos[2] - s->seen[2]; x = root(x * x + z * z); if (x > worstD && x < 1e5f) worstD = x; }
        }
        if (s->late > worstR) worstR = s->late;
        g = 1 - s->soft / 90.0f; if (s->soft) s->soft--;
        f32 gp = .02f + .18f * g, gv = .1f + .9f * g, scaleOf = F32(c, 0x470);
        e[0] *= gp; e[2] *= gp; e[1] = e[1] > FACE ? e[1] - FACE : 0;
        if (e[1] > 30 && e[1] < 2500) e[1] = 30;       /* under the trajectory: it joins it by gliding (exit of the Rainbow Road cannon, 1000 to 1500 too low), without a one-frame jump. Fallen into the void: at once */
        for (int j = 0; j < 3; j++) { pos[j] += e[j]; F32(c, 0x11c + 16 * j) += e[j]; F32(c, 0x14c + 16 * j) += e[j]; s->seen[j] = pos[j]; }
        if (scaleOf > .01f) {
            v[0] += gv * (d[0] / scaleOf - v[0]); v[2] += gv * (d[2] / scaleOf - v[2]); if (e[1] > 0 && v[1] < d[1] / scaleOf) v[1] = d[1] / scaleOf;
            f32 h = v[0] * v[0] + v[2] * v[2]; F32(c, 0x444) = scaleOf * root(h); F32(c, 0x448) = scaleOf * root(h + v[1] * v[1]); F32(c, 0x454) = F32(c, 0x3ec) = F32(c, 0x448) * 2.16f;
        }
        f32 hx = F32(c, 0x118), hz = F32(c, 0x138), n = root(hx * hx + hz * hz); r = root(d[0] * d[0] + d[2] * d[2]);
        if (n > .1f && r > 5) { /* heading: a share of the angle, in yaw only */
            hx /= n; hz /= n; f32 gc = .04f + .2f * g, x = hx + gc * (d[0] / r - hx), z = hz + gc * (d[2] / r - hz); n = root(x * x + z * z);
            if (n > .1f) { x /= n; z /= n; f32 si = x * hz - z * hx, co = x * hx + z * hz, m[12] = {co, 0, si, 0, 0, 1, 0, 0, -si, 0, co, 0}; PSMTXConcat(c + 0x110, m, c + 0x110); PSMTXConcat(c + 0x140, m, c + 0x140); }
        }
        /* Nose down: the imposed pace pushes a kart that touches with its front, and it ended up standing on its front wheels for seconds (DK Mountain), or rearing on its back wheels.
           Beyond 20 degrees below the slope of the trajectory, we lift the nose; above, only from 37 degrees: when falling, a kart stays flat and that is just fine. */
        r = root(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); if (r <= 5) continue;
        f32 nose = F32(c, 0x128), high = nose - d[1] / r - .35f, x = 0;
        if (high < -.7f) x = -.7f - high; else if (high > 0 && nose > .6f) x = high < nose - .6f ? -high : .6f - nose;
        if (x) { x *= .15f; f32 co = 1 - x * x / 2, m[12] = {1, 0, 0, 0, 0, co, x, 0, 0, -x, co, 0}; PSMTXConcat(c + 0x110, m, c + 0x110); PSMTXConcat(c + 0x140, m, c + 0x140); F32(c, 0x2e4) *= .8f; }
    }
}

void follow(void) { hold(bCtrl, NB, pq->first, timeOf()); }   /* current pack */

#ifdef TEST_VIEW /* test: the player (so the camera) is carried behind kart TEST_VIEW, a bit to the side, to watch it drive */
static void carry(void) {
    int k = TEST_VIEW - 1; void *ctrl = gCTRL; if (k > 7) { if (!packsReady()) return; Pack *q = packs; while (k - 8 >= q->first + q->n) q++; ctrl = q->ctrl; k -= 8 + q->first; }
    char *self = PTR(gCTRL, 0xa0), *other = PTR(ctrl, 0xa0 + 4 * k); if (!givenStart(rcmA)) return;
    copy(self + 0x110, other + 0x110, 0x60); f32 x = F32(other, 0x118), z = F32(other, 0x138), r = root(x * x + z * z) + .01f, p[3] = {F32(other, 0x23c) - (450 * x - 260 * z) / r, F32(other, 0x240) + 60, F32(other, 0x244) - (450 * z + 260 * x) / r}, d[3] = {x / r, 0, z / r};
    SetUpRigidBodyPose(self, p, d); copy(self + 0x260, other + 0x260, 12);
}
#else
#define carry() ((void)0)
#endif

/* The game's AI karts, offline with a difficulty: in place of an empty call, between Stage1 and Stage2 of A.
   Cutting the next line (//@enligne) is enough to give them back the original AI; the added karts keep following. */
//@dddOnly bl 0x80188a8c followA
void followA(void) {
    carry();
    if (!following || online) return;
    int t = timeOf(); if (t == 1) { clear(states + A0, 8 * sizeof *states); for (int i = 0; i < 8; i++) attach(A0 + i, &F32(PTR(gCTRL, 0xa0 + 4 * i), 0x23c), 0); }   /* at GO, where they are on the grid */
    hold(gCTRL, 8, A0, t);
}
/* Two game karts touch. If one is a player, the AI lets go then comes back: otherwise it would knock into a wall. */
void bumpA(u32 a, u32 b) { if (following && !online && a < 8 && b < 8 && ia(a) != ia(b)) states[A0 + (ia(a) ? a : b)].soft = 90; }

/* Speed of the karts of A: beyond 1024 on x or z, DDD's client stops on an assertion. */
void clampA(void) { for (int i = 0; i < 8; i++) { f32 *v = &F32(PTR(gCTRL, 0xa0 + 4 * i), 0x260); for (int j = 0; j < 3; j += 2) if (v[j] > 900) v[j] = 900; else if (v[j] < -900) v[j] = -900; } }

void followReport(void) { /* every 120 frames of the common counter: at equal t, both Macs must write the same thing */
    int t = timeOf(); if (t % 120 || (!t && !online)) return;   /* offline, t stays at 0 until GO */
    OSReport("[12] suivi t %d : tenus %d laches %d replaces %d, ecart max %d (kart %d) sous %d, retard max %d, pas max %d\n", t, heldCount, releasedCount, replaced, (int)worstE, worstK < A0 ? 9 + worstK : 1 + worstK - A0, (int)worstY, (int)worstR, (int)worstD);
    EACH_PACK { f32 *p = &F32(PTR(bCtrl, 0xa0), 0x23c), *q = &F32(PTR(bCtrl, 0xa0 + 4 * (NB - 1)), 0x23c); OSReport("[12] ou t %d : kart %d %d %d %d, kart %d %d %d %d\n", t, 9 + pq->first, (int)p[0], (int)p[1], (int)p[2], 8 + pq->first + NB, (int)q[0], (int)q[1], (int)q[2]); }
    releasedCount = heldCount = replaced = 0; worstE = worstY = worstR = worstD = 0;
}
#endif
