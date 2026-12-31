#include "douze.h"
/* Appele a la place de Patcher::Run : DDD voit encore tout MEM1 sans cache a 0xc0000000, et le jeu n'a pas demarre. */
void patchsDDD(void);          JEU(patchsDDD, 0x80345e4c)
void lancerDDD(void *);        JEU(lancerDDD, 0x80345f60)
extern u32 crochets[][2];
static u32 poses;
void demarrage(void) {
    patchsDDD();
    /* Le gros du code va dans MEM2 : copie depuis le chargeur DDD, puis IBAT4 (libre) sur les 64 Mo de MEM2, comme le DBAT4 de DDD. */
    u32 *de = (u32 *)U32(0x80a685f8, 0), t = U32(0x80a685f4, 0); char *vers = (char *)0x917c0000;
    copier(vers, de, t);
    for (u32 i = 0; i < t; i += 32) __asm__ volatile("dcbst 0,%0; sync; icbi 0,%0" :: "r"(vers + i));
    __asm__ volatile("sync; isync; mtspr 561, %0; mtspr 560, %1; isync" :: "r"(0x10000002), "r"(0x900007ff));
    u32 n = U32(0x80a685fc, 0); if (n >= 8 && n <= 128) nbKarts = n; /* fin du chargeur DDD, non compressee : le lanceur y ecrit le nombre de karts */
    copier((char *)BOUCLES - 4, (void *)0x80a50000, 0xb000);
    for (u32 (*c)[2] = crochets; (*c)[0]; c++, poses++) {
        *(volatile u32 *)((*c)[0] | 0x40000000) = (*c)[1];
        __asm__ volatile("icbi 0,%0; sync; isync" :: "r"((*c)[0]));
    }
}
void bonjour(void *contexte) {
    lancerDDD(contexte);
    OSReport("[12] greffe presente dans DDD, %d crochets, %d karts, trajectoires %s\n", poses, nbKarts, boucleValide() ? "ok" : "INVALIDES");
}
