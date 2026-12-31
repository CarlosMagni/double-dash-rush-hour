/* En ligne : ou doit etre chaque kart en plus, d'apres le circuit, le compteur d'images de la course et son numero seulement.
   Un tour en boucle par circuit (outils/boucles.py) ; le kart roule avec la physique du jeu et un rappel le tient sur sa place. */
#include "douze.h"
#ifdef DDD
#define DEPART 409              /* RaceMgr+0x24 au GO : image 770 du serveur, la premiere image simulee porte le numero 361 */
#define ALLURE 0.90f            /* part de l'allure du joueur enregistre : le premier kart en plus, puis de moins en moins */
#define FACE 150.0f             /* hauteur laissee a la physique sous la trajectoire */
typedef struct { s16 x, y, z; u8 gauche, droite; } Point;                     /* unites/4 */
typedef struct { f32 u0, trav, retard; int des; u8 lache, mou, elan, loin; f32 vu[3]; } Suivi;   /* des : image du dernier accrochage */
void PSMTXConcat(void *, void *, void *);              JEU(PSMTXConcat, 0x800a9774)
void SetUpRigidBodyPose(void *, f32 *pos, f32 *dir);   JEU(SetUpRigidBodyPose, 0x8029864c)
_Static_assert(sizeof(Paquet) * MAX_PAQUETS <= 0x11000, "les paquets debordent sur les trajectoires");
int suivi; static Suivi etats[MAX_PAQUETS * 8]; static Point *pts; static int nPts, debut; static f32 pas, tour;
static int laches, replaces, tenus, pireK; static f32 pireE, pireY, pireR, pireD;

int boucleValide(void) { u32 *b = (u32 *)BOUCLES, s = 0; for (int i = 1; i < U16(b, 6); i++) s += b[i]; return b[0] == 0x54524a32 && s == b[-1]; }

/* Avant de creer les paquets, cote A. Sans boucle pour ce circuit : pas de karts en plus. */
int suivrePret(void) {
    suivi = 0; debut = -1; zero(etats, sizeof etats);
    if (!boucleValide()) { OSReport("[12] trajectoires invalides\n"); return 0; }
    for (int i = 0; i < U16(BOUCLES, 4); i++) { char *c = (char *)BOUCLES + 8 + 8 * i;
        if (U16(c, 0) == U32(0x803d5b84, 0)) { nPts = U16(c, 2); tour = U16(c, 4); pas = tour / nPts; pts = (Point *)((char *)BOUCLES + 8 + 8 * U16(BOUCLES, 4)) + U16(c, 6); suivi = 1; }
    }
    return suivi;
}

static f32 onde(f32 x) { x -= (int)x; return x < .5f ? x * (.5f - x) * 16 : (.5f - x) * (1 - x) * 16; }
static f32 lisse(f32 x) { return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x); }
static f32 allure(int k) { return ALLURE - .0018f * k - .004f * (k * 7 % 5); }
static f32 parcours(int k, f32 t) { t -= 3 * (k / 5); return allure(k) * (t <= 0 ? 0 : t < 150 ? t * t / 300 : t - 75); }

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
/* Rattache le kart a la boucle, la ou il est : son retard fondra le long de la piste, jamais a travers le decor. */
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

static int temps(void) {
#ifdef ESSAI_TRAJ /* hors ligne, l'intro passe d'abord ; ensuite, meme decompte qu'en ligne */
    if (!enLigne) { if (debut < 0 && U8(PTR(rcmA, 0x18), 0x28)) debut = U32(rcmA, 0x24) + DEPART; return debut < 0 ? -1 : U32(rcmA, 0x24) - debut; }
#endif
    return (int)U32(rcmA, 0x24) - DEPART;
}

/* Paquet courant, entre Stage1 (la physique a bouge les karts) et Stage2 (qui construit l'affichage). */
void suivre(void) {
    int t = temps(); if (t <= 0) return;
    for (int i = 0; i < NB; i++) {
        int k = pq->premier + i; Suivi *s = etats + k; char *c = PTR(bCtrl, 0xa0 + 4 * i); f32 *pos = &F32(c, 0x23c), *v = &F32(c, 0x260), p[3], q[3], d[3], e[3], a = allure(k), g, r;
        if (U32(c, 0x584) && U32(c, 0x584) != 8) { s->lache = 30; laches++; continue; } /* tete-a-queue, ecrase, canon, repechage : le jeu decide. 8 : depart cale, tire au hasard, donc ignore */
        if (s->lache) { laches++; if (!--s->lache) accrocher(k, pos, t); continue; }
        if (s->elan < 60) s->retard += a * (1 - ++s->elan / 60.0f);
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
    }
}

/* Vitesse des karts de A : au-dela de 1024 sur x ou z, le client de DDD s'arrete sur une assertion. */
void bornerA(void) { for (int i = 0; i < 8; i++) { f32 *v = &F32(PTR(gCTRL, 0xa0 + 4 * i), 0x260); for (int j = 0; j < 3; j += 2) if (v[j] > 900) v[j] = 900; else if (v[j] < -900) v[j] = -900; } }

void releveSuivi(void) { /* toutes les 120 images du compteur commun : a t egal, les deux Macs doivent ecrire la meme chose */
    int t = temps(); if (t % 120) return;
    OSReport("[12] suivi t %d : tenus %d laches %d replaces %d, ecart max %d (kart %d) sous %d, retard max %d, pas max %d\n", t, tenus, laches, replaces, (int)pireE, 9 + pireK, (int)pireY, (int)pireR, (int)pireD);
    CHAQUE { f32 *p = &F32(PTR(bCtrl, 0xa0), 0x23c), *q = &F32(PTR(bCtrl, 0xa0 + 4 * (NB - 1)), 0x23c); OSReport("[12] ou t %d : kart %d %d %d %d, kart %d %d %d %d\n", t, 9 + pq->premier, (int)p[0], (int)p[1], (int)p[2], 8 + pq->premier + NB, (int)q[0], (int)q[1], (int)q[2]); }
    laches = tenus = replaces = 0; pireE = pireY = pireR = pireD = 0;
}
#endif
