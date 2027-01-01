/* Results page and cup points with every kart. (Comments below are in French.) */
/* Classement de fin de course avec TOUS les karts : une page a nous, montree avant l'ecran de resultats du jeu (fige a 8 lignes).
   On se place devant l'appel a Result2D::calc et a Result2D::draw : dans le jeu, et dans le code en ligne de DDD (//@ddd). */
#include "core.h"
#include "draw.h"

void calcResultat(void *r2d, void *manette);           JEU(calcResultat, 0x8013a6d0)
void dessinResultat(void *r2d);                        JEU(dessinResultat, 0x801399e0)
void setForceGoal(void *checker);
int getStatus2Kart(int joueur);
void dessinImage(void *img, int miroirX, int miroirY, int tourne, f32 x, f32 y, f32 l, f32 h); JEU(dessinImage, 0x8002c97c) /* J2DPicture::draw : regle la carte graphique et la remet en etat */
#define gRACE2D G(0x803d5580)
#define SECONDES(s) (50 * (s))

typedef struct { u32 temps; void *pilote[2]; const char *nom; u8 joueur; } Ligne;
#ifdef DDD
#define ligne ((Ligne *)0x9181c400)                    /* MEM2, entre les trajectoires (finies avant 0x9181c020) et le tas des karts en plus (0x91820000) : MEM1 est plein */
#else
static Ligne ligne[128];
#endif
static u8 ordre[128];
static int n, image;
u8 page;                                               /* 0 : pas encore, 1 : la course, 2 : la coupe, 3 : passe. Remis a 0 par creer() */

static void ajouter(void *checker, char *info, int joueur) {
    if (!checker || n == 128) return;
    ligne[n].temps = U32(checker, 0x84); ligne[n].pilote[0] = PTR(info, 8); ligne[n].pilote[1] = PTR(info, 0x10); ligne[n].joueur = joueur; ligne[n].nom = 0; n++;
}
static void classerTous(void) {
    n = 0;
    for (int i = 0; i < 8; i++) { char *k = (char *)PTR(rcmA, 0x38) + 0x30 + 0x18 * i; void *c = PTR(rcmA, 0x48 + 4 * i);
        int j = 0; for (int q = 0; q < S16(PTR(rcmA, 0x38), 0x20) && q < 4; q++) if (getStatus2Kart(q) == i) j = q + 1;
        ajouter(c, k, j); }
#ifdef DDD
    if (EN_LIGNE && n == 8) { /* les 8 du serveur : noms de la salle, et ordre officiel (le temps d'un kart distant peut etre a quelques images pres) */
        for (int i = 0; i < 8; i++) { char *k = (char *)0x8080fbf8 + 0x98 + 16 * i;   /* OnlineInfo::m_karts : local, nb joueurs, numero, nom */
            ligne[i].nom = k + 3; ligne[i].joueur = U8(k, 0) ? 1 + (U8(k, 2) & 3) : k[3] == 'B' && k[4] == 'O' && k[5] < 'A' ? 0 : 2; }
        u32 t[8], *rang = &U32(0x803bad54, 0x2b8);     /* SequenceInfo::m_raceRankedKartIndices */
        for (int i = 0; i < 8; i++) { int k = i; for (; k && t[k - 1] > ligne[i].temps; k--) t[k] = t[k - 1]; t[k] = ligne[i].temps; }
        for (int i = 0; i < 8; i++) if (rang[i] < 8) ligne[rang[i]].temps = t[i];
    }
#endif
    CHAQUE for (int i = 0; i < NB; i++) { void *c = PTR(rcmB, 0x48 + 4 * i); if (!U8(c, 0x29)) setForceGoal(c); /* pas encore arrive : le jeu estime son temps, comme pour ses 8 */
        ajouter(c, (char *)infoB + 0x30 + 0x18 * i, 0); }
    for (int i = 0; i < n; i++) { int k = i; for (; k && ligne[ordre[k - 1]].temps > ligne[i].temps; k--) ordre[k] = ordre[k - 1]; ordre[k] = i; } /* a egalite, les 8 du jeu d'abord */
    for (int i = 0; i < n; i++) if (i < 3 || ligne[ordre[i]].joueur) OSReport("[12] classement %d/%d : %d ms, joueur %d\n", i + 1, n, ligne[ordre[i]].temps, ligne[ordre[i]].joueur);
}

/* Points de la coupe, hors ligne. Le jeu ne classe que ses 8 karts : 5e sur 24, on recevait les 6 points du 3e. Ici la place parmi TOUS les karts : 10, 8, 6, 4, 3, 2, 1, puis rien ; les karts en plus marquent aussi (cast.c leur garde le meme equipage toute la coupe).
   SequenceInfo : +0x94 courses finies, +0x298 points des 8, +0x2d8 leur ordre (les 3 premiers vont sur le podium), +0x328 + 0x1c*j temps du joueur j, +0x32c + 0x1c*j sa place. */
#define SEQ ((char *)0x803bad54)
void pointsJeu(char *seq);                             JEU(pointsJeu, 0x8013fd14)     /* SequenceInfo::setClrGPCourse */
void mettreKart(void *info, int i, u32 kart, u32 a, void *, u32 b, void *); JEU(mettreKart, 0x8018b794)   /* RaceInfo::setKart */
typedef struct { int n; u8 plus[120], ordre[128]; u32 duo[3][3]; } Coupe;   /* n : karts de la coupe, 0 si le jeu suffit ; duo : kart et pilotes des trois premiers */
#ifdef DDD
#define coupe (*(Coupe *)(ligne + 128))                /* gardee d'une course a l'autre */
_Static_assert(0x1c400 + 128 * sizeof(Ligne) + sizeof(Coupe) <= 0x20000, "la coupe deborde sur le tas");
#else
static Coupe coupe;
#endif
static const u8 POINTS[] = {10, 8, 6, 4, 3, 2, 1};
#define GAIN(r) ((r) < 7 ? POINTS[r] : 0)
static u32 *pointsDe(int o) { return &U32(SEQ, 0x298 + 4 * o); }
static int total(int o) { return o < 8 ? (int)*pointsDe(o) : coupe.plus[o - 8]; }
static int rangGeneral(int o) { int r = 0; while (coupe.ordre[r] != o) r++; return r; }
//@bl 0x801260ac pointsCoupe
void pointsCoupe(char *seq) {
    u32 avant[8]; int joueurs = S16(PTR(gRCM, 0x38), 0x1e), cle[2] = {0, 0}, place[8], libres[8], q = 0;
    if (!actif || EN_LIGNE || U32(PTR(gRCM, 0x38), 8) != 2) { coupe.n = 0; pointsJeu(seq); return; }
    if (!U32(seq, 0x94)) zero(coupe.plus, sizeof coupe.plus);
    copier(avant, pointsDe(0), 32); pointsJeu(seq); classerTous(); coupe.n = n;
    for (int r = 0; r < n; r++) { int o = ordre[r]; if (o < 8) *pointsDe(o) = avant[o] + GAIN(r); else coupe.plus[o - 8] += GAIN(r); }
    if (joueurs == 2) { u32 a = U32(seq, 0x328), b = U32(seq, 0x344); if (a != b) cle[a > b] = 1; }   /* comme le jeu : a egalite, le joueur le plus rapide */
    for (int i = 0; i < n; i++) { int k = i; for (; k; k--) { int o = coupe.ordre[k - 1], d = total(o) - total(i); if (d > 0 || (!d && (i > 1 || o > 1 || cle[o] >= cle[i]))) break; coupe.ordre[k] = o; } coupe.ordre[k] = i; }   /* a egalite, les 8 du jeu d'abord, le joueur en tete */
    /* Le tableau du jeu n'a que 8 places : chacun des 8 a la sienne s'il est dans les 8 premiers ; les autres bouchent les trous, un joueur jamais sur le podium. */
    for (int r = 0; r < 8; r++) place[r] = coupe.ordre[r] < 8 ? coupe.ordre[r] : -1;
    for (int o = 7; o >= 0; o--) if (rangGeneral(o) > 7) libres[q++] = o;   /* les joueurs a la fin */
    for (int r = 0, k = 0; r < 8; r++) if (place[r] < 0) place[r] = libres[k++];
    for (int r = 0; r < 3; r++) if (place[r] < joueurs && rangGeneral(place[r]) > 7) for (int k = 7; k > 2; k--) if (place[k] >= joueurs) { int x = place[k]; place[k] = place[r]; place[r] = x; break; }
    for (int r = 0; r < 8; r++) { U32(seq, 0x2d8 + 4 * r) = place[r]; if (place[r] < joueurs) U32(seq, 0x32c + 0x1c * place[r]) = r; }
    for (int r = 0; r < 3; r++) { int o = coupe.ordre[r]; char *k = (char *)PTR(rcmA, 0x38) + 0x30 + 0x18 * o; if (o > 7) CHAQUE if (o - 8 >= pq->premier && o - 8 < pq->premier + NB) k = (char *)infoB + 0x30 + 0x18 * (o - 8 - pq->premier);
        coupe.duo[r][0] = U32(PTR(k, 0), 0); coupe.duo[r][1] = U16(PTR(k, 8), 0); coupe.duo[r][2] = U16(PTR(k, 0x10), 0); }
    for (int r = 0; r < n; r++) if (r < 3 || coupe.ordre[r] < joueurs) OSReport("[12] coupe %d/%d : kart %d, %d points\n", r + 1, n, coupe.ordre[r] + 1, total(coupe.ordre[r]));
}
int rangJeu(void *seq);                                JEU(rangJeu, 0x801400fc)       /* SequenceInfo::getPlayerRankGP : 0 pour le premier, decide de la coupe gagnee */
//@bl 0x8013629c rangCoupe
int rangCoupe(void *seq) { if (!coupe.n) return rangJeu(seq); int r = rangGeneral(0); if (S16(0x803bb27c, 0x1e) == 2 && rangGeneral(1) < r) r = rangGeneral(1); return r > 7 ? 7 : r; }
int gagneJeu(void *seq);                               JEU(gagneJeu, 0x80140038)      /* SequenceInfo::isGameClr : un joueur a-t-il au moins les points du 3e ? */
//@bl 0x801272dc gagneCoupe
int gagneCoupe(void *seq) { if (!coupe.n) return gagneJeu(seq); int p = total(0), t = total(coupe.ordre[2]); if (S16(0x803bb27c, 0x1e) == 2 && total(1) > p) p = total(1); return p >= t; }
//@bl 0x801363ec podium
void podium(void *info, int i, u32 kart, u32 a, void *m, u32 b, void *m2) {   /* un kart en plus dans les trois premiers ; le premier garde son char de parade */
    if (coupe.n && i < 3 && coupe.ordre[i] > 7) { if (i) kart = coupe.duo[i][0]; a = coupe.duo[i][1]; b = coupe.duo[i][2]; }
    OSReport("[12] podium %d : kart %d, %d + %d\n", i + 1, kart, a, b); mettreKart(info, i, kart, a, m, b, m2);
}

//@bl 0x80126a50 pageCalc
//@bl 0x80126b24 pageCalc
//@ddd 0x80311af0 pageCalc
//@ddd 0x80311b38 pageCalc
void pageCalc(void *r2d, void *manette) {
    if (actif && !page) { classerTous(); page = 1; image = 0; }
    if (actif && page < 3) { /* A pour passer, sinon 12 secondes */
        if (++image < 45 || (!(U32(manette, 0x1c) & 0x100) && image < SECONDES(12))) return;
        image = 0; if (page == 1 && !EN_LIGNE && coupe.n) { page = 2; return; }
        if (page == 2) {   /* Result2D::s_state et son compteur : on joue la derniere image de ses deux tableaux, qui ne connaissent que 8 karts, et on arrive droit au choix "course suivante" */
            U32(0x803d5570, 0) = 0; U32(r2d, 0x197c) = 0x168; calcResultat(r2d, manette); U32(r2d, 0x197c) = 0xe6; calcResultat(r2d, manette);
        }
        page = 3;
    }
    calcResultat(r2d, manette);
}

/* Dessin : on emprunte l'image du kart 7 de la mini-carte (IA), deja prete pour des textures teintees. */
static void *img; static void *(*changer)(void *, void *, int);
void choisirPinceau(void *image) { img = image; changer = (void *(*)(void *, void *, int))PTR(PTR(img, 0), 0x110); }
void tex(void *timg, f32 x, f32 y, f32 l, f32 h, u32 haut, u32 bas) {
    if (!timg) return;
    changer(img, timg, 0); U32(img, 0x150) = U32(img, 0x154) = haut; U32(img, 0x158) = U32(img, 0x15c) = bas; dessinImage(img, 0, 0, 0, x, y, l, h);
}
f32 chiffre(int c, f32 x, f32 y, f32 h, u32 haut, u32 bas) { tex(PTR(gCOMMUN, 4 + 4 * c), x, y, h * .8f, h, haut, bas); return x + h * .62f; }
static f32 point(f32 x, f32 y, f32 h) { tex(texteAscii(gCOMMUN, '.'), x - h * .06f, y, h * .8f, h, -1, 0xffe890ff); return x + h * .4f; }
static f32 avance(char c, f32 h) { return h * (c == ' ' ? .36f : c == 'I' ? .47f : .69f); }
static void ecrire(const char *s, f32 x, f32 y, f32 h, u32 haut, u32 bas) { for (; *s; s++) { if (*s != ' ') tex(texteAscii(gCOMMUN, *s), x, y, h * .86f, h, haut, bas); x += avance(*s, h); } }
static f32 nombre(int v, f32 droite, f32 y, f32 h, u32 haut, u32 bas) { do { droite -= h * .62f; chiffre(v % 10, droite, y, h, haut, bas); v /= 10; } while (v); return droite; }   /* cale a droite ; rend son bord gauche */
static void dessinerClassement(void *r2d) {
    void *ctx = PTR(r2d, 4); ((void (*)(void *))PTR(PTR(ctx, 0), 0x14))(ctx); /* J2DGrafContext::setPort */
    static const u32 fond = 0x000000a8, bande[2] = {0xffffff14, 0xffffff28}, fondJoueur[4] = {0xe0304cc0, 0x2c58e0c0, 0x28b040c0, 0xe0b020c0};
    static const u32 teinte[4][2] = {{0xfff6a0ff, 0xf0a010ff}, {0xffffffff, 0xa8b4c8ff}, {0xffd0a0ff, 0xc06830ff}, {0xf0dcffff, 0x9080f0ff}};
    int colonnes = n <= 12 ? 1 : n <= 32 ? 2 : n <= 60 ? 3 : 5, lignes = (n + colonnes - 1) / colonnes;
    int general = page == 2; f32 sommet = general ? 58 : 28, pas = (420 - sommet) / lignes, l = 580.0f / colonnes, h; if (pas > 32) pas = 32; h = pas * .86f;
    choisirPinceau(PTR(gRACE2D, 0x1130 + 4 * 7));
    void *avant = PTR(PTR(img, 0x100), 0x20); u32 coins[4]; copier(coins, &U32(img, 0x150), 16);
    u8 visible = U8(img, 0xb0), alpha = U8(img, 0xb2); U8(img, 0xb0) = 1; U8(img, 0xb2) = 255;   /* le jeu efface la mini-carte a l'arrivee */
    J2DFillBox(-160, -20, 960, 500, &fond);            /* en 16/9, DDD montre de -101 a 710 */
    if (general) ecrire(U32(0x803d4980, 0) == 1 ? "CLASSEMENT DE LA COUPE" : "CUP STANDINGS", 14, 26, 26, 0xffff00ff, -1);
    for (int passe = 0; passe < 2; passe++) for (int r = 0; r < n; r++) { /* bandes, puis images */
        int c = r / lignes, v = r % lignes, o = general ? coupe.ordre[r] : ordre[r], j = ligne[o].joueur, g = image * 3 - v * 2 - c * 6; /* arrivee par la droite, ligne apres ligne */
        if (g < 0) continue;
        f32 x = 14 + c * (l + 6) + (g < 20 ? (20 - g) * (20 - g) * 1.6f : 0), y = sommet + v * pas, q; const u32 *t = teinte[r < 3 ? r : 3];
        if (!passe) { J2DFillBox(x, y, l, pas - 2, j ? &fondJoueur[(j - 1) & 3] : &bande[v & 1]); continue; }
        q = x + 4; { int d = r + 1; f32 z = h * .9f; if (d > 99) q = chiffre(d / 100, q, y + 1, z, t[0], t[1]); else if (n > 99) q += z * .62f;
            if (d > 9) q = chiffre(d / 10 % 10, q, y + 1, z, t[0], t[1]); else q += z * .62f; q = chiffre(d % 10, q, y + 1, z, t[0], t[1]) + h * .35f; }
        for (int k = 0; k < 2; k++) { u32 id = ligne[o].pilote[k] ? U16(ligne[o].pilote[k], 0) - 1 : 99; if (id < 20) tex(PTR(gCOMMUN, 0x98 + 4 * id), q, y, h, h, -1, -1); q += h * 1.05f; }
        if (ligne[o].nom) for (int k = 0; k < 3; k++) { tex(texteAscii(gCOMMUN, ligne[o].nom[k]), q, y + h * .14f, h * .6f, h * .72f, -1, j ? 0xffe890ff : 0xb0b8c8ff); q += h * .52f; }
        if (general) { f32 z = h * .8f, d = x + l - 6; if (colonnes < 4) { d -= z * 1.9f; ecrire("PTS", d + z * .1f, y + h * .14f, z * .8f, 0xd0e4ffff, 0x90b0e0ff); } nombre(total(o), d, y + h * .1f, z, t[0], t[1]); continue; }
        if (coupe.n && !EN_LIGNE && r < 7) { f32 z = h * .72f, d = colonnes > 3 ? x + l - 4 : x + l - 8.6f * z * .62f - z * .5f; ecrire("+", nombre(GAIN(r), d, y + h * .16f, z, 0xffff80ff, 0xffb020ff) - z * .66f, y + h * .16f, z, 0xffff80ff, 0xffb020ff); }
        if (colonnes > 3) continue;                    /* 5 colonnes : plus la place pour les temps */
        { u32 ms = ligne[o].temps, s = ms / 1000, m = s / 60; f32 z = h * .72f, w = z * .62f, b = y + h * .16f;
            ms %= 1000; s %= 60; q = x + l - 8.6f * w; if (m > 99) m = 99;
            q = chiffre(m / 10, q, b, z, -1, 0xffe890ff); q = chiffre(m % 10, q, b, z, -1, 0xffe890ff);
            q = point(q, b, z);
            q = chiffre(s / 10, q, b, z, -1, 0xffe890ff); q = chiffre(s % 10, q, b, z, -1, 0xffe890ff);
            q = point(q, b, z);
            q = chiffre(ms / 100, q, b, z, -1, 0xffe890ff); q = chiffre(ms / 10 % 10, q, b, z, -1, 0xffe890ff); chiffre(ms % 10, q, b, z, -1, 0xffe890ff); }
    }
    changer(img, avant, 0); copier(&U32(img, 0x150), coins, 16); U8(img, 0xb0) = visible; U8(img, 0xb2) = alpha;
}

//@bl 0x80126638 pageDessin
//@ddd 0x80354fa8 pageDessin
void pageDessin(void *r2d) { if (actif && (page == 1 || page == 2) && gRACE2D) dessinerClassement(r2d); else dessinResultat(r2d); }
