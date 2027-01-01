/* Who drives what: characters and karts that nobody has yet come first. (Comments below are in French.) */
/* Qui conduit quoi, pour les karts en plus : d'abord les personnages que personne n'a pris, ensuite les karts jamais vus avec un duo jamais vu,
   ensuite aucun couple duo + kart en double et les ressemblances espacees sur la grille.
   Ne depend que des 8 premiers karts, du circuit et du rang : meme liste sur deux Macs, et celle de 48 karts commence par celle de 24.
   Rien a lire sur le disque : MRAM.arc (modeles des 20 personnages et des 21 karts) et ARAM.arc (animations) sont en memoire depuis le demarrage.
   Seuls les reglages du cou etaient ceux des 8 premiers : chargerCous (core.c) ajoute ceux du paquet. */
#include "core.h"

void *getCharDB(int perso);                            JEU(getCharDB, 0x8018408c)   /* +0 numero (1 a 20), +4 poids */
void *getKartDB(int kart);                             JEU(getKartDB, 0x8018415c)   /* +0 numero (0 a 20), +4 poids */
#define PERSOS 20
#define CAISSES 21
#define DUO(a, b) ((b) * ((b) - 1) / 2 + (a))          /* a < b, comptes depuis 0 */
#define PLACES 16                                      /* OsageMgr et AccessoryMgr : 16 cases pour toute la course, une par Toadette (nattes) ou Roi Boo (couronne) */
#define TOADETTE 17
#define ROI_BOO 18

static struct { u8 fois, dernier; } perso[PERSOS], caisse[CAISSES];   /* dernier : rang du kart qui l'a pris en dernier */
static u32 vus[PERSOS * (PERSOS - 1) / 2];             /* par duo, un bit par kart deja pris avec lui */
static u8 poidsPerso[PERSOS], poidsCaisse[CAISSES];
static int rang; static u32 empreinte, graine;       /* graine : le circuit ; hors ligne, celui de la premiere course de la coupe : un kart en plus garde son equipage, et ses points, jusqu'au podium */

static void noter(u32 k, u32 a, u32 b) {
    if (k < CAISSES) { caisse[k].fois++; caisse[k].dernier = rang; }
    if (a < PERSOS) { perso[a].fois++; perso[a].dernier = rang; }
    if (b < PERSOS) { perso[b].fois++; perso[b].dernier = rang; }
    if (k < CAISSES && a < PERSOS && b < PERSOS && a != b) vus[a < b ? DUO(a, b) : DUO(b, a)] |= 1u << k;
}
static u32 proche(int dernier, int portee) { int d = rang - dernier; return d < portee ? portee - d : 0; }
static int complet(int p) { return (p == TOADETTE || p == ROI_BOO) && perso[p].fois >= PLACES; }

/* Le meilleur couple pour ce rang : la plus petite note, critere le plus important dans les bits du haut. */
static u32 meilleur(u32 circuit) {
    u32 mieux = -1u, choix = 0;
    for (int b = 1; b < PERSOS; b++) for (int a = 0; a < b; a++) {
        if (complet(a) || complet(b)) continue;
        u32 poids = poidsPerso[a] > poidsPerso[b] ? poidsPerso[a] : poidsPerso[b], deja = vus[DUO(a, b)];
        u32 duo = (u32)(!!perso[a].fois + !!perso[b].fois) << 30 | (u32)!!deja << 27, cout = 2 * (perso[a].fois + perso[b].fois) + 3 * (proche(perso[a].dernier, 6) + proche(perso[b].dernier, 6));
        for (int k = 0; k < CAISSES; k++) {
            if (poidsCaisse[k] != poids) continue;     /* le kart a le poids du plus lourd des deux */
            u32 h = (circuit * 31 + rang) * 0x9e3779b1u + (u32)(k * 400 + a * 20 + b) * 0x85ebca6bu; h ^= h >> 15; h *= 0xc2b2ae35u;
            u32 note = duo | (u32)!!caisse[k].fois << 29 | (deja >> k & 1) << 28 | (cout + 4 * caisse[k].fois + proche(caisse[k].dernier, 12)) << 16 | h >> 16;
            if (note < mieux) { mieux = note; choix = h & 0x8000 ? k << 16 | a << 8 | b : k << 16 | b << 8 | a; }   /* kart, pilote, equipier */
        }
    }
    return choix;
}

/* info : RaceInfo du jeu. L'ordre des 8 premiers et leurs places dans le duo ne comptent pas. */
void debuterPersos(void *info) {
    zero(vus, sizeof vus); for (int i = 0; i < PERSOS; i++) { perso[i].fois = perso[i].dernier = 0; poidsPerso[i] = U16(getCharDB(i + 1), 4); }
    for (int i = 0; i < CAISSES; i++) { caisse[i].fois = caisse[i].dernier = 0; poidsCaisse[i] = U32(getKartDB(i), 4); }
    if (EN_LIGNE || !U32(0x803bad54, 0x94)) graine = U32(0x803d5b84, 0);   /* SequenceInfo : courses deja finies de la coupe */
    rang = 8; empreinte = graine;
    for (int i = 0; i < 8; i++) { char *k = (char *)info + 0x30 + 0x18 * i; void *c = PTR(k, 0), *p = PTR(k, 8), *e = PTR(k, 0x10);
        u32 n = c ? U32(c, 0) : 99, a = p ? U16(p, 0) - 1u : 99, b = e ? U16(e, 0) - 1u : 99;
        noter(n, a, b); OSReport("[12] persos %d : kart %d, %d + %d\n", i + 1, n, a + 1, b + 1); }
}
/* k : KartInfo du kart en plus suivant, a appeler dans l'ordre des rangs. */
void persoSuivant(void *k) {
    rang++; u32 c = meilleur(graine), n = c >> 16, a = c >> 8 & 255, b = c & 255; noter(n, a, b); empreinte = empreinte * 31 + c;
    zero(k, 0x18); PTR(k, 0) = getKartDB(n); PTR(k, 8) = getCharDB(a + 1); PTR(k, 0x10) = getCharDB(b + 1);
    OSReport("[12] persos %d : kart %d, %d + %d, empreinte %x\n", rang, n, a + 1, b + 1, empreinte);
}

#ifdef DDD
/* DDD range en "ARAM" (sur Wii : MEM2, donc lisible sur place) environ 6 des karts absents des 8 premiers, et note leur place sur 29 bits
   dans la table des fichiers de MRAM.arc. garage(1) y met la vraie adresse le temps de creer les paquets, garage(0) remet la note de DDD. */
void garage(int ouvrir) {
    void *echange = G(0x8080fd5c), *bloc = echange ? PTR(echange, 0x14) : 0, *arc = G(0x803bd5c8); int n = 0;   /* ResMgr::s_mramArchiveSwapper, ResMgr::mspaLoader[MRAM] */
    if (!bloc || !arc) return;
    u32 base = U32(bloc, 0x14) | 0x80000000, taille = U32(echange, 0x18);
    char *f = PTR(arc, 0x4c); for (u32 i = U32(PTR(arc, 0x44), 8); i; i--, f += 0x14) { u32 a = U32(f, 0x10);
        if (ouvrir ? a >> 29 == 1 : a - base < taille) { U32(f, 0x10) = ouvrir ? base + (a & 0x1fffffff) : (a - base) | 0x20000000; n++; } }
    OSReport("[12] garage de DDD %s : %d fichiers en %x\n", ouvrir ? "ouvert" : "referme", n, base);
}
#endif
