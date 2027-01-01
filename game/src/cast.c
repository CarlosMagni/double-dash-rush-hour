/* Who drives what: characters and karts that nobody has yet come first. */
/* Who drives what, for the added karts: first the characters nobody has taken, then the karts never seen with a pair never seen,
   then no duplicate pair + kart, and look-alikes spread out on the grid.
   Depends only on the first 8 karts, the course and the rank: same list on two Macs, and the list for 48 karts starts with the one for 24.
   Nothing to read from disc: MRAM.arc (models of the 20 characters and 21 karts) and ARAM.arc (animations) are in memory since boot.
   Only the neck settings were those of the first 8: loadNecks (core.c) adds those of the pack. */
#include "core.h"

void *getCharDB(int character);                            GAME(getCharDB, 0x8018408c)   /* +0 number (1 to 20), +4 weight */
void *getKartDB(int kart);                             GAME(getKartDB, 0x8018415c)   /* +0 number (0 to 20), +4 weight */
#define CHARACTERS 20
#define KART_TYPES 21
#define DUO(a, b) ((b) * ((b) - 1) / 2 + (a))          /* a < b, counted from 0 */
#define SEATS 16                                      /* OsageMgr and AccessoryMgr: 16 slots for the whole race, one per Toadette (pigtails) or King Boo (crown) */
#define TOADETTE 17
#define KING_BOO 18

static struct { u8 times, last; } character[CHARACTERS], kartType[KART_TYPES];   /* last: rank of the kart that took it last */
static u32 seenSet[CHARACTERS * (CHARACTERS - 1) / 2];             /* per pair, one bit per kart already taken with it */
static u8 characterWeight[CHARACTERS], kartWeight[KART_TYPES];
static int rank; static u32 fingerprint, seed;       /* seed: the course; offline, that of the first race of the cup: an added kart keeps its crew, and its points, until the podium */

static void record(u32 k, u32 a, u32 b) {
    if (k < KART_TYPES) { kartType[k].times++; kartType[k].last = rank; }
    if (a < CHARACTERS) { character[a].times++; character[a].last = rank; }
    if (b < CHARACTERS) { character[b].times++; character[b].last = rank; }
    if (k < KART_TYPES && a < CHARACTERS && b < CHARACTERS && a != b) seenSet[a < b ? DUO(a, b) : DUO(b, a)] |= 1u << k;
}
static u32 near(int last, int range) { int d = rank - last; return d < range ? range - d : 0; }
static int full(int p) { return (p == TOADETTE || p == KING_BOO) && character[p].times >= SEATS; }

/* The best pair for this rank: the lowest score, most important criterion in the high bits. */
static u32 best(u32 course) {
    u32 better = -1u, choice = 0;
    for (int b = 1; b < CHARACTERS; b++) for (int a = 0; a < b; a++) {
        if (full(a) || full(b)) continue;
        u32 weight = characterWeight[a] > characterWeight[b] ? characterWeight[a] : characterWeight[b], already = seenSet[DUO(a, b)];
        u32 duo = (u32)(!!character[a].times + !!character[b].times) << 30 | (u32)!!already << 27, cost = 2 * (character[a].times + character[b].times) + 3 * (near(character[a].last, 6) + near(character[b].last, 6));
        for (int k = 0; k < KART_TYPES; k++) {
            if (kartWeight[k] != weight) continue;     /* the kart has the weight of the heavier of the two */
            u32 h = (course * 31 + rank) * 0x9e3779b1u + (u32)(k * 400 + a * 20 + b) * 0x85ebca6bu; h ^= h >> 15; h *= 0xc2b2ae35u;
            u32 note = duo | (u32)!!kartType[k].times << 29 | (already >> k & 1) << 28 | (cost + 4 * kartType[k].times + near(kartType[k].last, 12)) << 16 | h >> 16;
            if (note < better) { better = note; choice = h & 0x8000 ? k << 16 | a << 8 | b : k << 16 | b << 8 | a; }   /* kart, driver, partner */
        }
    }
    return choice;
}

/* info: the game's RaceInfo. The order of the first 8 and their places in the pair do not matter. */
void beginCast(void *info) {
    clear(seenSet, sizeof seenSet); for (int i = 0; i < CHARACTERS; i++) { character[i].times = character[i].last = 0; characterWeight[i] = U16(getCharDB(i + 1), 4); }
    for (int i = 0; i < KART_TYPES; i++) { kartType[i].times = kartType[i].last = 0; kartWeight[i] = U32(getKartDB(i), 4); }
    if (ONLINE || !U32(0x803bad54, 0x94)) seed = U32(0x803d5b84, 0);   /* SequenceInfo: races of the cup already finished */
    rank = 8; fingerprint = seed;
    for (int i = 0; i < 8; i++) { char *k = (char *)info + 0x30 + 0x18 * i; void *c = PTR(k, 0), *p = PTR(k, 8), *e = PTR(k, 0x10);
        u32 n = c ? U32(c, 0) : 99, a = p ? U16(p, 0) - 1u : 99, b = e ? U16(e, 0) - 1u : 99;
        record(n, a, b); OSReport("[12] persos %d : kart %d, %d + %d\n", i + 1, n, a + 1, b + 1); }
}
/* k: KartInfo of the next added kart, to be called in rank order. */
void nextCharacter(void *k) {
    rank++; u32 c = best(seed), n = c >> 16, a = c >> 8 & 255, b = c & 255; record(n, a, b); fingerprint = fingerprint * 31 + c;
    clear(k, 0x18); PTR(k, 0) = getKartDB(n); PTR(k, 8) = getCharDB(a + 1); PTR(k, 0x10) = getCharDB(b + 1);
    OSReport("[12] persos %d : kart %d, %d + %d, empreinte %x\n", rank, n, a + 1, b + 1, fingerprint);
}

#ifdef DDD
/* DDD keeps about 6 of the karts absent from the first 8 in "ARAM" (on Wii: MEM2, so readable in place), and notes their place on 29 bits
   in the file table of MRAM.arc. garage(1) puts the real address there while the packs are created, garage(0) restores DDD's note. */
void garage(int open) {
    void *swapByte = G(0x8080fd5c), *block = swapByte ? PTR(swapByte, 0x14) : 0, *arc = G(0x803bd5c8); int n = 0;   /* ResMgr::s_mramArchiveSwapper, ResMgr::mspaLoader[MRAM] */
    if (!block || !arc) return;
    u32 base = U32(block, 0x14) | 0x80000000, sizeOf = U32(swapByte, 0x18);
    char *f = PTR(arc, 0x4c); for (u32 i = U32(PTR(arc, 0x44), 8); i; i--, f += 0x14) { u32 a = U32(f, 0x10);
        if (open ? a >> 29 == 1 : a - base < sizeOf) { U32(f, 0x10) = open ? base + (a & 0x1fffffff) : (a - base) | 0x20000000; n++; } }
    OSReport("[12] garage de DDD %s : %d fichiers en %x\n", open ? "ouvert" : "referme", n, base);
}
#endif
