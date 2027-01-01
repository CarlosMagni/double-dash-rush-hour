/* What changes inside Double Dash Deluxe. (Comments below are in French.) */
/* Ce qui change quand la greffe tourne dans DDD (compile avec -DDDD par outils/construire_ddd.py). Hors ligne : rien. */
#include "core.h"
#ifdef DDD
/* Les 28 derniers Mo de l'arene MEM2 de DDD, reserves par construire_ddd.py : le tas de course de MEM1 n'a pas la place pour B. */
void *creerTas(void *, u32, void *parent, int);        JEU(creerTas, 0x8001287c)
void *prendreTas(void *);                              JEU(prendreTas, 0x80014b28)
void viderTas(void *);                                 JEU(viderTas, 0x80014cb8)
static void *tasB, *courant, *tasA;
void tasPourB(void *rcm) {
    if (!tasB) tasB = creerTas((void *)0x91820000, 0x1be0000, G(0x803d4aa8), 0); else viderTas(tasB);
    courant = prendreTas(tasB); tasA = PTR(rcm, 0x28); PTR(rcm, 0x28) = tasB;   /* createKartModel prend le tas du RaceMgr */
}
void tasFini(void) { if (tasB) viderTas(tasB); }
void rendreTas(void *rcm) {
    prendreTas(courant); PTR(rcm, 0x28) = tasA;
    OSReport("[12] tas de course %d Ko libres, tas MEM2 %d Ko libres\n", placeLibre(tasA) >> 10, placeLibre(tasB) >> 10);
}
/* En ligne, le code de DDD lit l'etat reseau par numero de kart : B (0 a 3) recevrait celui des vrais karts 0 a 3.
   Pendant B, on lui fait croire qu'on est hors ligne. Adresses du boot.dol 1.0-beta.95. */
#define gCLIENT G(0x8080fd50)                          /* RaceClient::s_instance */
#define ENLIGNE U8(0x803bad54, 0x2a)                   /* SequenceInfo::m_isOnline, bit 0x80 */
u8 enLigne; static void *client; static u8 enligne;
void reseauCache(void) { client = gCLIENT; enligne = ENLIGNE & 0x80; gCLIENT = 0; ENLIGNE &= 0x7f; }
void reseauRendu(void) { gCLIENT = client; ENLIGNE |= enligne; }
#endif
