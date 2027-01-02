/* Shared definitions: packs of karts, addresses of the game, directives for the build. */
#pragma once
/* 12 karts: a second pack of 4 AI karts, run by swapping the game's global pointers (GM4P01). */
#define GAME(name, adr)
typedef unsigned int u32; typedef unsigned short u16; typedef short s16; typedef unsigned char u8; typedef float f32;
#define U32(p, o) (*(u32 *)((char *)(p) + (o)))
#define S16(p, o) (*(s16 *)((char *)(p) + (o)))
#define U16(p, o) (*(u16 *)((char *)(p) + (o)))
#define U8(p, o) (*(u8 *)((char *)(p) + (o)))
#define F32(p, o) (*(f32 *)((char *)(p) + (o)))
#define PTR(p, o) (*(void **)((char *)(p) + (o)))
#define G(adr) (*(void **)(adr))
/* Number of karts: wanted total (player + the game's 7 AI included) and karts per pack (1 to 8). Set with construire.py --karts N --paquet M. */
#ifndef KARTS
#define KARTS 8
#endif
#ifndef PER_PACK
#define PER_PACK 8
#endif
#define MAX_PACKS 24
typedef struct { u32 rcm[0x40], info[0xa8], drawer[0x19], rival[0x164 / 4], scenery[0x350 / 4], items[0x220 / 4], waiting[8]; void *ctrl, *feel; char *kd; int n, first; } Pack; /* scenery, objets: collisions of the scenery and of the items on this pack (items.c), read back by the game through the decoys */
#ifdef DDD
#define packs ((Pack *)0x91800000)   /* top of MEM2 given back by DDD (ddd.c), the kart heap follows */
#else
extern Pack packs[MAX_PACKS];
#endif
extern Pack *pq; extern int nPacks, kartCount, createdCount; /* kartCount: wanted total, to be written before the race */
extern int levelOf;                 /* menu.c: offline difficulty, 0 to 3 (network.c), -1: the game's AI */
/* pq: current pack; the old names of pack B now designate its fields. */
#define NB (pq->n)
#define rcmB (pq->rcm)
#define infoB (pq->info)
#define drawerB (pq->drawer)
#define rival (pq->rival)
#define bCtrl (pq->ctrl)
#define bFeel (pq->feel)
#define kd (pq->kd)
#define EACH_PACK for (pq = packs; pq < packs + nPacks || (pq = packs, 0); pq++) /* no break or return inside */
/* Memory (offline test, Dolphin set to 64 MB): end of the arena at 0x83e00000, race heap from 6 to 44 MB (320 KB per kart). */
//@gc word 0x800e5cb0 0x3c6083e0
//@gc word 0x801cce3c 0x3c8002c0
/* __OSInitMemoryProtection limits the BATs to 48 MB (nothing beyond 0x83000000): we skip this setting, the loader's 256 MB map stays. */
//@gc word 0x800e9610 0x48000010

void OSReport(const char *, ...);                      GAME(OSReport, 0x800e803c)
void *allocate(u32);                                    GAME(allocate, 0x800155a8)
u32 freeSpace(void *heap);                             GAME(freeSpace, 0x80014d3c)
void DynamicsInit(void *ctrl, int);                    GAME(DynamicsInit, 0x8029f63c)
void DynamicsReset(void *ctrl);                        GAME(DynamicsReset, 0x8029fb60)
void DynamicsStage1(void *ctrl);                       GAME(DynamicsStage1, 0x8029fd1c)
void DynamicsStage2(void *ctrl);                       GAME(DynamicsStage2, 0x802a01b4)
void DoLod(void *ctrl);                                GAME(DoLod, 0x802b0e04)
void *makeKartCtrl(void);                              GAME(makeKartCtrl, 0x8029f614)
void createLight(void *rcm);                           GAME(createLight, 0x801878c4)
void createKartModel(void *rcm);                       GAME(createKartModel, 0x80187614)
void checkKart(void *rcm);                             GAME(checkKart, 0x80188198)
void checkRank(void *rcm);                             GAME(checkRank, 0x80188344)
void RivalReset(void);                                 GAME(RivalReset, 0x80235b20)
void doItemCtrl(void *);                               GAME(doItemCtrl, 0x802419d0)
int getStartPoint(void *rcm, f32 *pos, f32 *dir, int);GAME(getStartPoint, 0x8018913c)
void *ctKartDrawer(void *);                            GAME(ctKartDrawer, 0x8018ebc4)
void createDrawer(void *, int, int, int, int);          GAME(createDrawer, 0x8018ee98)
void resetDrawer(void *);                              GAME(resetDrawer, 0x8018edf4)
void updateDrawer(void *);                             GAME(updateDrawer, 0x8018fad0)
void drawKart(void *, u32 view, u32 pass);             GAME(drawKart, 0x8018f744)
void drawDriver(void *, u32 view, u32 pass);           GAME(drawDriver, 0x8018f918)
void reinitGX(void *);                                 GAME(reinitGX, 0x8004e3c8)
void *ctChecker(void *, int, void *info, int, int);    GAME(ctChecker, 0x80184598)
void resetChecker(void *);                             GAME(resetChecker, 0x80184744)
void *ctLoader(void *, int, void *info, int, int, int);GAME(ctLoader, 0x80182e1c)
void resetLoader(void *);                              GAME(resetLoader, 0x80183048)
void PSMTXIdentity(void *);                            GAME(PSMTXIdentity, 0x800a9714)

#define gRCM  G(0x803d5628)
#define gCTRL G(0x803d63c8)
#define gFEEL G(0x803d5b00)
#define gDRIVERS G(0x803d5af0)
#define gITEMS G(0x803d5d80)
#define gSCENERY G(0x803d5d00)

/* State shared by the files of the mod. */
extern u8 pageNo;                    /* end of race standings (standings.c) */
extern u8 dansB, active;            /* dansB: the game's pointers designate pack B */
extern void *rcmA;                 /* RaceMgr of A */
extern u32 timeB;                 /* total emulated CPU time spent in the B packs, in 40.5 MHz ticks */
u32 tb(void); void placeOnGrid(void *rcm, f32 *pos, f32 *dir, int n); void report(void);
/* The item draw has only 8 rows: place (1 to n) scaled to 8, 0 for the first. Halfway between the raw place and the scaled place: scaled alone, a 5th out of 24 would get almost no mushrooms. Clamped: before the first ranking of a race, the place is still that of the previous race. */
static inline int itemRow(int position, int n) { int p = position - 1, raw = p > 7 ? 7 : p, l = (raw * n + 8 * p + n) / (2 * n); return l < 0 ? 0 : l > 7 ? 7 : l; }
void prepareDigits(void);       /* digits.c */
void beginCast(void *info); void nextCharacter(void *k);   /* cast.c: pair and kart of the added karts */
void loadNecks(void *mgr);                           GAME(loadNecks, 0x8023a40c)   /* CharIKParamMgr: neck settings (.ikp), taken from MRAM.arc only for the characters in gRCM */
void enterPack(void);                 /* switches to B (never nested) */
void leavePack(void);
int packsReady(void);                     /* true if pack B exists and we are on side A */
f32 root(f32); void clear(void *, u32); void copy(void *, const void *, u32);
#define COUNT(c) (8 + ((c) - 16) % 9 * 2)           /* online vote code (vote.c): number of karts and level */
#define LEVEL(c) (((c) - 16) / 9)
int encode(int n, int level);
#ifdef DDD                         /* B heap in MEM2, ddd.c */
#define ONLINE (U8(0x803bad54, 0x2a) & 0x80)   /* SequenceInfo::m_isOnline */
#define LOOPS ((void *)0x91811020)                 /* trajectories, between the packs and the heap (ddd.c); copied there at boot, checksum in the word before */
extern int wish; extern u8 countTouched; int roomBots(void); int iChoose(void); int wantedCode(void);   /* vote.c: code wanted online */
extern int following, onlineCount, onlineLevel; extern u8 online;     /* suivi: added karts (and the game's AI offline) held by network.c; online: ONLINE as seen from A, at creation */
int heldAI(int i); int followReady(int levelOf); void gridLap(void); int placeOnLap(const f32 *from, f32 *pos, f32 *dir, f32 back, f32 across); void follow(void); void onGrid(int k, f32 *pos); void onShock(int k); void bumpA(u32 a, u32 b); void clampA(void); void followReport(void); int loopsValid(void);
void itemHit(void *game, void *item); int bot(u32 i);   /* hits.c; bot: is this kart a server bot? */
void heapForB(void *rcm); void releaseHeap(void *rcm); void heapDone(void); void hideNetwork(void); void restoreNetwork(void);
void garage(int open);           /* cast.c */
#else
#define garage(o) ((void)0)
#define ONLINE 0
#define itemHit(game, o) ((void)0)
#define following 0
#define heldAI(i) 0
#define online 0
#define onlineCount 8
#define followReady(levelOf) 0
#define placeOnLap(from, pos, dir, back, across) 0
#define follow() ((void)0)
#define onGrid(k, p) ((void)0)
#define onShock(k) ((void)0)
#define clampA() ((void)0)
#define followReport() ((void)0)
#define heapForB(rcm) ((void)0)
#define releaseHeap(rcm) ((void)0)
#define heapDone() ((void)0)
#define hideNetwork() ((void)0)
#define restoreNetwork() ((void)0)
#endif
