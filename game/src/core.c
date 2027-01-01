/* The heart of the mod: runs the game several times, 8 karts at a time, and makes one race of it. (Comments below are in French.) */
#include "core.h"

u8 dansB;
u8 actif;
void *rcmA;
#ifndef DDD
Paquet paquets[MAX_PAQUETS];
#endif
Paquet *pq = paquets; int nPaquets, nbKarts = KARTS, nbCrees;
u32 tempsB; static u32 debutB;
static void *aCtrl, *aFeel, *aObjets, *aDecor;
/* Leurres : les tableaux d'objets et de chocs du decor sont ranges par numero de kart, B ne doit pas lire ceux de A. */
static u32 leurreObjets[0x828 / 4], leurreDecor[0x4a4 / 4], tirageVide[8];
static u32 image, chocs;
extern u8 rangAffiche[8];
u8 rangVrai[8];                       /* 1 a KARTS, montre par digits.c ; rangAffiche s'arrete a 8 pour le jeu */
static int vues;                      /* 1 joueur, ou 2 en ecran partage */

void zero(void *d, u32 n) { u32 *a = d; for (n >>= 2; n; n--) *a++ = 0; }
void copier(void *d, const void *s, u32 n) { u32 *a = d; const u32 *b = s; for (n >>= 2; n; n--) *a++ = *b++; }
static void echangerRivaux(void) {
    static const struct { u32 *p; u32 n; } P[] = { {(u32 *)0x803d2b94, 0x12c / 4}, {(u32 *)0x803d42d4, 4}, {(u32 *)0x803d4328, 4}, {(u32 *)0x803d5f48, 6} };
    u32 *s = rival;
    for (int i = 0; i < 4; i++) for (u32 k = 0; k < P[i].n; k++, s++) { u32 t = *s; *s = P[i].p[k]; P[i].p[k] = t; }
}
void entrer(void) {
    debutB = tb();
    copier(rcmB, rcmA, 0x1c); copier((char *)rcmB + 0x20, (char *)rcmA + 0x20, 0x18); copier((char *)rcmB + 0x3c, (char *)rcmA + 0x3c, 0x0c);
    aCtrl = gCTRL; aFeel = gFEEL; aObjets = gOBJETS; aDecor = gDECOR;
    copier(leurreDecor, aDecor, 0x4a4); copier((char *)leurreDecor + 0x28, (char *)pq->decor + 0x28, 0x328); copier((char *)leurreObjets + 0x2c, pq->objets, sizeof pq->objets);
    gRCM = rcmB; gCTRL = bCtrl; gFEEL = bFeel; gOBJETS = leurreObjets; gDECOR = leurreDecor; echangerRivaux(); reseauCache(); dansB = 1;
    if (bCtrl) U32(bCtrl, 0x224) = U32(aCtrl, 0x224); /* depart et pause */
}
void sortir(void) { bFeel = gFEEL; gRCM = rcmA; gCTRL = aCtrl; gFEEL = aFeel; gOBJETS = aObjets; gDECOR = aDecor; echangerRivaux(); reseauRendu(); dansB = 0; tempsB += tb() - debutB; }
int ici(void) { return actif && gRCM == rcmA && !dansB; }

static void creerPaquet(void *rcm);
static void creer(void *rcm) {
    void *info = PTR(rcm, 0x38); int reste = (EN_LIGNE ? nbEnLigne : nbKarts) - 8; vues = S16(info, 0x20);
    actif = 0; nPaquets = 0; nbCrees = 8; page = 0;
#ifdef DDD
    suivi = 0; enLigne = EN_LIGNE;
#endif
    OSReport("[12] course : %d karts, %d camera, place libre %d Ko\n", S16(info, 0x1c), vues, placeLibre(PTR(rcm, 0x28)) >> 10);
    if (S16(info, 0x1c) != 8 || vues < 1 || vues > 2) return;
    rcmA = rcm;
#ifdef DDD /* hors ligne : seulement en Grand Prix 150 (RaceInfo : mode, cylindree, demonstration de l'ecran titre), meme a 8 karts ; sans trajectoire, l'IA du jeu */
    if (!enLigne && niveau >= 0 && U32(info, 8) == 2 && U32(info, 0x10) == 2 && !U32(info, 0x28)) suivrePret(niveau);
#endif
    if (reste <= 0) return;
#ifdef DDD
    if (enLigne && !suivrePret(nivEnLigne)) return;
#endif
    preparerChiffres();
    u32 t0 = tb(); debuterPersos(info); garage(1);
    for (pq = paquets; reste > 0 && pq < paquets + MAX_PAQUETS; pq++) {
        NB = reste < PAR_PAQUET ? reste : PAR_PAQUET; pq->premier = nbCrees - 8;
        if (placeLibre(PTR(rcm, 0x28)) < 1024 * (1024 + 340 * NB)) { OSReport("[12] plus de place : arret a %d karts\n", nbCrees); break; }
        creerPaquet(rcm); reste -= NB; nbCrees += NB; nPaquets++;
        OSReport("[12] paquet %d cree : %d karts, libre %d Ko\n", nPaquets, nbCrees, placeLibre(PTR(rcm, 0x28)) >> 10);
    }
    garage(0); pq = paquets; actif = nPaquets > 0; OSReport("[12] %d karts crees en %d us\n", nbCrees - 8, (tb() - t0) * 2 / 81);
}
static void creerPaquet(void *rcm) {
    void *info = PTR(rcm, 0x38); int i;
    bCtrl = bFeel = 0;
    copier(infoB, info, 0x2a0); S16(infoB, 0x1c) = NB; S16(infoB, 0x1e) = 0; S16(infoB, 0x110) = S16(infoB, 0x112) = -1;
    for (i = 0; i < 8; i++) { S16(infoB, 0xf0 + 2 * i) = i; S16(infoB, 0x100 + 2 * i) = 0; }
    for (i = 0; i < NB; i++) persoSuivant((char *)infoB + 0x30 + 0x18 * i); /* cast.c */
    copier(rcmB, rcm, 0x100); PTR(rcmB, 0x38) = infoB;
    for (i = 0; i < 8; i++) U32(rcmB, 0x48 + 4 * i) = U32(rcmB, 0x68 + 4 * i) = 0;
    void *rdA = PTR(rcm, 0x1c); copier(drawerB, rdA, 0x64); U32(drawerB, 0x40) = NB; PTR(rcmB, 0x1c) = drawerB;
    copier(rival, (void *)0x803d2b94, 0); for (i = 0; i < 0x164 / 4; i++) rival[i] = 0;
    { u32 *s = rival; const u32 *q[4] = {(u32 *)0x803d2b94, (u32 *)0x803d42d4, (u32 *)0x803d4328, (u32 *)0x803d5f48}; const int n[4] = {0x12c / 4, 4, 4, 6}; for (i = 0; i < 4; i++) for (int k = 0; k < n[i]; k++) *s++ = q[i][k]; }
    zero(pq->decor, sizeof pq->decor); zero(pq->objets, sizeof pq->objets); for (i = 0; i < 8; i++) pq->attente[i] = -1; /* aucun lancer avant le decompte : la reserve d'objets n'est pas encore prete */
    zero(leurreObjets, sizeof leurreObjets); for (i = 0; i < 16; i++) { PTR(leurreObjets, 0x35c + 4 * i) = tirageVide; U32(leurreObjets, 0x24c + 8 * i) = 0x10; }
    entrer(); U32(0x803d5f58, 0) = 0; gFEEL = 0; U8(gPILOTES, 0x7f4) = 0; chargerCous(G(0x803d5ee8));
    kd = nouveau(NB * 0x178); PTR(drawerB, 0x44) = kd; char *kdA = PTR(rdA, 0x44);
    for (i = 0; i < NB; i++) { ctKartDrawer(kd + i * 0x178); creerDrawer(kd + i * 0x178, i, vues, U16(kdA, 0x1a), 0); }
    for (i = 0; i < NB; i++) {
        char *k = (char *)infoB + 0x30 + 0x18 * i;
        PTR(rcmB, 0x48 + 4 * i) = ctChecker(nouveau(0xc0), i, k, S16(PTR(rcm, 0x44), 0x50e), S16(rcm, 0x2e));
        PTR(rcmB, 0x68 + 4 * i) = ctLoader(nouveau(0xb7c), i, k, U16(kdA, 0x1a), 0, 0);
    }
    S16(infoB, 0x20) = 0; bCtrl = makeKartCtrl(); zero(bCtrl, 0x230);
    { u16 inscrits = U16(0x803d54f0, 0); DynamicsInit(bCtrl, U8(0x803d5618, 0)); U16(0x803d54f0, 0) = inscrits; }
    for (i = 0; i < NB; i++) { /* mode muet du jeu, celui des fantomes */
        void *son = PTR(PTR(bCtrl, 0x1a0 + 4 * i), 0), *corps = PTR(bCtrl, 0xa0 + 4 * i); U8(son, 0x66) = 2;
        for (int k = 0; k < 2; k++) PTR(PTR(PTR(corps, 0x18 + 4 * k), 0x6c0), 0x7c) = son;
    }
    S16(infoB, 0x20) = vues;
    copier((char *)bCtrl + 0x200, (char *)aCtrl + 0x200, 0x10);
    PSMTXIdentity((void *)0x803b6db0); createKartModel(rcmB);
    for (i = 0; i < NB; i++) copier(kd + i * 0x178 + 0x30, kdA + 0x178 + 0x30, 0x10);
    sortir();
}

/* Fin de course : les karts en plus partent juste avant le tas de course du jeu. Plus tard, leurs destructeurs casseraient la course suivante deja chargee. */
void effacerEtiquettes(void *debug);              JEU(effacerEtiquettes, 0x80189bb8)
//@bl 0x80188ffc finCourse
void finCourse(void *debug) { actif = 0; nPaquets = 0; tasFini(); effacerEtiquettes(debug); } /* dans ~RaceMgr : DDD remplace ~RaceApp */

//@bl 0x80186f7c apresLumieres
void apresLumieres(void *rcm) { createLight(rcm); tasPourB(rcm); creer(rcm); rendreTas(rcm); }

//@bl 0x8018806c apresReset
void apresReset(void) {
    RivalReset(); if (!ici()) return;
    CHAQUE { entrer(); for (int i = 0; i < NB; i++) { resetChecker(PTR(rcmB, 0x48 + 4 * i)); resetLoader(PTR(rcmB, 0x68 + 4 * i)); }
    S16(infoB, 0x20) = 0; DynamicsReset(bCtrl); S16(infoB, 0x20) = vues;
    for (int i = 0; i < NB; i++) resetDrawer(kd + i * 0x178);
    RivalReset(); sortir(); }
    OSReport("[12] reset B ok\n");
}

//@bl 0x80188aac apresDynamique
void apresDynamique(void) {
    if (!ici()) return;
    CHAQUE { entrer(); DynamicsStage1(bCtrl); if (suivi) suivre(); S16(infoB, 0x20) = 0; DynamicsStage2(bCtrl); S16(infoB, 0x20) = vues; DoLod(bCtrl); sortir(); }
}

void setForceGoal(void *);                  JEU(setForceGoal, 0x80185928)
static int devant(void *a, void *b) {
    int fa = U8(a, 0x29), fb = U8(b, 0x29);
    if (fa != fb) return fa;
    return fa ? U32(a, 0x84) < U32(b, 0x84) : F32(a, 0x54) > F32(b, 0x54);
}
static void classer(void) {
    for (int i = 0; i < 8; i++) {
        void *moi = PTR(rcmA, 0x48 + 4 * i); int n = moi ? U32(moi, 0x88) : 1;
        if (moi) CHAQUE for (int k = 0; k < NB; k++) n += devant(PTR(rcmB, 0x48 + 4 * k), moi);
#ifdef ESSAI_RANG
        int rangEssai(int); n = rangEssai(i);
#endif
        rangVrai[i] = n; rangAffiche[i] = n > 8 ? 8 : n;
    }
}

//@bl 0x80188a30 rangs
void rangs(void *rcm) {
    checkRank(rcm); image++;
#ifdef ESSAI_FIN /* essai : le joueur passe la ligne tout de suite, pour verifier l'enchainement des courses ; =2 : des que les 7 autres sont arrives ; =n : juste apres le (n-1)e de tous, donc n-ieme */
    { void *moi = PTR(rcm, 0x48); int attend = ESSAI_FIN == 2, n = ESSAI_FIN - 1; for (int i = 1; i < 8; i++) { int a = U8(PTR(rcm, 0x48 + 4 * i), 0x29); attend &= 1; if (ESSAI_FIN == 2 && !a) attend |= 2; n -= a; }
      if (ici()) CHAQUE for (int i = 0; i < NB; i++) n -= U8(PTR(rcmB, 0x48 + 4 * i), 0x29);
      if (!(ESSAI_FIN == 2 ? attend & 2 : ESSAI_FIN > 2 && n > 0) && !U8(moi, 0x29) && U32(moi, 0x84) > 2000 && U32(moi, 0x84) < (ESSAI_FIN > 1 ? 3500000 : 20000)) { u32 t = U32(moi, 0x84); setForceGoal(moi); if (ESSAI_FIN > 2) U32(moi, 0x84) = t; } }
    if (image % 600 == 0) OSReport("[12] essai fin, image %d, karts en plus %d\n", image, actif);
#endif
    if (!ici() || suivi) return;
    CHAQUE { entrer(); if (U8(PTR(rcm, 0x18), 0x28)) checkKart(rcmB); checkRank(rcmB); sortir(); }
    classer();
    if (image % 120 == 0) OSReport("[12] chocs croises %d, rang joueur %d\n", chocs, rangVrai[0]);
    releve();
}

#ifdef ESSAI_TRACE /* essai : l'etat des karts du jeu toutes les ESSAI_TRACE images, des karts en plus dix fois moins souvent */
int departDonne(void *rcm);
static void tracer(void *rcm, void *ctrl, int n, int premier) {
    for (int i = 0; i < n; i++) { char *k = PTR(ctrl, 0xa0 + 4 * i), *c = PTR(rcm, 0x48 + 4 * i);   /* image, GO, kart, x y z, cap, vitesse, accident, avance, arrive, ms, rang, aplomb (1000 : a plat, 0 : sur la tranche), nez leve, roues au sol, etat de la voiture */
        OSReport("[T] %d %d %d %d %d %d %d %d %d %x %d %d %d %d %d %d %d %x\n", U32(rcmA, 0x24), departDonne(rcmA), 1 + premier + i, (int)F32(k, 0x23c), (int)F32(k, 0x240), (int)F32(k, 0x244), (int)(F32(k, 0x118) * 1000), (int)(F32(k, 0x138) * 1000),
            (int)F32(k, 0x448), U32(k, 0x584), (int)(F32(c, 0x54) * 10000), U8(c, 0x29), U32(c, 0x84), U32(c, 0x88), (int)(F32(k, 0x124) * 1000), (int)(F32(k, 0x128) * 1000), U32(k, 0x5a4), U32(k, 0x574)); }
}
#define TRACER(rcm) { u32 t = U32(rcm, 0x24); rcmA = rcm; if (t % ESSAI_TRACE == 0) tracer(rcm, gCTRL, 8, 0); if (ici() && t % (10 * ESSAI_TRACE) == 0) CHAQUE tracer(rcmB, bCtrl, NB, 8 + pq->premier); }
#else
#define TRACER(rcm)
#endif

/* Karts qui suivent les trajectoires : meme travail, a chaque image simulee (en ligne, DDD n'appelle plus calcRace). */
//@bl 0x80188b10 rangsSuivi
void rangsSuivi(void *rcm) {
    checkKart(rcm); TRACER(rcm) if (!suivi) return;
    if (ici()) { CHAQUE { entrer(); checkKart(rcmB); checkRank(rcmB); sortir(); } classer(); if (enLigne) bornerA(); releve(); }
    releveSuivi();
}

//@bl 0x80188bdc avantUpdate
void avantUpdate(void) { if (ici()) CHAQUE { entrer(); for (int i = 0; i < NB; i++) updateDrawer(kd + i * 0x178); sortir(); } }
//@mot 0x801a01fc 0x7fe4fb78
//@bl 0x801a0200 dessinerCaisses
void dessinerCaisses(void *r, u32 vue) { if (ici()) CHAQUE { entrer(); for (int i = 0; i < NB; i++) drawKart(kd + i * 0x178, vue, 1); sortir(); } }
//@mot 0x801a02d8 0x7fe4fb78
//@bl 0x801a02dc dessinerPilotes
void dessinerPilotes(void *r, u32 vue) { if (ici()) CHAQUE { entrer(); for (int i = 0; i < NB; i++) drawDriver(kd + i * 0x178, vue, 1); sortir(); } }
//@bl 0x801a0b64 crochetPasse2
__asm__(".globl crochetPasse2\ncrochetPasse2: mr 4, 31\n b deuxiemePasse\n");
void deuxiemePasse(void *j3d, u32 vue) {
    if (ici()) CHAQUE { entrer(); for (int i = 0; i < NB; i++) { drawKart(kd + i * 0x178, vue, 2); drawDriver(kd + i * 0x178, vue, 2); } sortir(); }
    reinitGX(j3d);
}

//@bl 0x80235c50 objetsRival
void objetsRival(void *p) { if (!dansB) doItemCtrl(p); }

//@bl 0x8029db6c depart
//@bl 0x802aae00 depart
//@bl 0x802beb34 depart
void depart(void *rcm, f32 *pos, f32 *dir, int n) {
    if (dansB) grille(rcm, pos, dir, n); else getStartPoint(rcm, pos, dir, n);
}

/* Effets ranges par numero de kart : retour immediat pendant le paquet B, sinon ils s'afficheraient sur les karts de A. */
#define GARDE(nom, adr, suite, mot) __asm__(".globl " #nom "\n" #nom ": lis 12, dansB@ha\n lbz 12, dansB@l(12)\n cmpwi 12, 0\n bne 1f\n .long " #mot "\n b " #suite "\n1: li 3, 0\n blr\n");
//@b 0x8022c340 garde0
GARDE(garde0, 0x8022c340, suite0, 0x9421ffe0) JEU(suite0, 0x8022c344)
//@b 0x8022c410 garde1
GARDE(garde1, 0x8022c410, suite1, 0x9421ffd0) JEU(suite1, 0x8022c414)
//@b 0x8022c580 garde2
GARDE(garde2, 0x8022c580, suite2, 0x9421ffd0) JEU(suite2, 0x8022c584)
//@b 0x8022c818 garde3
GARDE(garde3, 0x8022c818, suite3, 0x1c830038) JEU(suite3, 0x8022c81c)
//@b 0x8022c138 garde4
GARDE(garde4, 0x8022c138, suite4, 0x9421fff0) JEU(suite4, 0x8022c13c)
//@b 0x8022c18c garde5
GARDE(garde5, 0x8022c18c, suite5, 0x9421ffe0) JEU(suite5, 0x8022c190)
//@b 0x8021ed68 garde6
GARDE(garde6, 0x8021ed68, suite6, 0x9421ffe0) JEU(suite6, 0x8021ed6c)
//@b 0x8021ee0c garde7
GARDE(garde7, 0x8021ee0c, suite7, 0x9421ffe0) JEU(suite7, 0x8021ee10)
//@b 0x8020646c garde8
GARDE(garde8, 0x8020646c, suite8, 0x9421ffd0) JEU(suite8, 0x80206470)
//@b 0x80206588 garde9
GARDE(garde9, 0x80206588, suite9, 0x80c31380) JEU(suite9, 0x8020658c)

/* Chocs entre les deux paquets. Le jeu relit les karts par mCtrl[mMynum] : on lui donne un KartCtrl a deux cases. */
int CheckBodyHit(void *, void *, void *);  JEU(CheckBodyHit, 0x8029c528)
static u32 ctrlPaire[0x230 / 4];
static void caser(int c, void *ctrl, int k) {
    static const u16 simples[] = {0x00, 0x60, 0x80, 0xa0, 0x180, 0x1a0, 0x1c0, 0x1e0};
    for (u32 i = 0; i < sizeof simples / 2; i++) U32(ctrlPaire, simples[i] + 4 * c) = U32(ctrl, simples[i] + 4 * k);
    copier((char *)ctrlPaire + 0x20 + 8 * c, (char *)ctrl + 0x20 + 8 * k, 8);
    copier((char *)ctrlPaire + 0xc0 + 16 * c, (char *)ctrl + 0xc0 + 16 * k, 16);
    copier((char *)ctrlPaire + 0x140 + 8 * c, (char *)ctrl + 0x140 + 8 * k, 8);
}
static void croiser(void *moi, int nMoi, void *lui, int nLui, int premier) { /* premier : numero du premier kart de lui, si c'est un paquet */
    u8 avant = dansB; void *ctrl = gCTRL;
    U32(ctrlPaire, 0x22c) = 2; U32(ctrlPaire, 0x224) = U32(ctrl, 0x224);
    for (int i = 0; i < nMoi; i++) for (int j = 0; j < nLui; j++) {
        void *a = PTR(moi, 0xa0 + 4 * i), *b = PTR(lui, 0xa0 + 4 * j);
        f32 x = F32(a, 0x23c) - F32(b, 0x23c), y = F32(a, 0x240) - F32(b, 0x240), z = F32(a, 0x244) - F32(b, 0x244);
        if (x * x + y * y + z * z > 500.0f * 500.0f) continue;
        u8 na = U8(a, 0x5b3), nb = U8(b, 0x5b3); u32 vol[2] = {U32(a, 0x5b8), U32(a, 0x5bc)};
        caser(0, moi, i); caser(1, lui, j); U8(a, 0x5b3) = 0; U8(b, 0x5b3) = 1; gCTRL = ctrlPaire; dansB = 1;
        if (CheckBodyHit(a, a, b)) { chocs++; if (avant && lui == aCtrl) choque(pq->premier + i); else if (!avant) choque(premier + j); }
        gCTRL = ctrl; dansB = avant; U8(a, 0x5b3) = na; U8(b, 0x5b3) = nb; U32(a, 0x5b8) = vol[0]; U32(a, 0x5bc) = vol[1];
    }
}

/* Apres les chocs de chaque paquet, avant que les karts bougent (Stage1). */
//@b 0x802a00dc crochetChocs
void chocsCroises(void) {
    int b = dansB; if (!b && !ici()) return;
    if (b) croiser(bCtrl, NB, aCtrl, 8, 0);
    for (Paquet *q = paquets; q < paquets + nPaquets; q++) if (!b || q != pq) croiser(b ? bCtrl : gCTRL, b ? NB : 8, q->ctrl, q->n, q->premier);
}
__asm__(".globl crochetChocs\ncrochetChocs: bl chocsCroises\n li 24, 0\n b suiteChocs\n"); JEU(suiteChocs, 0x802a00e0)

/* Position du joueur parmi les 12 (le jeu n'a que 8 chiffres a l'ecran : au-dela, on affiche 8). */
//@bl! 0x8014adc8 crochetRang
u8 rangAffiche[8];
__asm__(".globl crochetRang\ncrochetRang: stwu 1, -16(1)\n stw 12, 8(1)\n mfcr 0\n stw 0, 12(1)\n lwz 0, 0x88(3)\n lis 12, actif@ha\n lbz 12, actif@l(12)\n cmpwi 12, 0\n beq 1f\n"
    " lha 0, 2(3)\n lis 12, rangAffiche@ha\n addi 12, 12, rangAffiche@l\n lbzx 0, 12, 0\n1: lwz 12, 12(1)\n mtcrf 0xff, 12\n lwz 12, 8(1)\n addi 1, 1, 16\n blr\n"); /* sans karts en plus : le rang du jeu, tel quel */

/* Tirage des objets. Le rang du jeu ne compte que les 8 karts de A : un 5e sur 24 pouvait etre servi comme un 5e sur 8, carapace bleue comprise.
   En ligne, c'est le serveur qui tire : DDD lui envoie ce rang - 1 (RaceClient::write, seul appel de KartChecker::rank), qui ne lui sert qu'a cela. */
//@ddd 0x803135a0 rangTirage
int rangTirage(void *checker) { return actif ? ligneObjets(rangVrai[S16(checker, 2)], nbCrees) + 1 : U32(checker, 0x88); }
/* Hors ligne, joueur et IA : slotItem lit le rang au milieu de ses calculs, on le lui prete le temps du tirage. Pas plus longtemps : la carapace bleue cherche le rang 1 juste apres. */
u32 slotItem(void *, u32 kart, u32 perso); JEU(slotItem, 0x8020c9b8)
//@bl 0x8020b034 tirage
u32 tirage(void *mgr, u32 kart, u32 perso) {
    void *c = PTR(gRCM, 0x48 + 4 * kart); u32 vrai = U32(c, 0x88), objet;
    U32(c, 0x88) = rangTirage(c); objet = slotItem(mgr, kart, perso);
    if (actif) OSReport("[12] tirage : kart %d, place %d sur %d, ligne %d, objet %d\n", kart, rangVrai[kart], nbCrees, U32(c, 0x88) - 1, objet);
    U32(c, 0x88) = vrai; return objet;
}

#ifdef ESSAI_COURSE /* essai : force le circuit (ECourseID) et la cylindree 150 : en 50, Luigi Circuit a un mur au milieu */
//@essai ESSAI_COURSE b 0x801cebac essaiCourse
#define TEXTE(x) TEXTE2(x)
#define TEXTE2(x) #x
__asm__(".globl essaiCourse\nessaiCourse: lis 5, 0x803c\n li 0, 2\n stw 0, -0x4d74(5)\n li 3, " TEXTE(ESSAI_COURSE) "\n li 4, 2\n .long 0x9421fff0\n b suiteCourse\n"); JEU(suiteCourse, 0x801cebb0)
#endif

#ifdef ESSAI_DUO /* essai : force deux joueurs en ecran partage */
void *ctRaceMgr(void *, void *info);       JEU(ctRaceMgr, 0x80186824)
//@essai ESSAI_DUO bl 0x801cd724 forcerDuo
void *forcerDuo(void *r, void *info) { if (S16(info, 0x1c) == 8 && !U32(info, 0x28)) { S16(info, 0x1e) = S16(info, 0x20) = S16(info, 0x22) = 2; S16(info, 0x114) = 0; S16(info, 0x116) = 1; S16(info, 0x110) = S16(info, 0x112) = -1; U32(info, 0x4c) = U32(info, 0x34); } return ctRaceMgr(r, info); }
#endif
