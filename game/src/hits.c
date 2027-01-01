/* Online: tells the server which bot the player has just hit. */
/* Online: tells the server which bot a LOCAL kart has just hit. DDD's protocol already has the fields (hit_counter, hit_kind, hit_kart), left at 0.
   Only the Mac whose kart threw the item, or rammed, reports it: never twice the same hit. */
#include "core.h"
#ifdef DDD
#define RACE_CLIENT G(0x8080fd50)                    /* RaceClient::s_instance */
#define ONLINE_KART(i) ((u8 *)0x8080fbf8 + 0x98 + 16 * (i))  /* OnlineInfo::m_karts: +0 local, +3 name */
#define NUMBER(body) U8(body, 0x5b3)
/* Kind sent: the low 4 bits give the crash (KartBody +0x584: 1 spin, 4 flip, 5 barrel roll, 6 explosion, 7 half turn), the high ones the item. */
enum { TUMBLE = 4, BUMP = 15, MUSHROOM = 5, STAR = 6 };

static struct { u8 kind, kart; } hits[16];
static u16 recorded, shown;                             /* hits recorded by the game, then shown to the server one by one */
static u8 holding;

int bot(u32 i) { u8 *k = ONLINE_KART(i); return i < 8 && !k[0] && k[3] == 'B' && k[4] == 'O' && k[5] >= '1' && k[5] <= '7'; }
static void hit(u32 thrower, u32 kart, int kind) {
    if (!ONLINE || !RACE_CLIENT || thrower >= 8 || !ONLINE_KART(thrower)[0] || !bot(kart)) return;
    hits[recorded & 15].kind = kind; hits[recorded & 15].kart = kart; recorded++;
    OSReport("[12] coup %d : kart %d touche bot %d, genre %x, image %d\n", recorded, thrower, kart, kind, U32(gRCM, 0x24) + 360);
}

/* KartGame::ItemWatchMan: the game calls it once per kart put into a crash by an item (items.c). */
void itemHit(void *game, void *o) { if (o) { void *body = PTR(game, 0); hit(U32(o, 0x120), NUMBER(body), (U32(o, 0x7c) & 15) << 4 | (U32(body, 0x584) & 15)); } }

/* KartBody::RigidReflectionPower: two karts touch, on each frame of contact. */
int shockForce(void *, void *a, void *b, f32 *, f32 *);  GAME(shockForce, 0x8029991c)
static u32 rest[8];
static void collide(void *a, void *b) {
    if (!a || !b || NUMBER(b) >= 8) return;
    u32 i = NUMBER(b), t = U32(gRCM, 0x24), s = U32(a, 0x574); f32 *u = &F32(a, 0x260), *v = &F32(b, 0x260), x = u[0] - v[0], z = u[2] - v[2];
    if (t - rest[i] < 45 && t >= rest[i]) return;
    int kind = s & 0x40000 ? STAR << 4 | TUMBLE : s & 0x4000 ? MUSHROOM << 4 | TUMBLE : BUMP;
    if (kind == BUMP && x * x + z * z < 25.f * 25.f) return;   /* mere rubbing */
    if (ONLINE_KART(NUMBER(a) & 7)[0] && bot(i)) { rest[i] = t; hit(NUMBER(a), i, kind); }
}
//@dddOnly bl 0x80299e8c bumpHook
int bumpHook(void *self, void *a, void *b, f32 *x, f32 *y) {
    if (!dansB && a && b) {                            /* dansB: an added kart is in the pair, and cross() (core.c) renumbered it 0 and 1. These are not the server's karts 0 and 1 */
        if (ONLINE && RACE_CLIENT) { collide(a, b); collide(b, a); } else bumpA(NUMBER(a), NUMBER(b));   /* network.c */
    }
    return shockForce(self, a, b, x, y);
}

/* Test only (-DESSAI_COUPS=item kind, 99 for kart collisions): every 200 frames, kart 0 ends up behind a bot (in front for a banana), item in hand.
   The throw stays the game's: the test presses X. */
#ifdef TEST_HITS
u8 give(void *mgr, u32 kind, u32 kart, u32 character, int, int); GAME(give, 0x802090f0)
#define VIRTUAL(o, n) PTR(PTR(o, 0), n)
void *born(void *mgr, u32 kind, f32 *p, f32 *v);    GAME(born, 0x8020926c)
void settle(void *item);                              GAME(settle, 0x80215e78)
static void fire(void *mgr, char *self) {              /* shell released by kart 0: like throwItem() in items.c, the game's initRelease makes the speed */
    f32 v[3] = {0, 0, 0}, p[3]; for (int j = 0; j < 3; j++) p[j] = F32(self, 0x23c + 4 * j) + F32(self, 0x118 + 16 * j) * 120 + (j == 1) * 30;
    char *o = born(mgr, TEST_HITS, p, v); if (!o) return;
    U32(o, 0x118) = 2; U32(o, 0x11c) = 0; copy(o + 0x144, (void *)0x8035fdb0, 12); settle(o);
    U32(o, 0x120) = 0; U8(o, 0x124) = 0; ((void (*)(void *))VIRTUAL(o, 0x58))(o); U32(o, 0x138) = ~1u;
    OSReport("[12] essai : carapace du kart 0, image %d\n", U32(gRCM, 0x24) + 360);
}
static void testHits(void *mgr) {
    static u32 seen; u32 t = U32(gRCM, 0x24);
    if (!ONLINE || !RACE_CLIENT || t == seen || t < 700) return;
    seen = t; char *self = PTR(gCTRL, 0xa0);
    static void *main_; void *m = PTR(mgr, 0x2cc) ? PTR(mgr, 0x2cc) : PTR(mgr, 0x2d0);
    if (main_ && !m) OSReport("[12] essai : objet lance au bouton, image %d\n", t + 360);
    if (TEST_HITS != 99 && !m) give(mgr, TEST_HITS, 0, U8(self, 0x5b2) ^ 1, 0, 0);
    main_ = PTR(mgr, 0x2cc) ? PTR(mgr, 0x2cc) : PTR(mgr, 0x2d0);
    if (t % 200 == 25 && TEST_HITS != 99 && TEST_HITS != 3 && t / 200 % 2) fire(mgr, self);   /* every other time without the button */
    char *other = PTR(gCTRL, 0xa4 + 4 * (t / 200 % 6)); f32 *v = &F32(other, 0x260), l = 232, d = TEST_HITS == 99 ? -330 : TEST_HITS == 3 ? 700 : -500; f32 p[3];
    if (U32(other, 0x584) || v[0] * v[0] + v[2] * v[2] < 150.f * 150.f) return;
    copy(self + 0x110, other + 0x110, 0x60);            /* same matrices: same heading */
    for (int j = 0; j < 3; j++) { p[j] = F32(other, 0x23c + 4 * j) + d * v[j] / l * (j != 1) + (j == 1) * 30; F32(self, 0x23c + 4 * j) = p[j]; F32(self, 0x260 + 4 * j) = v[j] * (TEST_HITS == 99 ? 1.5f : 1); for (int m = 0; m < 2; m++) F32(self, 0x11c + 0x30 * m + 0x10 * j) = p[j]; }
    if (t % 200 == 0) OSReport("[12] essai : place a %d du kart %d, image %d\n", (int)d, NUMBER(other), t + 360);
}
#else
#define testHits(mgr) ((void)0)
#endif

/* Session::write encrypts the message: the fields of the last local kart are 36 bytes from the end. */
void encrypt(void *session, u8 *m, u32 sizeOf, u8 *mac, u8 *nonce); GAME(encrypt, 0x802f2620)
//@ddd 0x80302294 sendHook
void sendHook(void *session, u8 *m, u32 sizeOf, u8 *mac, u8 *nonce) {
    int local = 0; for (int i = 0; i < 8; i++) local |= ONLINE_KART(i)[0];
    if (m[0] == 7 && local && sizeOf > 61) {           /* ClientState::Race; a spectator has no kart in its message */
        if (shown != recorded && (holding >= 6 || !shown)) { shown++; holding = 0; }   /* each hit stays for 6 messages: a lost packet does not erase it */
        testHits(gITEMS);
        if (holding < 255) holding++;
        u8 *c = m + sizeOf - 36; c[2] = 0xff;             /* nothing yet: the server knows that this mod is there */
        if (shown) { c[0] = shown >> 8; c[1] = shown; c[2] = hits[(shown - 1) & 15].kind; c[3] = hits[(shown - 1) & 15].kart; }
    }
    encrypt(session, m, sizeOf, mac, nonce);
}

#endif
