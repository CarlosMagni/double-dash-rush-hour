#include "core.h"
/* Called in place of Patcher::Run: DDD still sees all of MEM1 uncached at 0xc0000000, and the game has not started. */
void patchsDDD(void);          GAME(patchsDDD, 0x80345e4c)
void throwDDD(void *);        GAME(throwDDD, 0x80345f60)
extern u32 hooks[][2];
static u32 placed;
void boot(void) {
    patchsDDD();
    /* The bulk of the code goes into MEM2: copied from the DDD loader, then IBAT4 (free) over the 64 MB of MEM2, like DDD's DBAT4. */
    u32 *de = (u32 *)U32(0x80a685f8, 0), t = U32(0x80a685f4, 0); char *towards = (char *)0x917c0000;
    copy(towards, de, t);
    for (u32 i = 0; i < t; i += 32) __asm__ volatile("dcbst 0,%0; sync; icbi 0,%0" :: "r"(towards + i));
    __asm__ volatile("sync; isync; mtspr 561, %0; mtspr 560, %1; isync" :: "r"(0x10000002), "r"(0x900007ff));
    u32 n = U32(0x80a685fc, 0); if (n >= 8 && n <= 128) kartCount = n; /* end of the DDD loader, uncompressed: the launcher writes the number of karts there */
    copy((char *)LOOPS - 4, (void *)0x80a50000, 0xb000);
    for (u32 (*c)[2] = hooks; (*c)[0]; c++, placed++) {
        *(volatile u32 *)((*c)[0] | 0x40000000) = (*c)[1];
        __asm__ volatile("icbi 0,%0; sync; isync" :: "r"((*c)[0]));
    }
}
void hello(void *context) {
    throwDDD(context);
    OSReport("[12] greffe presente dans DDD, %d crochets, %d karts, trajectoires %s\n", placed, kartCount, loopsValid() ? "ok" : "INVALIDES");
}
