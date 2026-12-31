/* Objets et paquet B : B se fait toucher par les objets ranges dans l'ItemObjMgr de A.
   Dans B, gOBJETS est un leurre : seule sa liste de chocs (+0x2c, 17 mots par kart) est remplie ici, KartGame::DoActionMgr la lit. */
#include "douze.h"
#define TRACE(...) ((void)0)   /* mettre OSReport pour voir chaque contact du decor */
u32 etatJeu(void *ctrl, int i);                        JEU(etatJeu, 0x802b15b8)
void posCorps(void *ctrl, int i, f32 *p);              JEU(posCorps, 0x802b1284)
f32 *mtxCorps(int i);                                  JEU(mtxCorps, 0x80225804)
void disparaitre(void *objet, int effet);              JEU(disparaitre, 0x802145f4)
void sonChoc(void *objet, int i);                      JEU(sonChoc, 0x80219f8c)
void *apparaitre(void *mgr, u32 genre, f32 *p, f32 *v);JEU(apparaitre, 0x8020926c)
#define VIRTUEL(o, n) PTR(PTR(o, 0), n)
/* ItemObj : +0x7c genre, +0x118 etat, +0x120 proprietaire, +0x134 karts touches, +0x138 karts touchables, +0x140 reaction.
   Les deux masques sont indexes par kart : B prend les bits 8 a 11 (le jeu y met 1 partout sauf le lanceur). */
/* ponytail: 24 cases pour les objets et 8 pour le decor ; au-dela, deux karts partagent une case et l'un peut passer au travers juste apres l'autre. */
#define BIT(i) (0x100u << ((pq->premier + (i)) % 24))

/* Sphere de choc du kart, comme GeographyObjManager::calc : tables par modele de kart (rayon, haut, avant). */
static f32 sphere(int i, f32 *p) {
    u32 k = 4 * U32(PTR(infoB, 0x30 + 0x18 * i), 0); f32 *m = mtxCorps(i), h = F32(0x8035d908, k), a = F32(0x8035d95c, k);
    posCorps(bCtrl, i, p); for (int j = 0; j < 3; j++) p[j] += m[4 * j + 1] * h + m[4 * j + 2] * a;
    return F32(0x8035d8b4, k);
}

static void chocsObjets(char *mgr) {
    CHAQUE { zero(pq->objets, sizeof pq->objets); entrer();
    for (int i = 0; i < NB; i++) {
        f32 p[3], r;
        if (!(etatJeu(bCtrl, i) & 0x2000)) continue;
        r = sphere(i, p);
        for (int k = 0; k < 16; k++) for (void *l = PTR(mgr, 0x3e8 + 12 * k); l; l = PTR(l, 0xc)) {
            void *o = PTR(l, 0);
            if (!(U32(o, 0x138) & BIT(i)) || !((u8 (*)(void *, int, f32 *, f32))VIRTUEL(o, 0xc0))(o, i, p, r)) continue;
            PTR(pq->objets, 0x44 * i + 4 * U32(o, 0x140)) = o; U32(o, 0x134) |= BIT(i);
            /* la bombe retient le numero du kart pour y coller l'explosion : -1 = sur place */
            int fini = ((u8 (*)(void *, int))VIRTUEL(o, 0xb0))(o, U32(o, 0x7c) == 8 ? -1 : i) & 0xff;
            sonChoc(o, i);
            OSReport("[12] objet genre %d etat %d touche B%d, reaction %d, disparait %d\n", U32(o, 0x7c), U32(o, 0x118), pq->premier + i, U32(o, 0x140), fini);
            if (fini) { sortir(); disparaitre(o, 1); entrer(); }
        }
    }
    sortir(); }
}

/* Premier kart de la boucle de chocs d'ItemObjMgr::calc : les listes sont propres, les objets n'ont pas encore bouge. */
//@bl 0x8020a7ec avantChocsA
u32 avantChocsA(void *ctrl, int i) { if (!i && ici()) chocsObjets(gOBJETS); return etatJeu(ctrl, i); }

/* Fonctions du jeu dont on remplace l'entree : l'original reste appelable (premiere instruction rejouee). */
#define ORIGINAL(nom, suite, mot) __asm__(".globl " #nom "\n" #nom ": .long " #mot "\n b " #suite "\n");

/* KartGame::ItemWatchMan recompense le lanceur : son numero (A, ou -1 s'il n'y en a pas) n'existe pas dans B. */
void guetteurJeu(void *, void *);
ORIGINAL(guetteurJeu, guetteurSuite, 0x9421ffe0) JEU(guetteurSuite, 0x802aebf4)
//@b 0x802aebf0 guetteur
void guetteur(void *jeu, void *o) { coupObjet(jeu, o); if (!actif || (!dansB && o && U32(o, 0x120) < 8)) guetteurJeu(jeu, o); }

/* Eclair : MakeThunder frappe tous les karts du KartCtrl sauf le lanceur ; un corps vide sert de lanceur pour l'autre paquet. */
void eclairJeu(void *); JEU(eclairJeu, 0x802c7e6c)
static u32 corpsVide[0x5b8 / 4]; static void *lanceurVide = corpsVide;
//@bl 0x802af230 eclair
//@bl 0x802bcc9c eclair
void eclair(void *t) {
    eclairJeu(t);
    if (ici()) { CHAQUE { entrer(); eclairJeu(&lanceurVide); sortir(); } OSReport("[12] eclair de A sur B\n"); }
    else if (dansB) { sortir(); eclairJeu(&lanceurVide); entrer(); OSReport("[12] eclair de B sur A\n"); }
}

/* Lancers des karts B : l'objet nait par occurItem (propriete de personne), la carapace passe ensuite en etat "lachee"
   avec le kart B comme lanceur le temps d'initRelease, seule fonction qui lit son corps. */
void sansChoc(void *objet);                            JEU(sansChoc, 0x80215e78)
f32 longueur(const f32 *);                             JEU(longueur, 0x800aa4a0)
void vitesseKart(int i, f32 *v);                       JEU(vitesseKart, 0x8022592c)
#define CARAPACE 0
#define BANANE 3
#define LIBRES(mgr, g) U32(mgr, 0x4f0 + 12 * (g) + 8)

static void *lancer(char *mgr, int i, int genre, const f32 *cible) {
    f32 p[3], v[3] = {0, 0, 0}, d = genre == CARAPACE ? 200 : -250;
    if (LIBRES(mgr, genre) < 3) return 0;                  /* la reserve sert d'abord aux karts de A */
    entrer(); { f32 *m = mtxCorps(i); posCorps(bCtrl, i, p); for (int j = 0; j < 3; j++) p[j] += m[4 * j + 2] * d + m[4 * j + 1] * 40; } sortir();
    void *o = apparaitre(mgr, genre, p, v);
    if (!o || genre != CARAPACE) return o;
    U32(o, 0x118) = 2; U32(o, 0x11c) = 0; copier((char *)o + 0x144, (void *)0x8035fdb0, 12); sansChoc(o);
    U32(o, 0x120) = i; U8(o, 0x124) = 0;
    entrer(); ((void (*)(void *))VIRTUEL(o, 0x58))(o); sortir();
    U32(o, 0x120) = -1; U32(o, 0x138) = ~BIT(i);
    { /* visee : meme vitesse, tournee vers le kart vise */
        f32 *u = &F32(o, 0x70), c[3] = {cible[0] - p[0], 0, cible[2] - p[2]}, k = longueur(u) / longueur(c); u[0] = c[0] * k; u[2] = c[2] * k;
    }
    return o;
}

/* Une chance de lancer toutes les DELAI images par kart : carapace si un kart de A est devant, banane s'il est derriere. */
#define DELAI 600
static void lancers(char *mgr) {
    if (!U8(PTR(rcmA, 0x18), 0x28)) { CHAQUE for (int i = 0; i < NB; i++) pq->attente[i] = DELAI + (pq->premier + i) * 170 % 1200; return; }
    CHAQUE
    for (int i = 0; i < NB; i++) {
        if (pq->attente[i]) { pq->attente[i]--; continue; }
        pq->attente[i] = 30;
        f32 b[3], av[3], vise[3]; int genre = -1; u32 libre;
        entrer(); posCorps(bCtrl, i, b); { f32 *m = mtxCorps(i); for (int j = 0; j < 3; j++) av[j] = m[4 * j + 2]; }
        libre = (etatJeu(bCtrl, i) & 0x2000) && !U32(PTR(bCtrl, 0xa0 + 4 * i), 0x584); sortir();
        if (!libre) continue;
        for (int k = 0; k < 8; k++) {
            f32 a[3]; posCorps(gCTRL, k, a);
            f32 x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2], d2 = x * x + z * z, s = x * av[0] + z * av[2];
            if (y > 400 || y < -400 || d2 > 3000.f * 3000.f || d2 < 300.f * 300.f) continue;
            if (s > 0 && s * s > .85f * d2) {   /* cone de 22 degres ; vise ou le kart sera a l'arrivee (carapace : environ 110 par image) */
                genre = CARAPACE; f32 w[3], t[3] = {x, y, z}; t[0] = longueur(t) / 110; vitesseKart(k, w);
                for (int j = 0; j < 3; j++) vise[j] = a[j] + w[j] * t[0];
                break;
            }
            if (s < 0 && s * s > .8f * d2) genre = BANANE;
        }
        if (genre < 0) continue;
        void *o = lancer(mgr, i, genre, vise);
        if (o) pq->attente[i] = DELAI;
        OSReport("[12] B%d lance genre %d : %x\n", pq->premier + i, genre, o);
    }
}

void calcObjets(void *);                               JEU(calcObjets, 0x8020a540)
//@bl 0x80188c50 objets
void objets(void *mgr) { if (ici() && !suivi) lancers(mgr); calcObjets(mgr); }

/* Decor : meme parcours que la fin de GeographyObjManager::calc. Resultat garde a part : entrer() le recopie dans leurreDecor.
   On n'appelle pas doKartColCallBack (+0x74) ni ne pose les bits 0 a 7 : boites et champignons ignorent B, ils ne servent que A. */
#define decorB (pq->decor)
u8 toucheDecor(void *o, f32 *p, f32 r, f32 *vers);     JEU(toucheDecor, 0x801f720c)
void marquerTouche(void *o, int i);                    JEU(marquerTouche, 0x801f7440)
void oublierTouche(void *o, int i);                    JEU(oublierTouche, 0x801f7490)
void calcDecor(void *);                                JEU(calcDecor, 0x801f35d4)
//@bl 0x80188af0 decor
void decor(char *mgr) {
    static const u16 LISTES[] = {0x380, 0x350, 0x368};
    calcDecor(mgr); if (!ici() || suivi) return; /* en ligne : ni lancer ni decor, l'autre ecran ne le saurait pas */
    CHAQUE { zero(decorB, sizeof decorB); entrer();
    for (int i = 0; i < NB; i++) {
        f32 p[3], r, *vers = &F32(decorB, 0x2c8 + 12 * i);
        if (!(etatJeu(bCtrl, i) & 0x2000)) continue;
        r = sphere(i, p);
        for (int k = 0; k < 3; k++) for (void *l = PTR(mgr, LISTES[k]); l; l = PTR(l, 0xc)) {
            void *o = PTR(l, 0);
            if (!(U32(o, 0xf0) & 0x100u << i) || U16(o, 0x11c) & 0x80) continue;
            if (!toucheDecor(o, p, r, vers)) { oublierTouche(o, 8 + i); continue; }
            marquerTouche(o, 8 + i);
            F32(decorB, 0x2a8 + 4 * i) = longueur(vers);
            void **c = &PTR(decorB, 0x28 + 0x50 * i + 4 * U32(o, 0x58)); *c = o;
            TRACE("[12] decor %x reaction %d touche B%d\n", U32(o, 0x10c), U32(o, 0x58), i);
        }
    }
    sortir(); }
}

/* Trace : qui de A se fait toucher par un objet sans proprietaire (donc de B, ou du decor). */
//@bl 0x8020a928 noterChocA
void noterChocJeu(void *, void **, int); JEU(noterChocJeu, 0x8020ae50)
void noterChocA(void *mgr, void **l, int i) {
    void *o = PTR(*l, 0); if (U32(o, 0x120) == -1u) OSReport("[12] objet de B genre %d etat %d touche A%d\n", U32(o, 0x7c), U32(o, 0x118), i);
    noterChocJeu(mgr, l, i);
}
