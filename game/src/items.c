/* Items: hits on the added karts, what they throw, and the blue shell that goes for the real leader. (Comments below are in French.) */
/* Objets et paquet B : B se fait toucher par les objets ranges dans l'ItemObjMgr de A.
   Dans B, gOBJETS est un leurre : seule sa liste de chocs (+0x2c, 17 mots par kart) est remplie ici, KartGame::DoActionMgr la lit. */
#include "core.h"
#define TRACE(...) ((void)0)   /* mettre OSReport pour voir chaque contact du decor */
u32 etatJeu(void *ctrl, int i);                        JEU(etatJeu, 0x802b15b8)
void posCorps(void *ctrl, int i, f32 *p);              JEU(posCorps, 0x802b1284)
f32 *mtxCorps(int i);                                  JEU(mtxCorps, 0x80225804)
void disparaitre(void *objet, int effet);              JEU(disparaitre, 0x802145f4)
void sonChoc(void *objet, int i);                      JEU(sonChoc, 0x80219f8c)
void *apparaitre(void *mgr, u32 genre, f32 *p, f32 *v);JEU(apparaitre, 0x8020926c)
int getStatus2Kart(int joueur);                        /* digits.c : le kart de ce joueur */
#define VIRTUEL(o, n) PTR(PTR(o, 0), n)
/* ItemObj : +0x7c genre, +0x118 etat, +0x120 proprietaire, +0x134 karts touches, +0x138 karts touchables, +0x140 reaction.
   Les deux masques sont indexes par kart : B prend les bits 8 a 11 (le jeu y met 1 partout sauf le lanceur). */
/* ponytail: 24 cases pour les objets et 8 pour le decor ; au-dela, deux karts partagent une case et l'un peut passer au travers juste apres l'autre. */
#define CASE(k) (0x100u << (k) % 24)
#define BIT(i) CASE(pq->premier + (i))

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
            if (U32(o, 0x7c) == 15) U32(o, 0x31c) = 8 + pq->premier + i;   /* le faux cube aussi, et ses eclairs rouges suivent ce kart a chaque image : numero general, lu par placeTouche */
            sonChoc(o, i);
            OSReport("[12] objet genre %d etat %d touche B%d, reaction %d, disparait %d\n", U32(o, 0x7c), U32(o, 0x118), pq->premier + i, U32(o, 0x140), fini);
            if (fini) { sortir(); disparaitre(o, 1); entrer(); }
        }
    }
    sortir(); }
}

/* ItemFakeItemBox::doDisappear : ou sont les eclairs rouges. Avec le numero dans le paquet, ils allaient sur le kart du jeu de meme numero : le joueur, des que le 9e ou le 17e prenait un faux cube. */
static Paquet *paquetDe(int k);
void placeKart(int k, f32 *p);                         JEU(placeKart, 0x8022581c)     /* ObjUtility::getKartPos, lit gRCM */
//@bl 0x8021ca10 placeTouche
void placeTouche(int k, f32 *p) {
    if (k < 8 || !actif) { placeKart(k & 7, p); return; }
    Paquet *q = paquetDe(k); void *r = gRCM; gRCM = q->rcm; placeKart(k - 8 - q->premier, p); gRCM = r;
}

/* Premier kart de la boucle de chocs d'ItemObjMgr::calc : les listes sont propres, les objets n'ont pas encore bouge. */
//@bl 0x8020a7ec avantChocsA
u32 avantChocsA(void *ctrl, int i) { if (!i && ici()) chocsObjets(gOBJETS); return etatJeu(ctrl, i); }

/* Fonctions du jeu dont on remplace l'entree : l'original reste appelable (premiere instruction rejouee). */
#define ORIGINAL(nom, suite, mot) __asm__(".globl " #nom "\n" #nom ": .long " #mot "\n b " #suite "\n");

/* RivalBodyCtrl : ce kart est-il bien sur la ligne que l'IA vise ? Seul RivalItemCtrl le demande, avant de lancer. Tenu sur notre trajectoire, il en est loin : il gardait son objet 6 secondes, le delai de secours, et ratait la boite suivante. */
int ligneJeu(void *ctrl, f32 seuil);
ORIGINAL(ligneJeu, ligneSuite, 0x9421ffe0) JEU(ligneSuite, 0x80243e5c)
//@b 0x80243e58 surSaLigne
int surSaLigne(void *ctrl, f32 seuil) { return (suivi && !enLigne) || ligneJeu(ctrl, seuil); }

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

/* Carapace bleue (ItemFlyTurtle) : le jeu vise le premier des 8 karts de gRCM ; ici, le premier de tous.
   Champs du jeu : +0x2c8 etape (0 sort du kart, 1 suit la piste et choisit sa cible a chaque image, 2 a 4 cible verrouillee), +0x2cc cible (chez nous 8 et plus : kart en plus),
   +0x348 karts deja arrives, +0x34c choix fige (non nul, find1StKartNo ne fait rien : 1 = choix fait ici, 2 = fige), +0x350 LapChecker. */
#ifdef ESSAI_BLEUE /* essai : une carapace bleue rendue au joueur des qu'il n'a plus rien, toujours pour le meilleur kart en plus */
#define MARGE 100.0f
u8 donner(void *mgr, u32 genre, u32 kart, u32 perso, int, int); JEU(donner, 0x802090f0)
static void essaiBleue(char *mgr) {
    int k = getStatus2Kart(0); u32 t = U32(PTR(rcmA, 0x48 + 4 * k), 0x84);   /* temps de course du joueur, en ms : rien avant le depart */
    if (t > 2000 && t < 3600000 && U32(rcmA, 0x24) % 300 == 0 && !U32(mgr, 0x2cc + 8 * k) && !U32(mgr, 0x2d0 + 8 * k)) donner(mgr, 13, k, U8(PTR(gCTRL, 0xa0 + 4 * k), 0x5b2) ^ 1, 0, 0);
}
#else
#define MARGE .001f        /* en tours, la longueur d'un kart (130 a 280 unites selon le circuit) : cote a cote avec un kart en plus, le joueur n'est pas vise */
#define essaiBleue(mgr) ((void)0)
#endif
static Paquet *paquetDe(int k) { Paquet *q = paquets; while (k - 8 >= q->premier + q->n) q++; return q; }

/* Memes regles que find1StKartNo (0x8023df1c), sur tous les karts : premier non arrive ; dernier arrive si le lanceur est ce premier ; cible gardee si elle vient d'arriver et que le suivant est deja derriere la carapace. */
static void viser(char *o) {
    void *tete = 0, *fin = 0; int arrives = 0, kTete = 0, kFin = 0, deja = U8(o, 0x34c); f32 m = -1e9f;
    if (deja == 2) return;
    for (int k = 0; k < nbCrees; k++) {
        Paquet *q = k < 8 ? 0 : paquetDe(k); void *c = q ? PTR(q->rcm, 0x48 + 4 * (k - 8 - q->premier)) : PTR(rcmA, 0x48 + 4 * k); f32 a = F32(c, 0x54) + (q ? MARGE : 0);
        if (U8(c, 0x29)) { arrives++; if (!fin || U32(c, 0x84) >= U32(fin, 0x84)) { fin = c; kFin = k; } }
        else if (a > m) { m = a; tete = c; kTete = k; }
    }
    U8(o, 0x34c) = 1;
    if (tete && deja && arrives > (int)U32(o, 0x348) && F32(PTR(o, 0x350), 8) > F32(tete, 0x48)) U8(o, 0x34c) = 2;
    else if (tete) U32(o, 0x2cc) = arrives && kTete == (int)U32(o, 0x120) ? kFin : kTete;
    U32(o, 0x348) = arrives;
}

void bleueJeu(void *);
ORIGINAL(bleueJeu, bleueSuite, 0x9421fff0) JEU(bleueSuite, 0x8023d3f8)
//@b 0x8023d3f4 bleue
void bleue(char *o) {
    int etape = U32(o, 0x2c8), k;
    if (!ici() || !etape) { bleueJeu(o); return; }         /* etape 0 : la carapace suit son lanceur, qui est dans A */
    if (etape == 1) viser(o);
    k = U32(o, 0x2cc);
    if (k < 8) bleueJeu(o);
    else { /* le code du jeu tourne sur le paquet de la cible. Pas entrer() : son leurre de gOBJETS perdrait la carapace quand elle explose */
        Paquet *q = paquetDe(k); void *ctrl = gCTRL;
        gRCM = q->rcm; gCTRL = q->ctrl; U32(o, 0x2cc) = k - 8 - q->premier;
        bleueJeu(o);
        gRCM = rcmA; gCTRL = ctrl; U32(o, 0x2cc) = k;
        if (U32(o, 0x2c8) == 4 && U32(o, 0x138) != -1u) U32(o, 0x138) = CASE(k - 8);   /* le jeu vient d'y mettre le bit du kart de A de meme numero */
    }
    if (etape == 1 && U32(o, 0x2c8) == 2) OSReport("[12] bleue du kart %d verrouille le kart %d, image %d\n", U32(o, 0x120) + 1, k + 1, U32(rcmA, 0x24));
}

/* Lancers des karts en plus, hors ligne : l'objet nait par occurItem (propriete de personne). Banane et faux cube restent la ou ils tombent ; carapaces et bob-omb passent ensuite en etat "lachee",
   avec le kart en plus comme lanceur le temps d'initRelease, seule fonction qui lit son corps. */
void sansChoc(void *objet);                            JEU(sansChoc, 0x80215e78)
f32 longueur(const f32 *);                             JEU(longueur, 0x800aa4a0)
void vitesseKart(int i, f32 *v);                       JEU(vitesseKart, 0x8022592c)
int departDonne(void *rcm);
enum { VERTE = 0, ROUGE = 2, BANANE = 3, BOMBE = 8, FAUX = 15 };
#define LIBRES(mgr, g) U32(mgr, 0x4f0 + 12 * (g) + 8)
#define MOUVANTS(mgr, g) U32(mgr, 0x73c + 12 * (g) + 8)   /* lances ou poses, par genre ; +0x7fc : en tout. Au-dela de 16, ou du maximum du genre, le jeu efface le plus vieux : peut-etre celui du joueur */
static int possible(char *mgr, int g) {                /* la reserve et les places en piste servent d'abord aux 8 karts du jeu */
    static const u8 MAX[] = {[VERTE] = 4, [ROUGE] = 3, [BANANE] = 7, [BOMBE] = 1, [FAUX] = 4};
    return LIBRES(mgr, g) >= (g == BOMBE ? 2 : 3) && MOUVANTS(mgr, g) < MAX[g] && U32(mgr, 0x804) < 11;
}

static void *lancer(char *mgr, int i, int genre, const f32 *cible) {
    int vole = genre != BANANE && genre != FAUX; f32 p[3], v[3] = {0, 0, 0}, d = vole ? 200 : -250;
    entrer(); { f32 *m = mtxCorps(i); posCorps(bCtrl, i, p); for (int j = 0; j < 3; j++) p[j] += m[4 * j + 2] * d + m[4 * j + 1] * 40; } sortir();
    void *o = apparaitre(mgr, genre, p, v);
    if (!o || !vole) return o;
    U32(o, 0x118) = 2; U32(o, 0x11c) = 0; copier((char *)o + 0x144, (void *)0x8035fdb0, 12); sansChoc(o);
    U32(o, 0x120) = i; U8(o, 0x124) = 0;
    entrer(); ((void (*)(void *))VIRTUEL(o, 0x58))(o); sortir();
    U32(o, 0x120) = -1; U32(o, 0x138) = ~BIT(i);
    if (genre == VERTE) { /* visee : meme vitesse, tournee vers le kart vise */
        f32 *u = &F32(o, 0x70), c[3] = {cible[0] - p[0], 0, cible[2] - p[2]}, k = longueur(u) / longueur(c); u[0] = c[0] * k; u[2] = c[2] * k;
    }
    if (genre == ROUGE) for (int k = 0; k < 8; k++) if (U32(PTR(rcmA, 0x48 + 4 * k), 0x88) == 8) U32(o, 0x120) = k;   /* elle cherche, parmi les 8 du jeu, un kart mieux classe que son lanceur : on la prete au dernier */
    return o;
}

/* Une chance de lancer toutes les DELAI images par kart. Un kart du jeu devant : carapace verte, parfois rouge ou bob-omb quand on est mal place. Derriere : banane ou faux cube. */
#define DELAI 600
static void lancers(char *mgr) {
    if (!departDonne(rcmA)) { CHAQUE for (int i = 0; i < NB; i++) pq->attente[i] = DELAI + (pq->premier + i) * 170 % 1200; return; }   /* pas RaceMgr +0x18 : il dit vrai des l'intro du circuit, et l'attente restait a -1 : plus aucun lancer dans DDD */
    CHAQUE
    for (int i = 0; i < NB; i++) {
        if (pq->attente[i]) { pq->attente[i]--; continue; }
        pq->attente[i] = 30;
        f32 b[3], av[3], vise[3]; int vu = 0, genre; u32 libre;
        entrer(); posCorps(bCtrl, i, b); { f32 *m = mtxCorps(i); for (int j = 0; j < 3; j++) av[j] = m[4 * j + 2]; }
        libre = (etatJeu(bCtrl, i) & 0x2000) && !U32(PTR(bCtrl, 0xa0 + 4 * i), 0x584); sortir();
        if (!libre) continue;
        for (int k = 0; k < 8; k++) {
            f32 a[3]; posCorps(gCTRL, k, a);
            f32 x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2], d2 = x * x + z * z, s = x * av[0] + z * av[2];
            if (y > 400 || y < -400 || d2 > 3000.f * 3000.f || d2 < 300.f * 300.f) continue;
            if (s > 0 && s * s > .85f * d2) {   /* cone de 22 degres ; vise ou le kart sera a l'arrivee (carapace : environ 110 par image) */
                vu = 1; f32 w[3], t[3] = {x, y, z}; t[0] = longueur(t) / 110; vitesseKart(k, w);
                for (int j = 0; j < 3; j++) vise[j] = a[j] + w[j] * t[0];
                break;
            }
            if (s < 0 && s * s > .8f * d2) vu = -1;
        }
        if (!vu) continue;
        f32 moi = F32(PTR(rcmB, 0x48 + 4 * i), 0x54); int devant = 0; u32 h = (U32(rcmA, 0x24) * 31 + pq->premier + i) * 0x9e3779b1u >> 16; h = h * 100 >> 16;
        for (int k = 0; k < nbCrees; k++) { Paquet *q = k < 8 ? 0 : paquetDe(k); devant += F32(PTR(q ? (char *)q->rcm : (char *)rcmA, 0x48 + 4 * (q ? k - 8 - q->premier : k)), 0x54) > moi; }
        if (vu < 0) genre = h < 45 && possible(mgr, FAUX) ? FAUX : BANANE;
        else genre = h < 15 && devant * 2 > nbCrees && possible(mgr, BOMBE) ? BOMBE : h < 40 && devant * 4 > nbCrees && possible(mgr, ROUGE) ? ROUGE : VERTE;
        if (!possible(mgr, genre)) continue;
        void *o = lancer(mgr, i, genre, vise);
        if (o) pq->attente[i] = DELAI;
        OSReport("[12] B%d lance genre %d : %x, place %d, en piste %d\n", pq->premier + i, genre, o, devant + 1, U32(mgr, 0x804));
    }
}

#ifdef ESSAI_TRACE /* essai : ce que les 8 karts du jeu sortent de leurs mains (lance, pose, mange ou perdu) */
static void tenus(char *mgr) {
    static void *eu[16]; static u8 quoi[16];
    for (int i = 0; i < 16; i++) { void *o = PTR(mgr, 0x2cc + 4 * i); if (eu[i] && o != eu[i]) OSReport("[O] image %d kart %d genre %d\n", U32(rcmA, 0x24), i / 2 + 1, quoi[i]); eu[i] = o; if (o) quoi[i] = U32(o, 0x7c); }
}
#else
#define tenus(mgr) ((void)0)
#endif

#ifdef ESSAI_FAUX /* essai : toutes les 400 images, un faux cube tombe devant le kart ESSAI_FAUX (9 et plus) */
static void essaiFaux(char *mgr) {
    Paquet *q = paquetDe(ESSAI_FAUX - 1); char *k = PTR(q->ctrl, 0xa0 + 4 * (ESSAI_FAUX - 9 - q->premier)); f32 p[3], v[3] = {0, 0, 0};
    if (!U8(PTR(rcmA, 0x18), 0x28) || U32(rcmA, 0x24) % 400 || !LIBRES(mgr, 15)) return;
    for (int j = 0; j < 3; j++) p[j] = F32(k, 0x23c + 4 * j) + F32(k, 0x118 + 16 * j) * 350 + (j == 1) * 60;
    OSReport("[12] essai : faux cube devant le kart %d : %x\n", ESSAI_FAUX, apparaitre(mgr, 15, p, v));
}
#else
#define essaiFaux(mgr) ((void)0)
#endif

void calcObjets(void *);                               JEU(calcObjets, 0x8020a540)
//@bl 0x80188c50 objets
void objets(void *mgr) { tenus(mgr); if (ici() && !enLigne) lancers(mgr); if (ici()) { essaiBleue(mgr); essaiFaux(mgr); } calcObjets(mgr); }

/* Decor : meme parcours que la fin de GeographyObjManager::calc. Resultat garde a part : entrer() le recopie dans leurreDecor.
   On n'appelle pas doKartColCallBack (+0x74) ni ne pose les bits 0 a 7 : boites et champignons ignorent B, ils ne servent que A. */
#define decorB (pq->decor)
u8 toucheDecor(void *o, f32 *p, f32 r, f32 *vers);     JEU(toucheDecor, 0x801f720c)
void marquerTouche(void *o, int i);                    JEU(marquerTouche, 0x801f7440)
void oublierTouche(void *o, int i);                    JEU(oublierTouche, 0x801f7490)
void calcDecor(void *);                                JEU(calcDecor, 0x801f35d4)
/* Une IA du jeu tenue sur sa trajectoire ne braque plus vers les boites a objets, et le peloton les trouve cassees : elle jouait un tiers d'objets en moins, la moitie a Mushroom Bridge. Les mains vides, a moins de 300 d'une boite, meme cassee, sa roulette part. */
u8 aUnObjet(void *ctrl, int i);                        JEU(aUnObjet, 0x802b16e4)      /* KartCtrl::CheckItem */
u8 peutTirer(void *mgr, int i, u32 genre);             JEU(peutTirer, 0x8020b5fc)     /* ItemObjMgr::IsAvailableRollingSlot */
void tirer1(void *mgr, int i, int);                    JEU(tirer1, 0x8020b7d0)        /* ItemObjMgr::startItemShuffleSingle */
static void ramasser(char *mgr) {
    static const u16 LISTES[] = {0x380, 0x350, 0x368};
    for (int i = 0; i < 8; i++) {
        char *k = PTR(gCTRL, 0xa0 + 4 * i); if (!iaTenue(i) || U32(k, 0x584) || aUnObjet(gCTRL, i) || !peutTirer(gOBJETS, i, 1)) continue;
        for (int q = 0, fait = 0; q < 3 && !fait; q++) for (void *l = PTR(mgr, LISTES[q]); l && !fait; l = PTR(l, 0xc)) {
            void *o = PTR(l, 0); u32 g = U32(o, 0x10c); f32 x = F32(o, 4) - F32(k, 0x23c), y = F32(o, 8) - F32(k, 0x240), z = F32(o, 12) - F32(k, 0x244);
            if ((g == 1 || g == 12) && x * x + y * y + z * z < 300.f * 300.f) { tirer1(gOBJETS, i, 0); fait = 1; }
        }
    }
}
/* Regle du jeu (ObjUtility, 0x80225f04) : a plus de 7000 de tout joueur, un kart IA passe a travers ce qui roule ou bouge (listes 0x350 et 0x368). Sans elle, les karts en plus se faisaient faucher par les voitures loin de tout le monde. */
static int loin(const f32 *p) {
    for (int q = 0; q < S16(PTR(rcmA, 0x38), 0x20); q++) {
        f32 *j = &F32(PTR(rcmA, 0x48 + 4 * getStatus2Kart(q)), 0x5c), x = j[0] - p[0], y = j[1] - p[1], z = j[2] - p[2];
        if (x * x + y * y + z * z <= 7000.f * 7000.f) return 0;
    }
    return 1;
}
//@bl 0x80188af0 decor
void decor(char *mgr) {
    static const u16 LISTES[] = {0x380, 0x350, 0x368};
    calcDecor(mgr); if (suivi && !enLigne && departDonne(rcmA)) ramasser(mgr);
    if (!ici() || enLigne) return; /* en ligne : ni lancer ni decor, l'autre ecran ne le saurait pas */
    CHAQUE { zero(decorB, sizeof decorB); entrer();
    for (int i = 0; i < NB; i++) {
        f32 p[3], r, *vers = &F32(decorB, 0x2c8 + 12 * i);
        if (!(etatJeu(bCtrl, i) & 0x2000)) continue;
        r = sphere(i, p);
        for (int k = 0, n = loin(p) ? 1 : 3; k < n; k++) for (void *l = PTR(mgr, LISTES[k]); l; l = PTR(l, 0xc)) {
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

/* Ecrase par un Thwomp (KartDossin) : le kart reste colle tant que le Thwomp n'a pas leve le drapeau de son numero, au bout de ses getReleaseFrame images (100).
   Le Thwomp ne compte que pour les 8 karts du jeu : un kart en plus restait ecrase pour toujours. On compte ici, dans +0x16, libre a cette etape. */
u8 tstDrapeau(void *o, int i);                         JEU(tstDrapeau, 0x801f74b8)    /* GeographyObj::tstUserFlg1 */
//@bl 0x802c3360 relacher
u32 relacher(void *o, int i) {
    if (!dansB) return tstDrapeau(o, i);
    return ++U16(PTR(PTR(gCTRL, 0xa0 + 4 * i), 0xbc), 0x16) > ((int (*)(void *))VIRTUEL(o, 0x8c))(o);
}

/* Trace : qui de A se fait toucher par un objet sans proprietaire (donc de B, ou du decor). */
//@bl 0x8020a928 noterChocA
void noterChocJeu(void *, void **, int); JEU(noterChocJeu, 0x8020ae50)
void noterChocA(void *mgr, void **l, int i) {
    void *o = PTR(*l, 0); if (U32(o, 0x120) == -1u) OSReport("[12] objet de B genre %d etat %d touche A%d\n", U32(o, 0x7c), U32(o, 0x118), i);
    noterChocJeu(mgr, l, i);
}
