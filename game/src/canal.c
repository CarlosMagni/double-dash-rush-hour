/* Nombre de karts en ligne : voyage dans l'octet "swapped" du vote (protocole 34 inchange, le serveur le recopie tel quel).
   Octet = touche<<7 | (nombre/2)<<1 | swapped d'origine. 0 ou 1 : pas de greffe en face (ou bot, ou vote rempli par le serveur). */
#include "douze.h"
#ifdef DDD
static u8 recus[8] __attribute__((aligned(4))); u8 nbTouche; int nbEnLigne = 8;
#endif

/* Meme calcul sur les deux Macs, sur le meme message. bot[i] : kart tenu par le serveur. */
int accord(const u8 *o, const u8 *bot, int karts) {
    int n = 0, t = 0;
    for (int i = 0; i < karts; i++) {
        int v = (o[i] >> 1 & 63) * 2, x = o[i] >> 7;
        if (bot[i]) continue;
        if (v < 8 || v > 100) return 0;              /* un joueur sans greffe : personne n'a de kart en plus */
        if (x > t || (x == t && v > n)) { n = v; t = x; } /* celui qui a touche passe devant ; a egalite, le plus grand */
    }
    return n > 24 ? 24 : n;                          /* au-dela, le jeu en ligne sature (choix.c, page.c) */
}
#ifdef DDD
u8 lireEchange(void *);        JEU(lireEchange, 0x802f6df4)   /* ClientStatePoll::getSwapped */
void poserEchange(void *, u8); JEU(poserEchange, 0x802f6ce0)  /* ClientStatePoll::setSwapped */
#define NOM(k) ((u8 *)0x8080fc93 + 16 * (k))                  /* OnlineInfo::m_karts[k].players[0].name */
static int estBot(int k) { u8 *n = NOM(k); return n[0] == 'B' && n[1] == 'O' && n[2] >= '1' && n[2] <= '7'; }
int voeu; /* nombre voulu en ligne ; 0 : celui du hors ligne. L'ecran de choix l'ecrit et pose nbTouche = 1 */
int salleBots(void) { int n = 0; for (int k = 0; k < 8; k++) n += estBot(k); return n; } /* des bots : c'est notre serveur */
//@ddd 0x802f7858 envoyer
u8 envoyer(void *etat) { /* sans bot dans la salle, ce n'est pas notre serveur : on envoie l'octet d'origine */
    int n = voeu ? voeu : nbKarts;
    return salleBots() ? lireEchange(etat) | (n / 2 & 63) << 1 | nbTouche << 7 : lireEchange(etat);
}
//@ddd 0x802f756c recevoir
void recevoir(void *etat, u8 o) {
    u32 i = U32(etat, 0xac), k = U8(etat, 0xb4 + ((U32(etat, 0xbc) + i) & 7)) & 7, total = U8(etat, 0xc4);
    if (i == 0) zero(recus, 8);
    recus[k] = o; poserEchange(etat, o & 1);
    if (i + 1 == total) {
        u8 bot[8]; for (int j = 0; j < 8; j++) bot[j] = estBot(j);
        int n = accord(recus, bot, total);
        if ((n ? n : 8) != nbEnLigne) OSReport("[12] en ligne : %d karts\n", n ? n : 8); /* le message revient 60 fois par seconde */
        nbEnLigne = n ? n : 8; if (n) voeu = n; nbTouche = 0; /* les votes sont figes : les deux Macs repartent du meme nombre */
    }
}
#endif
