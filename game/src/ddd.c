/* What changes inside Double Dash Deluxe. */
/* What changes when the mod runs in DDD (built with -DDDD by outils/construire_ddd.py). Offline: nothing. */
#include "core.h"
#ifdef DDD
/* The last 28 MB of DDD's MEM2 arena, reserved by construire_ddd.py: the race heap in MEM1 has no room for B. */
void *createHeap(void *, u32, void *parent, int);        GAME(createHeap, 0x8001287c)
void *takeHeap(void *);                              GAME(takeHeap, 0x80014b28)
void emptyHeap(void *);                                 GAME(emptyHeap, 0x80014cb8)
static void *heapB, *current, *heapA;
void heapForB(void *rcm) {
    if (!heapB) heapB = createHeap((void *)0x91820000, 0x1be0000, G(0x803d4aa8), 0); else emptyHeap(heapB);
    current = takeHeap(heapB); heapA = PTR(rcm, 0x28); PTR(rcm, 0x28) = heapB;   /* createKartModel takes the heap of the RaceMgr */
}
void heapDone(void) { if (heapB) emptyHeap(heapB); }
void releaseHeap(void *rcm) {
    takeHeap(current); PTR(rcm, 0x28) = heapA;
    OSReport("[12] tas de course %d Ko libres, tas MEM2 %d Ko libres\n", freeSpace(heapA) >> 10, freeSpace(heapB) >> 10);
}
/* Online, DDD's own screens come next and take most of what is left of the race heap: with a fan course heavier than the original ones, they no longer fit (Coconut Mall: 677 KB left, crash).
   They go with the packs, which leave at the same time as the race. */
void *newPause(void *self, void *heap);                GAME(newPause, 0x801263b8)          /* PauseManager::PauseManager, DDD's since its patches */
void *newScreens(void *self, void *heap);              GAME(newScreens, 0x80123efc)        /* J2DManager::J2DManager: everything drawn over the race */
static void *inMEM2(void *(*make)(void *, void *), void *self, void *heap) {
    if (!online || !heapB) return make(self, heap);
    void *before = takeHeap(heapB); make(self, heapB); takeHeap(before);
    OSReport("[12] ecrans de DDD en MEM2 : tas de course %d Ko libres, tas MEM2 %d Ko libres\n", freeSpace(heapA) >> 10, freeSpace(heapB) >> 10);
    return self;
}
//@dddOnly bl 0x80186fe8 pauseInMEM2
void *pauseInMEM2(void *self, void *heap) { return inMEM2(newPause, self, heap); }
//@dddOnly bl 0x80186fcc screensInMEM2
void *screensInMEM2(void *self, void *heap) { return inMEM2(newScreens, self, heap); }
/* Online, DDD's code reads the network state by kart number: B (0 to 3) would receive that of the real karts 0 to 3.
   During B, we make it believe we are offline. Addresses of boot.dol 1.0-beta.95. */
#define gCLIENT G(0x8080fd50)                          /* RaceClient::s_instance */
#define ONLINE_FLAG U8(0x803bad54, 0x2a)                   /* SequenceInfo::m_isOnline, bit 0x80 */
u8 online; static void *client; static u8 dddOnly;
void hideNetwork(void) { client = gCLIENT; dddOnly = ONLINE_FLAG & 0x80; gCLIENT = 0; ONLINE_FLAG &= 0x7f; }
void restoreNetwork(void) { gCLIENT = client; ONLINE_FLAG |= dddOnly; }
#endif
