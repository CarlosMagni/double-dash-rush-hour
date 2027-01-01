/* Items: hits on the added karts, what they throw, and the blue shell that goes for the real leader. */
/* Items and pack B: B gets hit by the items stored in A's ItemObjMgr.
   In B, gITEMS is a decoy: only its collision list (+0x2c, 17 words per kart) is filled here, KartGame::DoActionMgr reads it. */
#include "core.h"
#define TRACE(...) ((void)0)   /* put OSReport to see each scenery contact */
u32 gameState(void *ctrl, int i);                        GAME(gameState, 0x802b15b8)
void bodyPos(void *ctrl, int i, f32 *p);              GAME(bodyPos, 0x802b1284)
f32 *bodyMtx(int i);                                  GAME(bodyMtx, 0x80225804)
void vanish(void *item, int effect);              GAME(vanish, 0x802145f4)
void shockSound(void *item, int i);                      GAME(shockSound, 0x80219f8c)
void *spawn(void *mgr, u32 kind, f32 *p, f32 *v);GAME(spawn, 0x8020926c)
int getStatus2Kart(int player);                        /* digits.c: this player's kart */
#define VIRTUAL(o, n) PTR(PTR(o, 0), n)
/* ItemObj: +0x7c kind, +0x118 state, +0x120 owner, +0x134 karts hit, +0x138 hittable karts, +0x140 reaction.
   Both masks are indexed by kart: B takes bits 8 to 11 (the game sets them to 1 everywhere except the thrower). */
/* ponytail: 24 slots for items and 8 for scenery; beyond that, two karts share a slot and one may pass through right after the other. */
#define SLOT(k) (0x100u << (k) % 24)
#define BIT(i) SLOT(pq->first + (i))

/* Kart collision sphere, like GeographyObjManager::calc: tables per kart model (radius, up, forward). */
static f32 sphere(int i, f32 *p) {
    u32 k = 4 * U32(PTR(infoB, 0x30 + 0x18 * i), 0); f32 *m = bodyMtx(i), h = F32(0x8035d908, k), a = F32(0x8035d95c, k);
    bodyPos(bCtrl, i, p); for (int j = 0; j < 3; j++) p[j] += m[4 * j + 1] * h + m[4 * j + 2] * a;
    return F32(0x8035d8b4, k);
}

static void itemShocks(char *mgr) {
    EACH_PACK { clear(pq->items, sizeof pq->items); enterPack();
    for (int i = 0; i < NB; i++) {
        f32 p[3], r;
        if (!(gameState(bCtrl, i) & 0x2000)) continue;
        r = sphere(i, p);
        for (int k = 0; k < 16; k++) for (void *l = PTR(mgr, 0x3e8 + 12 * k); l; l = PTR(l, 0xc)) {
            void *o = PTR(l, 0);
            if (!(U32(o, 0x138) & BIT(i)) || !((u8 (*)(void *, int, f32 *, f32))VIRTUAL(o, 0xc0))(o, i, p, r)) continue;
            PTR(pq->items, 0x44 * i + 4 * U32(o, 0x140)) = o; U32(o, 0x134) |= BIT(i);
            /* the bomb keeps the kart number to stick the explosion to it: -1 = on the spot */
            int finished = ((u8 (*)(void *, int))VIRTUAL(o, 0xb0))(o, U32(o, 0x7c) == 8 ? -1 : i) & 0xff;
            if (U32(o, 0x7c) == 15) U32(o, 0x31c) = 8 + pq->first + i;   /* the fake item box too, and its red sparks follow that kart on each frame: global number, read by touchPosition */
            shockSound(o, i);
            OSReport("[12] objet genre %d etat %d touche B%d, reaction %d, disparait %d\n", U32(o, 0x7c), U32(o, 0x118), pq->first + i, U32(o, 0x140), finished);
            if (finished) { leavePack(); vanish(o, 1); enterPack(); }
        }
    }
    leavePack(); }
}

/* ItemFakeItemBox::doDisappear: where the red sparks are. With the number within the pack, they went to the game's kart of the same number: the player, as soon as the 9th or the 17th took a fake item box. */
static Pack *packOf(int k);
void kartPosition(int k, f32 *p);                         GAME(kartPosition, 0x8022581c)     /* ObjUtility::getKartPos, reads gRCM */
//@bl 0x8021ca10 touchPosition
void touchPosition(int k, f32 *p) {
    if (k < 8 || !active) { kartPosition(k & 7, p); return; }
    Pack *q = packOf(k); void *r = gRCM; gRCM = q->rcm; kartPosition(k - 8 - q->first, p); gRCM = r;
}

/* First kart of ItemObjMgr::calc's collision loop: the lists are clean, the items have not moved yet. */
//@bl 0x8020a7ec beforeHitsA
u32 beforeHitsA(void *ctrl, int i) { if (!i && packsReady()) itemShocks(gITEMS); return gameState(ctrl, i); }

/* Game functions whose entry we replace: the original stays callable (first instruction replayed). */
#define ORIGINAL(name, restOf, word) __asm__(".globl " #name "\n" #name ": .long " #word "\n b " #restOf "\n");

/* RivalBodyCtrl: is this kart really on the line the AI aims for? Only RivalItemCtrl asks, before throwing. Held on our trajectory, it is far from it: it kept its item for 6 seconds, the fallback delay, and missed the next box. */
int rowGame(void *ctrl, f32 threshold);
ORIGINAL(rowGame, rowRest, 0x9421ffe0) GAME(rowRest, 0x80243e5c)
//@b 0x80243e58 onItsLine
int onItsLine(void *ctrl, f32 threshold) { return (following && !online) || rowGame(ctrl, threshold); }

/* KartGame::ItemWatchMan rewards the thrower: its number (A, or -1 if there is none) does not exist in B. */
void watcherGame(void *, void *);
ORIGINAL(watcherGame, watcherRest, 0x9421ffe0) GAME(watcherRest, 0x802aebf4)
//@b 0x802aebf0 watcher
void watcher(void *game, void *o) { itemHit(game, o); if (!active || (!dansB && o && U32(o, 0x120) < 8)) watcherGame(game, o); }

/* Lightning: MakeThunder strikes all karts of the KartCtrl except the thrower; an empty body serves as thrower for the other pack. */
void lightningGame(void *); GAME(lightningGame, 0x802c7e6c)
static u32 emptyBody[0x5b8 / 4]; static void *noThrower = emptyBody;
//@bl 0x802af230 lightning
//@bl 0x802bcc9c lightning
void lightning(void *t) {
    lightningGame(t);
    if (packsReady()) { EACH_PACK { enterPack(); lightningGame(&noThrower); leavePack(); } OSReport("[12] eclair de A sur B\n"); }
    else if (dansB) { leavePack(); lightningGame(&noThrower); enterPack(); OSReport("[12] eclair de B sur A\n"); }
}

/* Blue shell (ItemFlyTurtle): the game targets the leader of the 8 karts of gRCM; here, the leader of all.
   Game fields: +0x2c8 stage (0 leaves the kart, 1 follows the track and picks its target on each frame, 2 to 4 target locked), +0x2cc target (with us 8 and above: added kart),
   +0x348 karts already finished, +0x34c frozen choice (non-zero, find1StKartNo does nothing: 1 = choice made here, 2 = frozen), +0x350 LapChecker. */
#ifdef TEST_BLUE /* test: a blue shell given back to the player as soon as he has nothing left, always for the best added kart */
#define MARGIN 100.0f
u8 give(void *mgr, u32 kind, u32 kart, u32 character, int, int); GAME(give, 0x802090f0)
static void testBlue(char *mgr) {
    int k = getStatus2Kart(0); u32 t = U32(PTR(rcmA, 0x48 + 4 * k), 0x84);   /* player's race time, in ms: nothing before the start */
    if (t > 2000 && t < 3600000 && U32(rcmA, 0x24) % 300 == 0 && !U32(mgr, 0x2cc + 8 * k) && !U32(mgr, 0x2d0 + 8 * k)) give(mgr, 13, k, U8(PTR(gCTRL, 0xa0 + 4 * k), 0x5b2) ^ 1, 0, 0);
}
#else
#define MARGIN .001f        /* in laps, the length of a kart (130 to 280 units depending on the course): side by side with an added kart, the player is not targeted */
#define testBlue(mgr) ((void)0)
#endif
static Pack *packOf(int k) { Pack *q = packs; while (k - 8 >= q->first + q->n) q++; return q; }

/* Same rules as find1StKartNo (0x8023df1c), over all karts: first not finished; last finished if the thrower is that first; target kept if it has just finished and the next one is already behind the shell. */
static void aim(char *o) {
    void *head = 0, *end = 0; int arrived = 0, kHead = 0, kEnd = 0, already = U8(o, 0x34c); f32 m = -1e9f;
    if (already == 2) return;
    for (int k = 0; k < createdCount; k++) {
        Pack *q = k < 8 ? 0 : packOf(k); void *c = q ? PTR(q->rcm, 0x48 + 4 * (k - 8 - q->first)) : PTR(rcmA, 0x48 + 4 * k); f32 a = F32(c, 0x54) + (q ? MARGIN : 0);
        if (U8(c, 0x29)) { arrived++; if (!end || U32(c, 0x84) >= U32(end, 0x84)) { end = c; kEnd = k; } }
        else if (a > m) { m = a; head = c; kHead = k; }
    }
    U8(o, 0x34c) = 1;
    if (head && already && arrived > (int)U32(o, 0x348) && F32(PTR(o, 0x350), 8) > F32(head, 0x48)) U8(o, 0x34c) = 2;
    else if (head) U32(o, 0x2cc) = arrived && kHead == (int)U32(o, 0x120) ? kEnd : kHead;
    U32(o, 0x348) = arrived;
}

void blueShellGame(void *);
ORIGINAL(blueShellGame, blueShellRest, 0x9421fff0) GAME(blueShellRest, 0x8023d3f8)
//@b 0x8023d3f4 blueShell
void blueShell(char *o) {
    int stage = U32(o, 0x2c8), k;
    if (!packsReady() || !stage) { blueShellGame(o); return; }         /* stage 0: the shell follows its thrower, which is in A */
    if (stage == 1) aim(o);
    k = U32(o, 0x2cc);
    if (k < 8) blueShellGame(o);
    else { /* the game's code runs on the target's pack. Not enterPack(): its gITEMS decoy would lose the shell when it explodes */
        Pack *q = packOf(k); void *ctrl = gCTRL;
        gRCM = q->rcm; gCTRL = q->ctrl; U32(o, 0x2cc) = k - 8 - q->first;
        blueShellGame(o);
        gRCM = rcmA; gCTRL = ctrl; U32(o, 0x2cc) = k;
        if (U32(o, 0x2c8) == 4 && U32(o, 0x138) != -1u) U32(o, 0x138) = SLOT(k - 8);   /* the game has just put there the bit of A's kart of the same number */
    }
    if (stage == 1 && U32(o, 0x2c8) == 2) OSReport("[12] bleue du kart %d verrouille le kart %d, image %d\n", U32(o, 0x120) + 1, k + 1, U32(rcmA, 0x24));
}

/* Throws by the added karts, offline: the item is born through occurItem (nobody's property). Banana and fake item box stay where they fall; shells and bob-omb then go into the "released" state,
   with the added kart as thrower for the duration of initRelease, the only function that reads its body. */
void noShock(void *item);                            GAME(noShock, 0x80215e78)
f32 length(const f32 *);                             GAME(length, 0x800aa4a0)
void kartSpeed(int i, f32 *v);                       GAME(kartSpeed, 0x8022592c)
int givenStart(void *rcm);
enum { GREEN_SHELL = 0, RED = 2, BANANA = 3, BOMB = 8, FAKE = 15 };
#define FREE_COUNT(mgr, g) U32(mgr, 0x4f0 + 12 * (g) + 8)
#define MOVING(mgr, g) U32(mgr, 0x73c + 12 * (g) + 8)   /* thrown or dropped, per kind; +0x7fc: in total. Beyond 16, or the maximum of the kind, the game deletes the oldest: maybe the player's */
static int possible(char *mgr, int g) {                /* the reserve and the places on the track serve the game's 8 karts first */
    static const u8 MAX[] = {[GREEN_SHELL] = 4, [RED] = 3, [BANANA] = 7, [BOMB] = 1, [FAKE] = 4};
    return FREE_COUNT(mgr, g) >= (g == BOMB ? 2 : 3) && MOVING(mgr, g) < MAX[g] && U32(mgr, 0x804) < 11;
}

static void *throwItem(char *mgr, int i, int kind, const f32 *target) {
    int flies = kind != BANANA && kind != FAKE; f32 p[3], v[3] = {0, 0, 0}, d = flies ? 200 : -250;
    enterPack(); { f32 *m = bodyMtx(i); bodyPos(bCtrl, i, p); for (int j = 0; j < 3; j++) p[j] += m[4 * j + 2] * d + m[4 * j + 1] * 40; } leavePack();
    void *o = spawn(mgr, kind, p, v);
    if (!o || !flies) return o;
    U32(o, 0x118) = 2; U32(o, 0x11c) = 0; copy((char *)o + 0x144, (void *)0x8035fdb0, 12); noShock(o);
    U32(o, 0x120) = i; U8(o, 0x124) = 0;
    enterPack(); ((void (*)(void *))VIRTUAL(o, 0x58))(o); leavePack();
    U32(o, 0x120) = -1; U32(o, 0x138) = ~BIT(i);
    if (kind == GREEN_SHELL) { /* aiming: same speed, turned towards the targeted kart */
        f32 *u = &F32(o, 0x70), c[3] = {target[0] - p[0], 0, target[2] - p[2]}, k = length(u) / length(c); u[0] = c[0] * k; u[2] = c[2] * k;
    }
    if (kind == RED) for (int k = 0; k < 8; k++) if (U32(PTR(rcmA, 0x48 + 4 * k), 0x88) == 8) U32(o, 0x120) = k;   /* it looks, among the game's 8, for a kart ranked better than its thrower: we lend it to the last one */
    return o;
}

/* One chance to throw every DELAI frames per kart. A game kart ahead: green shell, sometimes red or bob-omb when badly placed. Behind: banana or fake item box. */
#define DELAY 600
static void throws(char *mgr) {
    if (!givenStart(rcmA)) { EACH_PACK for (int i = 0; i < NB; i++) pq->waiting[i] = DELAY + (pq->first + i) * 170 % 1200; return; }   /* not RaceMgr +0x18: it says true from the course intro on, and the wait stayed at -1: no throw at all in DDD */
    EACH_PACK
    for (int i = 0; i < NB; i++) {
        if (pq->waiting[i]) { pq->waiting[i]--; continue; }
        pq->waiting[i] = 30;
        f32 b[3], av[3], aimed[3]; int seen = 0, kind; u32 free;
        enterPack(); bodyPos(bCtrl, i, b); { f32 *m = bodyMtx(i); for (int j = 0; j < 3; j++) av[j] = m[4 * j + 2]; }
        free = (gameState(bCtrl, i) & 0x2000) && !U32(PTR(bCtrl, 0xa0 + 4 * i), 0x584); leavePack();
        if (!free) continue;
        for (int k = 0; k < 8; k++) {
            f32 a[3]; bodyPos(gCTRL, k, a);
            f32 x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2], d2 = x * x + z * z, s = x * av[0] + z * av[2];
            if (y > 400 || y < -400 || d2 > 3000.f * 3000.f || d2 < 300.f * 300.f) continue;
            if (s > 0 && s * s > .85f * d2) {   /* 22 degree cone; aims where the kart will be on arrival (shell: about 110 per frame) */
                seen = 1; f32 w[3], t[3] = {x, y, z}; t[0] = length(t) / 110; kartSpeed(k, w);
                for (int j = 0; j < 3; j++) aimed[j] = a[j] + w[j] * t[0];
                break;
            }
            if (s < 0 && s * s > .8f * d2) seen = -1;
        }
        if (!seen) continue;
        f32 self = F32(PTR(rcmB, 0x48 + 4 * i), 0x54); int ahead = 0; u32 h = (U32(rcmA, 0x24) * 31 + pq->first + i) * 0x9e3779b1u >> 16; h = h * 100 >> 16;
        for (int k = 0; k < createdCount; k++) { Pack *q = k < 8 ? 0 : packOf(k); ahead += F32(PTR(q ? (char *)q->rcm : (char *)rcmA, 0x48 + 4 * (q ? k - 8 - q->first : k)), 0x54) > self; }
        if (seen < 0) kind = h < 45 && possible(mgr, FAKE) ? FAKE : BANANA;
        else kind = h < 15 && ahead * 2 > createdCount && possible(mgr, BOMB) ? BOMB : h < 40 && ahead * 4 > createdCount && possible(mgr, RED) ? RED : GREEN_SHELL;
        if (!possible(mgr, kind)) continue;
        void *o = throwItem(mgr, i, kind, aimed);
        if (o) pq->waiting[i] = DELAY;
        OSReport("[12] B%d lance genre %d : %x, place %d, en piste %d\n", pq->first + i, kind, o, ahead + 1, U32(mgr, 0x804));
    }
}

#ifdef TEST_TRACE /* test: what the game's 8 karts let out of their hands (thrown, dropped, eaten or lost) */
static void heldCount(char *mgr) {
    static void *eu[16]; static u8 what[16];
    for (int i = 0; i < 16; i++) { void *o = PTR(mgr, 0x2cc + 4 * i); if (eu[i] && o != eu[i]) OSReport("[O] image %d kart %d genre %d\n", U32(rcmA, 0x24), i / 2 + 1, what[i]); eu[i] = o; if (o) what[i] = U32(o, 0x7c); }
}
#else
#define heldCount(mgr) ((void)0)
#endif

#ifdef TEST_FAKE /* test: every 400 frames, a fake item box falls in front of kart TEST_FAKE (9 and above) */
static void testFake(char *mgr) {
    Pack *q = packOf(TEST_FAKE - 1); char *k = PTR(q->ctrl, 0xa0 + 4 * (TEST_FAKE - 9 - q->first)); f32 p[3], v[3] = {0, 0, 0};
    if (!U8(PTR(rcmA, 0x18), 0x28) || U32(rcmA, 0x24) % 400 || !FREE_COUNT(mgr, 15)) return;
    for (int j = 0; j < 3; j++) p[j] = F32(k, 0x23c + 4 * j) + F32(k, 0x118 + 16 * j) * 350 + (j == 1) * 60;
    OSReport("[12] essai : faux cube devant le kart %d : %x\n", TEST_FAKE, spawn(mgr, 15, p, v));
}
#else
#define testFake(mgr) ((void)0)
#endif

void calcItems(void *);                               GAME(calcItems, 0x8020a540)
//@bl 0x80188c50 items
void items(void *mgr) { heldCount(mgr); if (packsReady() && !online) throws(mgr); if (packsReady()) { testBlue(mgr); testFake(mgr); } calcItems(mgr); }

/* Scenery: same walk as the end of GeographyObjManager::calc. Result kept apart: enterPack() copies it into decoyScenery.
   We neither call doKartColCallBack (+0x74) nor set bits 0 to 7: boxes and mushrooms ignore B, they only serve A. */
#define sceneryB (pq->scenery)
u8 touchScenery(void *o, f32 *p, f32 r, f32 *towards);     GAME(touchScenery, 0x801f720c)
void markTouched(void *o, int i);                    GAME(markTouched, 0x801f7440)
void forgetTouched(void *o, int i);                    GAME(forgetTouched, 0x801f7490)
void calcScenery(void *);                                GAME(calcScenery, 0x801f35d4)
/* A game AI held on its trajectory no longer steers towards the item boxes, and the field finds them broken: it played a third fewer items, half as many on Mushroom Bridge. With empty hands, less than 300 from a box, even broken, its roulette starts. */
u8 hasItem(void *ctrl, int i);                        GAME(hasItem, 0x802b16e4)      /* KartCtrl::CheckItem */
u8 canThrow(void *mgr, int i, u32 kind);             GAME(canThrow, 0x8020b5fc)     /* ItemObjMgr::IsAvailableRollingSlot */
void fireOne(void *mgr, int i, int);                    GAME(fireOne, 0x8020b7d0)        /* ItemObjMgr::startItemShuffleSingle */
static void pickUp(char *mgr) {
    static const u16 LISTS[] = {0x380, 0x350, 0x368};
    for (int i = 0; i < 8; i++) {
        char *k = PTR(gCTRL, 0xa0 + 4 * i); if (!heldAI(i) || U32(k, 0x584) || hasItem(gCTRL, i) || !canThrow(gITEMS, i, 1)) continue;
        for (int q = 0, done = 0; q < 3 && !done; q++) for (void *l = PTR(mgr, LISTS[q]); l && !done; l = PTR(l, 0xc)) {
            void *o = PTR(l, 0); u32 g = U32(o, 0x10c); f32 x = F32(o, 4) - F32(k, 0x23c), y = F32(o, 8) - F32(k, 0x240), z = F32(o, 12) - F32(k, 0x244);
            if ((g == 1 || g == 12) && x * x + y * y + z * z < 300.f * 300.f) { fireOne(gITEMS, i, 0); done = 1; }
        }
    }
}
/* Game rule (ObjUtility, 0x80225f04): more than 7000 from any player, an AI kart goes through whatever rolls or moves (lists 0x350 and 0x368). Without it, the added karts got mown down by the cars far from everybody. */
static int far(const f32 *p) {
    for (int q = 0; q < S16(PTR(rcmA, 0x38), 0x20); q++) {
        f32 *j = &F32(PTR(rcmA, 0x48 + 4 * getStatus2Kart(q)), 0x5c), x = j[0] - p[0], y = j[1] - p[1], z = j[2] - p[2];
        if (x * x + y * y + z * z <= 7000.f * 7000.f) return 0;
    }
    return 1;
}
//@bl 0x80188af0 scenery
void scenery(char *mgr) {
    static const u16 LISTS[] = {0x380, 0x350, 0x368};
    calcScenery(mgr); if (following && !online && givenStart(rcmA)) pickUp(mgr);
    if (!packsReady() || online) return; /* online: neither throws nor scenery, the other screen would not know */
    EACH_PACK { clear(sceneryB, sizeof sceneryB); enterPack();
    for (int i = 0; i < NB; i++) {
        f32 p[3], r, *towards = &F32(sceneryB, 0x2c8 + 12 * i);
        if (!(gameState(bCtrl, i) & 0x2000)) continue;
        r = sphere(i, p);
        for (int k = 0, n = far(p) ? 1 : 3; k < n; k++) for (void *l = PTR(mgr, LISTS[k]); l; l = PTR(l, 0xc)) {
            void *o = PTR(l, 0);
            if (!(U32(o, 0xf0) & 0x100u << i) || U16(o, 0x11c) & 0x80) continue;
            if (!touchScenery(o, p, r, towards)) { forgetTouched(o, 8 + i); continue; }
            markTouched(o, 8 + i);
            F32(sceneryB, 0x2a8 + 4 * i) = length(towards);
            void **c = &PTR(sceneryB, 0x28 + 0x50 * i + 4 * U32(o, 0x58)); *c = o;
            TRACE("[12] decor %x reaction %d touche B%d\n", U32(o, 0x10c), U32(o, 0x58), i);
        }
    }
    leavePack(); }
}

/* Crushed by a Thwomp (KartDossin): the kart stays stuck until the Thwomp has raised the flag of its number, after its getReleaseFrame frames (100).
   The Thwomp only counts for the game's 8 karts: an added kart stayed crushed forever. We count here, in +0x16, free at this stage. */
u8 testFlag(void *o, int i);                         GAME(testFlag, 0x801f74b8)    /* GeographyObj::tstUserFlg1 */
//@bl 0x802c3360 release
u32 release(void *o, int i) {
    if (!dansB) return testFlag(o, i);
    return ++U16(PTR(PTR(gCTRL, 0xa0 + 4 * i), 0xbc), 0x16) > ((int (*)(void *))VIRTUAL(o, 0x8c))(o);
}

/* Trace: who of A gets hit by an item without owner (so from B, or from the scenery). */
//@bl 0x8020a928 recordShockA
void recordShockGame(void *, void **, int); GAME(recordShockGame, 0x8020ae50)
void recordShockA(void *mgr, void **l, int i) {
    void *o = PTR(*l, 0); if (U32(o, 0x120) == -1u) OSReport("[12] objet de B genre %d etat %d touche A%d\n", U32(o, 0x7c), U32(o, 0x118), i);
    recordShockGame(mgr, l, i);
}
