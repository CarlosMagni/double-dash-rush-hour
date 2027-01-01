/* Online: the number of karts and the level of the bots, carried by a spare part of the vote. (Comments below are in French.) */
/* Nombre de karts et difficulte en ligne : voyagent dans l'octet "swapped" du vote (protocole 34 inchange ; le serveur rend le code du premier humain a tous).
   Octet = touche<<7 | code<<1 | swapped d'origine. code : 16 + 9 * niveau + (nombre - 8) / 2, nombre pair de 8 a 24, niveau de 0 a 3.
   Tout autre code = pas de greffe a jour en face : 0 pour le jeu d'origine, un bot ou un vote rempli par le serveur, 4 a 15 pour nos anciennes versions. */
#include "core.h"
#ifdef DDD
static u8 recus[8] __attribute__((aligned(4))); u8 nbTouche; int nbEnLigne = 8, nivEnLigne = 2;
#endif

/* Au-dela de 24, le jeu en ligne sature (screen.c). ORIGINAL n'existe pas en ligne : niveau 2. */
int coder(int n, int niv) { n = n < 8 ? 8 : n > 24 ? 24 : n; return 16 + 9 * (niv < 0 ? 2 : niv) + (n - 8) / 2; }
/* Meme calcul sur les deux Macs, sur le meme message. bot[i] : kart tenu par le serveur. Le premier humain decide ; 0 si un humain n'a pas de code valable : personne n'a de kart en plus. */
int accord(const u8 *o, const u8 *bot, int karts) {
    int c = 0;
    for (int i = 0; i < karts; i++) {
        int v = o[i] >> 1 & 63;
        if (bot[i]) continue;
        if (v < 16 || v > 51) return 0;
        if (!c) c = v;
    }
    return c;
}
#ifdef DDD
u8 lireEchange(void *);        JEU(lireEchange, 0x802f6df4)   /* ClientStatePoll::getSwapped */
void poserEchange(void *, u8); JEU(poserEchange, 0x802f6ce0)  /* ClientStatePoll::setSwapped */
#define NOM(k) ((u8 *)0x8080fc93 + 16 * (k))                  /* OnlineInfo::m_karts[k].players[0].name */
static int estBot(int k) { u8 *n = NOM(k); return n[0] == 'B' && n[1] == 'O' && n[2] >= '1' && n[2] <= '7'; }
int voeu; /* dernier code connu : choisi ici, ou rendu par le serveur ; 0 : aucun. L'ecran de choix l'ecrit et pose nbTouche = 1 */
int salleBots(void) { int n = 0; for (int k = 0; k < 8; k++) n += estBot(k); return n; } /* des bots : c'est notre serveur */
int jeChoisis(void) { int k = 0; while (k < 7 && estBot(k)) k++; return NOM(k)[-3]; } /* un seul joueur choisit pour la salle : le premier humain. Son kart est-il ici ? (Kart::local) */
int codeVoulu(void) { return voeu ? voeu : jeChoisis() ? coder(nbKarts, niveau) : coder(8, 2); } /* le reglage hors ligne sert de point de depart, sans compter comme un choix */
//@ddd 0x802f7858 envoyer
u8 envoyer(void *etat) { /* sans bot dans la salle, ce n'est pas notre serveur : on envoie l'octet d'origine */
    return salleBots() ? lireEchange(etat) | codeVoulu() << 1 | (jeChoisis() ? nbTouche << 7 : 0) : lireEchange(etat);
}
//@ddd 0x802f756c recevoir
void recevoir(void *etat, u8 o) {
    u32 i = U32(etat, 0xac), k = U8(etat, 0xb4 + ((U32(etat, 0xbc) + i) & 7)) & 7, total = U8(etat, 0xc4);
    if (i == 0) zero(recus, 8);
    recus[k] = o; poserEchange(etat, o & 1);
    if (i + 1 == total) {
        u8 bot[8]; for (int j = 0; j < 8; j++) bot[j] = estBot(j);
        int c = accord(recus, bot, total), n = c ? NOMBRE(c) : 8, v = c ? NIVEAU(c) : nivEnLigne;
        if (n != nbEnLigne || v != nivEnLigne) OSReport("[12] en ligne : %d karts, niveau %d\n", n, v); /* le message revient 60 fois par seconde */
        nbEnLigne = n; nivEnLigne = v; if (c) voeu = c; nbTouche = 0; /* les votes sont figes : les deux Macs repartent du meme code */
    }
}
#endif
