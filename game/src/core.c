/* The heart of the mod: runs the game several times, 8 karts at a time, and makes one race of it. */
#include "core.h"

u8 dansB;
u8 active;
void *rcmA;
#ifndef DDD
Pack packs[MAX_PACKS];
#endif
Pack *pq = packs; int nPacks, kartCount = KARTS, createdCount;
u32 timeB; static u32 startB;
static void *aCtrl, *aFeel, *aItems, *aScenery;
/* Decoys: the arrays of scenery objects and collisions are indexed by kart number, B must not read those of A. */
static u32 decoyItems[0x828 / 4], decoyScenery[0x4a4 / 4], emptyDraw[8];
static u32 image, shocks;
extern u8 shownRank[8];
u8 trueRank[8];                       /* 1 to KARTS, shown by digits.c; shownRank stops at 8 for the game */
static int views;                      /* 1 player, or 2 in split screen */

void clear(void *d, u32 n) { u32 *a = d; for (n >>= 2; n; n--) *a++ = 0; }
void copy(void *d, const void *s, u32 n) { u32 *a = d; const u32 *b = s; for (n >>= 2; n; n--) *a++ = *b++; }
static void swapRivals(void) {
    static const struct { u32 *p; u32 n; } P[] = { {(u32 *)0x803d2b94, 0x12c / 4}, {(u32 *)0x803d42d4, 4}, {(u32 *)0x803d4328, 4}, {(u32 *)0x803d5f48, 6} };
    u32 *s = rival;
    for (int i = 0; i < 4; i++) for (u32 k = 0; k < P[i].n; k++, s++) { u32 t = *s; *s = P[i].p[k]; P[i].p[k] = t; }
}
void enterPack(void) {
    startB = tb();
    copy(rcmB, rcmA, 0x1c); copy((char *)rcmB + 0x20, (char *)rcmA + 0x20, 0x18); copy((char *)rcmB + 0x3c, (char *)rcmA + 0x3c, 0x0c);
    aCtrl = gCTRL; aFeel = gFEEL; aItems = gITEMS; aScenery = gSCENERY;
    copy(decoyScenery, aScenery, 0x4a4); copy((char *)decoyScenery + 0x28, (char *)pq->scenery + 0x28, 0x328); copy((char *)decoyItems + 0x2c, pq->items, sizeof pq->items);
    gRCM = rcmB; gCTRL = bCtrl; gFEEL = bFeel; gITEMS = decoyItems; gSCENERY = decoyScenery; swapRivals(); hideNetwork(); dansB = 1;
    if (bCtrl) U32(bCtrl, 0x224) = U32(aCtrl, 0x224); /* start and pause */
}
void leavePack(void) { bFeel = gFEEL; gRCM = rcmA; gCTRL = aCtrl; gFEEL = aFeel; gITEMS = aItems; gSCENERY = aScenery; swapRivals(); restoreNetwork(); dansB = 0; timeB += tb() - startB; }
int packsReady(void) { return active && gRCM == rcmA && !dansB; }

static void createPack(void *rcm);
static void create(void *rcm) {
    void *info = PTR(rcm, 0x38); int remaining = (ONLINE ? onlineCount : kartCount) - 8; views = S16(info, 0x20);
    active = 0; nPacks = 0; createdCount = 8; pageNo = 0;
#ifdef DDD
    following = 0; online = ONLINE;
#endif
    OSReport("[12] course : %d karts, %d camera, place libre %d Ko\n", S16(info, 0x1c), views, freeSpace(PTR(rcm, 0x28)) >> 10);
    if (S16(info, 0x1c) != 8 || views < 1 || views > 2) return;
    rcmA = rcm;
#ifdef DDD /* offline: only in 150, Grand Prix or fan courses, which run as VS with 8 karts (RaceInfo: mode, engine class, title screen demo), even with 8 karts; without a trajectory, the game's AI */
    if (!online && levelOf >= 0 && (U32(info, 8) == 2 || U32(info, 8) == 3) && U32(info, 0x10) == 2 && !U32(info, 0x28)) followReady(levelOf);
    else if (!online) gridLap();
#endif
    if (remaining <= 0) return;
#ifdef DDD
    if (online && !followReady(onlineLevel)) return;
#endif
    prepareDigits();
    u32 t0 = tb(); beginCast(info); garage(1);
    for (pq = packs; remaining > 0 && pq < packs + MAX_PACKS; pq++) {
        NB = remaining < PER_PACK ? remaining : PER_PACK; pq->first = createdCount - 8;
        if (freeSpace(PTR(rcm, 0x28)) < 1024 * (1024 + 340 * NB)) { OSReport("[12] plus de place : arret a %d karts\n", createdCount); break; }
        createPack(rcm); remaining -= NB; createdCount += NB; nPacks++;
        OSReport("[12] paquet %d cree : %d karts, libre %d Ko\n", nPacks, createdCount, freeSpace(PTR(rcm, 0x28)) >> 10);
    }
    garage(0); pq = packs; active = nPacks > 0; OSReport("[12] %d karts crees en %d us\n", createdCount - 8, (tb() - t0) * 2 / 81);
}
static void createPack(void *rcm) {
    void *info = PTR(rcm, 0x38); int i;
    bCtrl = bFeel = 0;
    copy(infoB, info, 0x2a0); S16(infoB, 0x1c) = NB; S16(infoB, 0x1e) = 0; S16(infoB, 0x110) = S16(infoB, 0x112) = -1;
    for (i = 0; i < 8; i++) { S16(infoB, 0xf0 + 2 * i) = i; S16(infoB, 0x100 + 2 * i) = 0; }
    for (i = 0; i < NB; i++) nextCharacter((char *)infoB + 0x30 + 0x18 * i); /* cast.c */
    copy(rcmB, rcm, 0x100); PTR(rcmB, 0x38) = infoB;
    for (i = 0; i < 8; i++) U32(rcmB, 0x48 + 4 * i) = U32(rcmB, 0x68 + 4 * i) = 0;
    void *rdA = PTR(rcm, 0x1c); copy(drawerB, rdA, 0x64); U32(drawerB, 0x40) = NB; PTR(rcmB, 0x1c) = drawerB;
    copy(rival, (void *)0x803d2b94, 0); for (i = 0; i < 0x164 / 4; i++) rival[i] = 0;
    { u32 *s = rival; const u32 *q[4] = {(u32 *)0x803d2b94, (u32 *)0x803d42d4, (u32 *)0x803d4328, (u32 *)0x803d5f48}; const int n[4] = {0x12c / 4, 4, 4, 6}; for (i = 0; i < 4; i++) for (int k = 0; k < n[i]; k++) *s++ = q[i][k]; }
    clear(pq->scenery, sizeof pq->scenery); clear(pq->items, sizeof pq->items); for (i = 0; i < 8; i++) pq->waiting[i] = -1; /* no throw before the countdown: the item reserve is not ready yet */
    clear(decoyItems, sizeof decoyItems); for (i = 0; i < 16; i++) { PTR(decoyItems, 0x35c + 4 * i) = emptyDraw; U32(decoyItems, 0x24c + 8 * i) = 0x10; }
    enterPack(); U32(0x803d5f58, 0) = 0; gFEEL = 0; U8(gDRIVERS, 0x7f4) = 0; loadNecks(G(0x803d5ee8));
    kd = allocate(NB * 0x178); PTR(drawerB, 0x44) = kd; char *kdA = PTR(rdA, 0x44);
    for (i = 0; i < NB; i++) { ctKartDrawer(kd + i * 0x178); createDrawer(kd + i * 0x178, i, views, U16(kdA, 0x1a), 0); }
    for (i = 0; i < NB; i++) {
        char *k = (char *)infoB + 0x30 + 0x18 * i;
        PTR(rcmB, 0x48 + 4 * i) = ctChecker(allocate(0xc0), i, k, S16(PTR(rcm, 0x44), 0x50e), S16(rcm, 0x2e));
        PTR(rcmB, 0x68 + 4 * i) = ctLoader(allocate(0xb7c), i, k, U16(kdA, 0x1a), 0, 0);
    }
    S16(infoB, 0x20) = 0; bCtrl = makeKartCtrl(); clear(bCtrl, 0x230);
    { u16 listed = U16(0x803d54f0, 0); DynamicsInit(bCtrl, U8(0x803d5618, 0)); U16(0x803d54f0, 0) = listed; }
    for (i = 0; i < NB; i++) { /* the game's silent mode, the one used for ghosts */
        void *sound = PTR(PTR(bCtrl, 0x1a0 + 4 * i), 0), *body = PTR(bCtrl, 0xa0 + 4 * i); U8(sound, 0x66) = 2;
        for (int k = 0; k < 2; k++) PTR(PTR(PTR(body, 0x18 + 4 * k), 0x6c0), 0x7c) = sound;
    }
    S16(infoB, 0x20) = views;
    copy((char *)bCtrl + 0x200, (char *)aCtrl + 0x200, 0x10);
    PSMTXIdentity((void *)0x803b6db0); createKartModel(rcmB);
    for (i = 0; i < NB; i++) copy(kd + i * 0x178 + 0x30, kdA + 0x178 + 0x30, 0x10);
    leavePack();
}

/* End of race: the added karts go just before the game's race heap. Later, their destructors would break the next race, already loaded. */
void clearTags(void *debug);              GAME(clearTags, 0x80189bb8)
//@bl 0x80188ffc raceEnd
void raceEnd(void *debug) { active = 0; nPacks = 0; heapDone(); clearTags(debug); } /* in ~RaceMgr: DDD replaces ~RaceApp */

//@bl 0x80186f7c afterLights
void afterLights(void *rcm) { createLight(rcm); heapForB(rcm); create(rcm); releaseHeap(rcm); }

//@bl 0x8018806c afterReset
void afterReset(void) {
    RivalReset(); if (!packsReady()) return;
    EACH_PACK { enterPack(); for (int i = 0; i < NB; i++) { resetChecker(PTR(rcmB, 0x48 + 4 * i)); resetLoader(PTR(rcmB, 0x68 + 4 * i)); }
    S16(infoB, 0x20) = 0; DynamicsReset(bCtrl); S16(infoB, 0x20) = views;
    for (int i = 0; i < NB; i++) resetDrawer(kd + i * 0x178);
    RivalReset(); leavePack(); }
    OSReport("[12] reset B ok\n");
}

//@bl 0x80188aac afterDynamics
void afterDynamics(void) {
    if (!packsReady()) return;
    EACH_PACK { enterPack(); DynamicsStage1(bCtrl); if (following) follow(); S16(infoB, 0x20) = 0; DynamicsStage2(bCtrl); S16(infoB, 0x20) = views; DoLod(bCtrl); leavePack(); }
}

void setForceGoal(void *);                  GAME(setForceGoal, 0x80185928)
static int ahead(void *a, void *b) {
    int fa = U8(a, 0x29), fb = U8(b, 0x29);
    if (fa != fb) return fa;
    return fa ? U32(a, 0x84) < U32(b, 0x84) : F32(a, 0x54) > F32(b, 0x54);
}
static void rankKarts(void) {
    for (int i = 0; i < 8; i++) {
        void *self = PTR(rcmA, 0x48 + 4 * i); int n = self ? U32(self, 0x88) : 1;
        if (self) EACH_PACK for (int k = 0; k < NB; k++) n += ahead(PTR(rcmB, 0x48 + 4 * k), self);
#ifdef TEST_RANK
        int testRank(int); n = testRank(i);
#endif
        trueRank[i] = n; shownRank[i] = n > 8 ? 8 : n;
    }
}

//@bl 0x80188a30 ranks
void ranks(void *rcm) {
    checkRank(rcm); image++;
#ifdef TEST_END /* test: the player crosses the line right away, to check how races chain; =2: as soon as the 7 others have finished; =n: just after the (n-1)th of all, so nth */
    { void *self = PTR(rcm, 0x48); int waits = TEST_END == 2, n = TEST_END - 1; for (int i = 1; i < 8; i++) { int a = U8(PTR(rcm, 0x48 + 4 * i), 0x29); waits &= 1; if (TEST_END == 2 && !a) waits |= 2; n -= a; }
      if (packsReady()) EACH_PACK for (int i = 0; i < NB; i++) n -= U8(PTR(rcmB, 0x48 + 4 * i), 0x29);
      if (!(TEST_END == 2 ? waits & 2 : TEST_END > 2 && n > 0) && !U8(self, 0x29) && U32(self, 0x84) > 2000 && U32(self, 0x84) < (TEST_END > 1 ? 3500000 : 20000)) { u32 t = U32(self, 0x84); setForceGoal(self); if (TEST_END > 2) U32(self, 0x84) = t; } }
    if (image % 600 == 0) OSReport("[12] essai fin, image %d, karts en plus %d\n", image, active);
#endif
    if (!packsReady() || following) return;
    EACH_PACK { enterPack(); if (U8(PTR(rcm, 0x18), 0x28)) checkKart(rcmB); checkRank(rcmB); leavePack(); }
    rankKarts();
    if (image % 120 == 0) OSReport("[12] chocs croises %d, rang joueur %d\n", shocks, trueRank[0]);
    report();
}

#ifdef TEST_TRACE /* test: state of the game's karts every TEST_TRACE frames, of the added karts ten times less often */
int givenStart(void *rcm);
static void trace(void *rcm, void *ctrl, int n, int first) {
    for (int i = 0; i < n; i++) { char *k = PTR(ctrl, 0xa0 + 4 * i), *c = PTR(rcm, 0x48 + 4 * i);   /* frame, GO, kart, x y z, heading, speed, crash, progress, finished, ms, rank, uprightness (1000: flat, 0: on its side), nose up, wheels on the ground, car state */
        OSReport("[T] %d %d %d %d %d %d %d %d %d %x %d %d %d %d %d %d %d %x\n", U32(rcmA, 0x24), givenStart(rcmA), 1 + first + i, (int)F32(k, 0x23c), (int)F32(k, 0x240), (int)F32(k, 0x244), (int)(F32(k, 0x118) * 1000), (int)(F32(k, 0x138) * 1000),
            (int)F32(k, 0x448), U32(k, 0x584), (int)(F32(c, 0x54) * 10000), U8(c, 0x29), U32(c, 0x84), U32(c, 0x88), (int)(F32(k, 0x124) * 1000), (int)(F32(k, 0x128) * 1000), U32(k, 0x5a4), U32(k, 0x574)); }
}
#define TRACER(rcm) { u32 t = U32(rcm, 0x24); rcmA = rcm; if (t % TEST_TRACE == 0) trace(rcm, gCTRL, 8, 0); if (packsReady() && t % (10 * TEST_TRACE) == 0) EACH_PACK trace(rcmB, bCtrl, NB, 8 + pq->first); }
#else
#define TRACER(rcm)
#endif

/* Karts that follow the trajectories: same work, on each simulated frame (online, DDD no longer calls calcRace). */
//@bl 0x80188b10 followRanks
void followRanks(void *rcm) {
    checkKart(rcm); TRACER(rcm) if (!following) return;
    if (packsReady()) { EACH_PACK { enterPack(); checkKart(rcmB); checkRank(rcmB); leavePack(); } rankKarts(); if (online) clampA(); report(); }
    followReport();
}

//@bl 0x80188bdc beforeUpdate
void beforeUpdate(void) { if (packsReady()) EACH_PACK { enterPack(); for (int i = 0; i < NB; i++) updateDrawer(kd + i * 0x178); leavePack(); } }
//@word 0x801a01fc 0x7fe4fb78
//@bl 0x801a0200 drawKartTypes
void drawKartTypes(void *r, u32 view) { if (packsReady()) EACH_PACK { enterPack(); for (int i = 0; i < NB; i++) drawKart(kd + i * 0x178, view, 1); leavePack(); } }
//@word 0x801a02d8 0x7fe4fb78
//@bl 0x801a02dc drawDrivers
void drawDrivers(void *r, u32 view) { if (packsReady()) EACH_PACK { enterPack(); for (int i = 0; i < NB; i++) drawDriver(kd + i * 0x178, view, 1); leavePack(); } }
//@bl 0x801a0b64 hookPass2
__asm__(".globl hookPass2\nhookPass2: mr 4, 31\n b secondPass\n");
void secondPass(void *j3d, u32 view) {
    if (packsReady()) EACH_PACK { enterPack(); for (int i = 0; i < NB; i++) { drawKart(kd + i * 0x178, view, 2); drawDriver(kd + i * 0x178, view, 2); } leavePack(); }
    reinitGX(j3d);
}

//@bl 0x80235c50 rivalItems
void rivalItems(void *p) { if (!dansB) doItemCtrl(p); }

//@bl 0x8029db6c origin
//@bl 0x802aae00 origin
//@bl 0x802beb34 origin
void origin(void *rcm, f32 *pos, f32 *dir, int n) {
    if (dansB) placeOnGrid(rcm, pos, dir, n); else getStartPoint(rcm, pos, dir, n);
}

/* Effects indexed by kart number: immediate return during pack B, otherwise they would show on the karts of A. */
#define GUARD(name, adr, restOf, word) __asm__(".globl " #name "\n" #name ": lis 12, dansB@ha\n lbz 12, dansB@l(12)\n cmpwi 12, 0\n bne 1f\n .long " #word "\n b " #restOf "\n1: li 3, 0\n blr\n");
//@b 0x8022c340 guard0
GUARD(guard0, 0x8022c340, rest0, 0x9421ffe0) GAME(rest0, 0x8022c344)
//@b 0x8022c410 guard1
GUARD(guard1, 0x8022c410, rest1, 0x9421ffd0) GAME(rest1, 0x8022c414)
//@b 0x8022c580 guard2
GUARD(guard2, 0x8022c580, rest2, 0x9421ffd0) GAME(rest2, 0x8022c584)
//@b 0x8022c818 guard3
GUARD(guard3, 0x8022c818, rest3, 0x1c830038) GAME(rest3, 0x8022c81c)
//@b 0x8022c138 guard4
GUARD(guard4, 0x8022c138, rest4, 0x9421fff0) GAME(rest4, 0x8022c13c)
//@b 0x8022c18c guard5
GUARD(guard5, 0x8022c18c, rest5, 0x9421ffe0) GAME(rest5, 0x8022c190)
//@b 0x8021ed68 guard6
GUARD(guard6, 0x8021ed68, rest6, 0x9421ffe0) GAME(rest6, 0x8021ed6c)
//@b 0x8021ee0c guard7
GUARD(guard7, 0x8021ee0c, rest7, 0x9421ffe0) GAME(rest7, 0x8021ee10)
//@b 0x8020646c guard8
GUARD(guard8, 0x8020646c, rest8, 0x9421ffd0) GAME(rest8, 0x80206470)
//@b 0x80206588 guard9
GUARD(guard9, 0x80206588, rest9, 0x80c31380) GAME(rest9, 0x8020658c)

/* Collisions between the two packs. The game reads the karts back through mCtrl[mMynum]: we give it a KartCtrl with two slots. */
int CheckBodyHit(void *, void *, void *);  GAME(CheckBodyHit, 0x8029c528)
static u32 ctrlPair[0x230 / 4];
static void fillSlot(int c, void *ctrl, int k) {
    static const u16 plain[] = {0x00, 0x60, 0x80, 0xa0, 0x180, 0x1a0, 0x1c0, 0x1e0};
    for (u32 i = 0; i < sizeof plain / 2; i++) U32(ctrlPair, plain[i] + 4 * c) = U32(ctrl, plain[i] + 4 * k);
    copy((char *)ctrlPair + 0x20 + 8 * c, (char *)ctrl + 0x20 + 8 * k, 8);
    copy((char *)ctrlPair + 0xc0 + 16 * c, (char *)ctrl + 0xc0 + 16 * k, 16);
    copy((char *)ctrlPair + 0x140 + 8 * c, (char *)ctrl + 0x140 + 8 * k, 8);
}
static void cross(void *self, int nSelf, void *other, int nOther, int first) { /* premier: number of its first kart, if it is a pack */
    u8 before = dansB; void *ctrl = gCTRL;
    U32(ctrlPair, 0x22c) = 2; U32(ctrlPair, 0x224) = U32(ctrl, 0x224);
    for (int i = 0; i < nSelf; i++) for (int j = 0; j < nOther; j++) {
        void *a = PTR(self, 0xa0 + 4 * i), *b = PTR(other, 0xa0 + 4 * j);
        f32 x = F32(a, 0x23c) - F32(b, 0x23c), y = F32(a, 0x240) - F32(b, 0x240), z = F32(a, 0x244) - F32(b, 0x244);
        if (x * x + y * y + z * z > 500.0f * 500.0f) continue;
        u8 na = U8(a, 0x5b3), nb = U8(b, 0x5b3); u32 flight[2] = {U32(a, 0x5b8), U32(a, 0x5bc)};
        fillSlot(0, self, i); fillSlot(1, other, j); U8(a, 0x5b3) = 0; U8(b, 0x5b3) = 1; gCTRL = ctrlPair; dansB = 1;
        if (CheckBodyHit(a, a, b)) { shocks++; if (before && other == aCtrl) onShock(pq->first + i); else if (!before) onShock(first + j); }
        gCTRL = ctrl; dansB = before; U8(a, 0x5b3) = na; U8(b, 0x5b3) = nb; U32(a, 0x5b8) = flight[0]; U32(a, 0x5bc) = flight[1];
    }
}

/* After the collisions of each pack, before the karts move (Stage1). */
//@b 0x802a00dc hookShocks
void crossShocks(void) {
    int b = dansB; if (!b && !packsReady()) return;
    if (b) cross(bCtrl, NB, aCtrl, 8, 0);
    for (Pack *q = packs; q < packs + nPacks; q++) if (!b || q != pq) cross(b ? bCtrl : gCTRL, b ? NB : 8, q->ctrl, q->n, q->first);
}
__asm__(".globl hookShocks\nhookShocks: bl crossShocks\n li 24, 0\n b restShocks\n"); GAME(restShocks, 0x802a00e0)

/* Player position among the 12 (the game has only 8 digits on screen: beyond that, 8 is shown). */
//@bl! 0x8014adc8 hookRank
u8 shownRank[8];
__asm__(".globl hookRank\nhookRank: stwu 1, -16(1)\n stw 12, 8(1)\n mfcr 0\n stw 0, 12(1)\n lwz 0, 0x88(3)\n lis 12, active@ha\n lbz 12, active@l(12)\n cmpwi 12, 0\n beq 1f\n"
    " lha 0, 2(3)\n lis 12, shownRank@ha\n addi 12, 12, shownRank@l\n lbzx 0, 12, 0\n1: lwz 12, 12(1)\n mtcrf 0xff, 12\n lwz 12, 8(1)\n addi 1, 1, 16\n blr\n"); /* without added karts: the game's rank, as is */

/* Item draw. The game's rank only counts the 8 karts of A: a 5th out of 24 could be served like a 5th out of 8, blue shell included.
   Online, the server draws: DDD sends it this rank - 1 (RaceClient::write, only caller of KartChecker::rank), which it uses for nothing else. */
//@ddd 0x803135a0 drawRank
int drawRank(void *checker) { return active ? itemRow(trueRank[S16(checker, 2)], createdCount) + 1 : U32(checker, 0x88); }
/* Offline, player and AI: slotItem reads the rank in the middle of its computations, we lend it for the duration of the draw. No longer: the blue shell looks for rank 1 right after. */
u32 slotItem(void *, u32 kart, u32 character); GAME(slotItem, 0x8020c9b8)
//@bl 0x8020b034 itemDraw
u32 itemDraw(void *mgr, u32 kart, u32 character) {
    void *c = PTR(gRCM, 0x48 + 4 * kart); u32 real = U32(c, 0x88), item;
    U32(c, 0x88) = drawRank(c); item = slotItem(mgr, kart, character);
    if (active) OSReport("[12] tirage : kart %d, place %d sur %d, ligne %d, objet %d\n", kart, trueRank[kart], createdCount, U32(c, 0x88) - 1, item);
    U32(c, 0x88) = real; return item;
}

#ifdef TEST_RACE /* test: forces the course (ECourseID) and the 150 class: in 50, Luigi Circuit has a wall in the middle */
//@test TEST_RACE b 0x801cebac testRace
#define TEXT(x) TEXT2(x)
#define TEXT2(x) #x
__asm__(".globl testRace\ntestRace: lis 5, 0x803c\n li 0, 2\n stw 0, -0x4d74(5)\n li 3, " TEXT(TEST_RACE) "\n li 4, 2\n .long 0x9421fff0\n b raceRest\n"); GAME(raceRest, 0x801cebb0)
#endif

#ifdef TEST_DUO /* test: forces two players in split screen */
void *ctRaceMgr(void *, void *info);       GAME(ctRaceMgr, 0x80186824)
//@test TEST_DUO bl 0x801cd724 forceDuo
void *forceDuo(void *r, void *info) { if (S16(info, 0x1c) == 8 && !U32(info, 0x28)) { S16(info, 0x1e) = S16(info, 0x20) = S16(info, 0x22) = 2; S16(info, 0x114) = 0; S16(info, 0x116) = 1; S16(info, 0x110) = S16(info, 0x112) = -1; U32(info, 0x4c) = U32(info, 0x34); } return ctRaceMgr(r, info); }
#endif
