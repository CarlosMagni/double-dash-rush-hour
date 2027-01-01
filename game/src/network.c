/* Bots on a shared route, so that every screen shows them in the same place. (Comments below are in French.) */
/* Ou doit etre chaque kart en plus, d'apres le circuit, le compteur d'images de la course et son numero seulement : en ligne, c'est le meme calcul sur les deux Macs.
   Un tour en boucle par circuit (outils/boucles.py) ; le kart roule avec la physique du jeu et un rappel le tient sur sa place.
   Hors ligne avec une difficulte choisie, pareil, et les 7 karts IA du jeu avec eux. */
#include "core.h"
#ifdef DDD
#include "pace.h"
#define DEPART 409              /* RaceMgr+0x24 au GO : image 770 du serveur, la premiere image simulee porte le numero 361 */
#define FACE 150.0f             /* hauteur laissee a la physique sous la trajectoire */
#define A0 (MAX_PAQUETS * 8 - 8) /* dans etats, les 8 dernieres places : les karts du jeu, hors ligne. Les karts en plus s'arretent a 120 */
typedef struct { s16 x, y, z; u8 gauche, droite; } Point;                     /* unites/4 */
#define CHOC 255                /* dans elan, tant que le kart est lache : par un accident, pas par un canon */
typedef struct { f32 u0, trav, retard; int des; u8 lache, mou, elan, loin; f32 vu[3]; } Suivi;   /* des : image du dernier accrochage */
void PSMTXConcat(void *, void *, void *);              JEU(PSMTXConcat, 0x800a9774)
void SetUpRigidBodyPose(void *, f32 *pos, f32 *dir);   JEU(SetUpRigidBodyPose, 0x8029864c)
int departDonne(void *rcm);                            JEU(departDonne, 0x801890c8)    /* RaceMgr::isAbleStart : faux jusqu'au GO de Lakitu */
_Static_assert(sizeof(Paquet) * MAX_PAQUETS <= 0x11000, "les paquets debordent sur les trajectoires");
static const u8 VITESSES[] = {80, 85, 88, 90}; static f32 niv;   /* facile, moyen, difficile, expert : % de l'allure du joueur enregistre. 90 est deja tres dur */
int suivi; static Suivi etats[MAX_PAQUETS * 8]; static Point *pts; static int nPts, debut; static f32 pas, tour;
static int laches, replaces, tenus, pireK; static f32 pireE, pireY, pireR, pireD;

int boucleValide(void) { u32 *b = (u32 *)BOUCLES, s = 0; for (int i = 1; i < U16(b, 6); i++) s += b[i]; return b[0] == 0x54524a32 && s == b[-1]; }

/* Avant de creer les paquets, cote A. Sans boucle pour ce circuit : pas de karts en plus. */
int suivrePret(int niveau) {
    suivi = 0; niv = VITESSES[niveau] * .01f; zero(etats, sizeof etats);
    if (!boucleValide()) { OSReport("[12] trajectoires invalides\n"); return 0; }
    for (int i = 0; i < U16(BOUCLES, 4); i++) { char *c = (char *)BOUCLES + 8 + 8 * i;
        if (U16(c, 0) == U32(0x803d5b84, 0)) { nPts = U16(c, 2); tour = U16(c, 4); pas = tour / nPts; pts = (Point *)((char *)BOUCLES + 8 + 8 * U16(BOUCLES, 4)) + U16(c, 6); suivi = 1; }
    }
    return suivi;
}

static f32 lisse(f32 x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
/* Numero du kart dans pace.h : les karts du jeu de 0 a 7, les karts en plus a partir de 8. */
#define RANG(k) ((k) < A0 ? 8 + (k) : (k) - A0)
static f32 allure(int k) { return allureDe(RANG(k), U32(0x803d5b84, 0), niv); }
static f32 parcours(int k, f32 t) { return cheminDe(RANG(k), U32(0x803d5b84, 0), niv, k < A0 ? t - 3 * (k / 5) : t); }

/* Point u (en images du tour) de la boucle : Catmull-Rom, direction par image, bords du couloir. */
static void boucle(f32 u, f32 *p, f32 *d, f32 *bord) {
    u /= pas; while (u < 0) u += nPts; while (u >= nPts) u -= nPts;
    int i = (int)u; f32 s = u - i; Point *q[4]; for (int j = 0; j < 4; j++) q[j] = pts + (i + nPts - 1 + j) % nPts;
    for (int j = 0; j < 3; j++) { f32 a = (&q[0]->x)[j] * 4.0f, b = (&q[1]->x)[j] * 4.0f, c = (&q[2]->x)[j] * 4.0f, e = (&q[3]->x)[j] * 4.0f, m = 2 * a - 5 * b + 4 * c - e, n = 3 * (b - c) + e - a;
        p[j] = b + .5f * s * (c - a + s * (m + s * n)); d[j] = (.5f * (c - a) + s * (m + 1.5f * s * n)) / pas; }
    if (bord) for (int j = 0; j < 2; j++) bord[j] = ((&q[1]->gauche)[j] * (1 - s) + (&q[2]->gauche)[j] * s) * 4;
}
static void place(int k, f32 t, f32 *p, f32 *d) {
    Suivi *s = etats + k; f32 b[2], w = k * .618034f, l;
    boucle(s->u0 + parcours(k, t) - s->retard, p, d, b);
    w = ((w - (int)w) * 2 - 1) * .6f + .3f * onde(t / 1300 + k * .7548777f); w *= w < 0 ? b[0] : b[1];
    l = lisse((t - s->des) / 240); l = s->trav + (w - s->trav) * l;
    f32 r = racine(d[0] * d[0] + d[2] * d[2]); if (r < 1) return; /* chute a la verticale : pas de travers */
    p[0] += d[2] / r * l; p[2] -= d[0] / r * l;
}
/* Rattache le kart a la boucle, la ou il est : en ligne, son retard fondra le long de la piste, jamais a travers le decor ; hors ligne il le garde (tenir). */
static void accrocher(int k, f32 *pos, int t) {
    Suivi *s = etats + k; f32 but = s->u0 + parcours(k, t), m = 1e18f, p[3], d[3], u = 0; int n = 0;
    for (int j = 0; j < nPts; j++) { f32 x = pos[0] - pts[j].x * 4.0f, y = pos[1] - pts[j].y * 4.0f, z = pos[2] - pts[j].z * 4.0f, e = x * x + z * z + 4 * y * y;
        if (t > 0) { x = but - j * pas; while (x > .9f * tour) x -= tour; while (x < -.1f * tour) x += tour; e += 4 * x * x; } /* deux bouts de piste cote a cote : le plus proche en course l'emporte */
        if (e < m) { m = e; n = j; } }
    for (int j = 0; j < 3; j++) { f32 c = n * pas + u, x; boucle(c, p, d, 0); x = ((pos[0] - p[0]) * d[0] + (pos[2] - p[2]) * d[2]) / (d[0] * d[0] + d[2] * d[2] + 1); u += x > pas ? pas : x < -pas ? -pas : x; }
    boucle(n * pas + u, p, d, 0); f32 r = racine(d[0] * d[0] + d[2] * d[2]) + .01f;
    s->trav = ((pos[0] - p[0]) * d[2] - (pos[2] - p[2]) * d[0]) / r; u += n * pas;
    if (t <= 0) { s->u0 = u; s->retard = 0; s->des = 0; s->elan = 60; return; }
    f32 q = but - u; while (q > .9f * tour) q -= tour; while (q < -.1f * tour) q += tour;
    s->retard = q; s->des = t; s->elan = 0;
}
void surGrille(int k, f32 *pos) { if (suivi) accrocher(k, pos, 0); }
void choque(int k) { if (suivi) etats[k].mou = 90; }   /* contact avec un kart de A : le rappel se relache puis revient */

/* Images depuis le GO. Hors ligne, l'intro du circuit et le decompte durent ce qu'ils veulent : tant que le depart n'est pas donne, on reste a 0. */
static int temps(void) {
    int t = U32(rcmA, 0x24); if (enLigne) return t - DEPART;
    if (!departDonne(rcmA)) debut = t;
    return t - debut;
}
static int ia(int i) { char *k = (char *)PTR(rcmA, 0x38) + 0x30 + 0x18 * i; return !U32(k, 4) && !U32(k, 0xc); }   /* KartInfo : pas de manette, ni devant ni derriere */

int iaTenue(int i) { return suivi && !enLigne && ia(i); }

/* n karts de ctrl, entre Stage1 (la physique a bouge les karts) et Stage2 (qui construit l'affichage). premier : leur place dans etats. */
static void tenir(void *ctrl, int n, int premier, int t) {
    if (t <= 0) return;
    for (int i = 0; i < n; i++) {
        int k = premier + i; if (k >= A0 && !ia(i)) continue;   /* jamais un joueur */
        Suivi *s = etats + k; char *c = PTR(ctrl, 0xa0 + 4 * i); f32 *pos = &F32(c, 0x23c), *v = &F32(c, 0x260), p[3], q[3], d[3], e[3], a = allure(k), g, r; u32 etat = U32(c, 0x584);
        if (etat && etat != 8) { s->lache = 30; s->elan = etat == 0xc || etat == 0x10 ? 0 : CHOC; laches++; continue; } /* tete-a-queue, ecrase, canon, repechage : le jeu decide. 8 : depart cale, tire au hasard, donc ignore */
        if (s->lache) { laches++; if (--s->lache) continue;
            int choc = s->elan == CHOC; accrocher(k, pos, t);
            /* Hors ligne, projete par-dessus bord : tant qu'il est en l'air et loin du couloir, on le laisse tomber ; il touche le sol ou Lakitu le repeche. Repris tout de suite, il traversait le vide en volant (Bowser Castle, Rainbow Road). Pas a la sortie d'un canon : la, il est toujours en l'air. */
            { f32 b[2]; boucle(s->u0 + parcours(k, t) - s->retard, p, d, b); if (choc && !enLigne && !U32(c, 0x5a4) && (s->trav > b[1] + 400 || s->trav < -b[0] - 400)) { s->lache = 1; s->elan = CHOC; continue; } }
            place(k, t, p, d);                             /* il repart de la vitesse qu'il a : arrete apres une carapace, deja lance a la sortie d'un canon */
            r = F32(c, 0x470) * racine(v[0] * v[0] + v[2] * v[2]) / (a * racine(d[0] * d[0] + d[2] * d[2]) + .01f); s->elan = r < 1 ? 60 * r : 60; continue; }
        if (s->elan < 60) s->retard += a * (1 - ++s->elan / 60.0f);
        /* Hors ligne, pas d'autre Mac avec qui s'accorder : le temps perdu reste perdu, comme pour les bots du serveur. Rapetisse par l'eclair (KartThunder +4, bit 0) : 30 % de moins. */
        if (!enLigne) { s->u0 -= s->retard + (U8(PTR(c, 0xd8), 4) & 1 ? .3f * a : 0); s->retard = 0; }
        r = s->retard < 0 ? -s->retard : s->retard; r = r > 250 ? 250 : r; r = a * (.22f + .0015f * r); /* plus il est loin, plus il rattrape : un ecart entre les deux Macs fond avec */
        s->retard = s->retard > r ? s->retard - r : s->retard < -r ? s->retard + r : 0;
        place(k, t, p, d); place(k, t + 1, q, d);
        for (int j = 0; j < 3; j++) { e[j] = p[j] - pos[j]; d[j] = q[j] - p[j]; }
        r = racine(e[0] * e[0] + e[2] * e[2]);
        if (r > 1500) {
            if (s->loin++ < 3) { accrocher(k, pos, t); continue; }
            r = racine(d[0] * d[0] + d[2] * d[2]) + .01f; e[0] = d[0] / r; e[1] = 0; e[2] = d[2] / r; p[1] += 60; SetUpRigidBodyPose(c, p, e); s->loin = 0; replaces++; continue;   /* coince : dernier recours */
        }
        if (r < 300) s->loin = 0;
        if (!s->mou && s->elan == 60 && s->retard == 0) { /* mesure */
            tenus++; if (r > pireE) { pireE = r; pireK = k; }
            if (e[1] > pireY) pireY = e[1];
            if (t > 1) { f32 x = pos[0] - s->vu[0], z = pos[2] - s->vu[2]; x = racine(x * x + z * z); if (x > pireD && x < 1e5f) pireD = x; }
        }
        if (s->retard > pireR) pireR = s->retard;
        g = 1 - s->mou / 90.0f; if (s->mou) s->mou--;
        f32 gp = .02f + .18f * g, gv = .1f + .9f * g, ech = F32(c, 0x470);
        e[0] *= gp; e[2] *= gp; e[1] = e[1] > FACE ? e[1] - FACE : 0;
        if (e[1] > 30 && e[1] < 2500) e[1] = 30;       /* sous la trajectoire : il la rejoint en planant (sortie du canon de Rainbow Road, 1000 a 1500 trop bas), sans bond d'une image. Tombe dans le vide : d'un coup */
        for (int j = 0; j < 3; j++) { pos[j] += e[j]; F32(c, 0x11c + 16 * j) += e[j]; F32(c, 0x14c + 16 * j) += e[j]; s->vu[j] = pos[j]; }
        if (ech > .01f) {
            v[0] += gv * (d[0] / ech - v[0]); v[2] += gv * (d[2] / ech - v[2]); if (e[1] > 0 && v[1] < d[1] / ech) v[1] = d[1] / ech;
            f32 h = v[0] * v[0] + v[2] * v[2]; F32(c, 0x444) = ech * racine(h); F32(c, 0x448) = ech * racine(h + v[1] * v[1]); F32(c, 0x454) = F32(c, 0x3ec) = F32(c, 0x448) * 2.16f;
        }
        f32 hx = F32(c, 0x118), hz = F32(c, 0x138), n = racine(hx * hx + hz * hz); r = racine(d[0] * d[0] + d[2] * d[2]);
        if (n > .1f && r > 5) { /* cap : une part de l'angle, en lacet seul */
            hx /= n; hz /= n; f32 gc = .04f + .2f * g, x = hx + gc * (d[0] / r - hx), z = hz + gc * (d[2] / r - hz); n = racine(x * x + z * z);
            if (n > .1f) { x /= n; z /= n; f32 si = x * hz - z * hx, co = x * hx + z * hz, m[12] = {co, 0, si, 0, 0, 1, 0, 0, -si, 0, co, 0}; PSMTXConcat(c + 0x110, m, c + 0x110); PSMTXConcat(c + 0x140, m, c + 0x140); }
        }
        /* Nez plante : l'allure imposee pousse un kart qui touche de l'avant, et il finissait debout sur ses roues avant pendant des secondes (DK Mountain), ou cabre sur ses roues arriere.
           Au-dela de 20 degres sous la pente de la trajectoire, on releve le nez ; au-dessus, seulement a partir de 37 degres : en tombant, un kart reste a plat et c'est tres bien. */
        r = racine(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); if (r <= 5) continue;
        f32 nez = F32(c, 0x128), haut = nez - d[1] / r - .35f, x = 0;
        if (haut < -.7f) x = -.7f - haut; else if (haut > 0 && nez > .6f) x = haut < nez - .6f ? -haut : .6f - nez;
        if (x) { x *= .15f; f32 co = 1 - x * x / 2, m[12] = {1, 0, 0, 0, 0, co, x, 0, 0, -x, co, 0}; PSMTXConcat(c + 0x110, m, c + 0x110); PSMTXConcat(c + 0x140, m, c + 0x140); F32(c, 0x2e4) *= .8f; }
    }
}

void suivre(void) { tenir(bCtrl, NB, pq->premier, temps()); }   /* paquet courant */

#ifdef ESSAI_VUE /* essai : le joueur (donc la camera) est porte derriere le kart ESSAI_VUE, un peu a cote, pour le regarder rouler */
static void porter(void) {
    int k = ESSAI_VUE - 1; void *ctrl = gCTRL; if (k > 7) { if (!ici()) return; Paquet *q = paquets; while (k - 8 >= q->premier + q->n) q++; ctrl = q->ctrl; k -= 8 + q->premier; }
    char *moi = PTR(gCTRL, 0xa0), *lui = PTR(ctrl, 0xa0 + 4 * k); if (!departDonne(rcmA)) return;
    copier(moi + 0x110, lui + 0x110, 0x60); f32 x = F32(lui, 0x118), z = F32(lui, 0x138), r = racine(x * x + z * z) + .01f, p[3] = {F32(lui, 0x23c) - (450 * x - 260 * z) / r, F32(lui, 0x240) + 60, F32(lui, 0x244) - (450 * z + 260 * x) / r}, d[3] = {x / r, 0, z / r};
    SetUpRigidBodyPose(moi, p, d); copier(moi + 0x260, lui + 0x260, 12);
}
#else
#define porter() ((void)0)
#endif

/* Les karts IA du jeu, hors ligne avec une difficulte : a la place d'un appel vide, entre Stage1 et Stage2 de A.
   Couper la ligne suivante (//@enligne) suffit a leur rendre l'IA d'origine ; les karts en plus continuent de suivre. */
//@enligne bl 0x80188a8c suivreA
void suivreA(void) {
    porter();
    if (!suivi || enLigne) return;
    int t = temps(); if (t == 1) { zero(etats + A0, 8 * sizeof *etats); for (int i = 0; i < 8; i++) accrocher(A0 + i, &F32(PTR(gCTRL, 0xa0 + 4 * i), 0x23c), 0); }   /* au GO, la ou ils sont sur la grille */
    tenir(gCTRL, 8, A0, t);
}
/* Deux karts du jeu se touchent. Si l'un est un joueur, l'IA lache prise puis revient : sinon il taperait dans un mur. */
void heurtA(u32 a, u32 b) { if (suivi && !enLigne && a < 8 && b < 8 && ia(a) != ia(b)) etats[A0 + (ia(a) ? a : b)].mou = 90; }

/* Vitesse des karts de A : au-dela de 1024 sur x ou z, le client de DDD s'arrete sur une assertion. */
void bornerA(void) { for (int i = 0; i < 8; i++) { f32 *v = &F32(PTR(gCTRL, 0xa0 + 4 * i), 0x260); for (int j = 0; j < 3; j += 2) if (v[j] > 900) v[j] = 900; else if (v[j] < -900) v[j] = -900; } }

void releveSuivi(void) { /* toutes les 120 images du compteur commun : a t egal, les deux Macs doivent ecrire la meme chose */
    int t = temps(); if (t % 120 || (!t && !enLigne)) return;   /* hors ligne, t reste a 0 jusqu'au GO */
    OSReport("[12] suivi t %d : tenus %d laches %d replaces %d, ecart max %d (kart %d) sous %d, retard max %d, pas max %d\n", t, tenus, laches, replaces, (int)pireE, pireK < A0 ? 9 + pireK : 1 + pireK - A0, (int)pireY, (int)pireR, (int)pireD);
    CHAQUE { f32 *p = &F32(PTR(bCtrl, 0xa0), 0x23c), *q = &F32(PTR(bCtrl, 0xa0 + 4 * (NB - 1)), 0x23c); OSReport("[12] ou t %d : kart %d %d %d %d, kart %d %d %d %d\n", t, 9 + pq->premier, (int)p[0], (int)p[1], (int)p[2], 8 + pq->premier + NB, (int)q[0], (int)q[1], (int)q[2]); }
    laches = tenus = replaces = 0; pireE = pireY = pireR = pireD = 0;
}
#endif
