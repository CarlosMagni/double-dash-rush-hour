/* The "how many karts" screen, drawn with the pictures of the player's disc. (Comments below are in French.) */
/* Ecran "combien de karts ?", avant le choix de la coupe (et du circuit en ligne) : stick gauche/droite, A valide, B revient. Dans DDD, haut/bas : la difficulte.
   Il cache toute la scene ; tant qu'il est ouvert, elle ne recoit aucune touche.
   Tout ce qu'on y voit est au jeu : son fond et son bandeau animes, des images de race2d.arc, toujours en memoire, et le panneau
   de courseselect.arc, que DDD charge aussi pour l'ecran du circuit (SceneFactory::loadData, MapSelect). */
#include "core.h"
#include "draw.h"

void setPort(void *port);                              JEU(setPort, 0x800270a0)     /* J2DOrthoGraph::setPort */
void dessinerEcran(void *, f32 x, f32 y, void *port);  JEU(dessinerEcran, 0x80030f4c)  /* J2DScreen::draw */
void *image2d(const char *nom, void *archive);         JEU(image2d, 0x80014594)     /* JKRFileLoader::getGlbResource : cherche dans toutes les archives ouvertes */
void sonMenu(void *, u32);                             JEU(sonMenu, 0x80115ea4)
void *ctImage(void *);                                 JEU(ctImage, 0x8002aa38)     /* J2DPicture::J2DPicture */
#define MANETTE(i) (((char **)0x8035c638)[i])          /* gpaGamePad : +0x18 touches tenues, +0x1c touches enfoncees */
#define GAUCHE 0x01010001                              /* stick, stick C, croix */
#define DROITE 0x02020002
#define BAS 0x04040004
#define HAUT 0x08080008
#define SON(n) sonMenu(G(0x803d5498), 0x20000 + (n))

int ouverte;                                           /* 0 : a montrer, 1 : a l'ecran, 2 : passee */
int nivPage;                                           /* difficulte choisie : 0 a 3, -1 : ORIGINAL */
static int image, choisi, depuis;
static struct { u32 pinceau[0x168 / 4]; f32 x[100], y[100], e[100]; } *p;   /* e : 0 absente, 1 en place, negatif : attend son tour */
static void *boite, *cadre, *triangle, *champignons, *coin, *bouton[2];
static f32 saut, coup[4]; static int vu;               /* le nombre et la fleche poussee reagissent : gauche, droite, bas, haut */

#ifdef DDD
#define FOND (EN_LIGNE ? G(0x8080fbf0) : G(0x803d5cd0)) /* OnlineBackground, MenuBackground */
#define PLUS (EN_LIGNE ? 24 : 80)                      /* 80 : memoire. En ligne 24 : verifie a deux jeux ; a 48 la console emulee sature et les ecrans divergent */
#define PAS (EN_LIGNE ? 2 : 1)                         /* le vote ne transporte que des nombres pairs */
#define NIVEAUX 1
#define NIV_MIN (EN_LIGNE ? 0 : -1)                    /* en ligne, pas d'ORIGINAL */
#define NIV_MAX (EN_LIGNE || U32(0x803bb27c, 0x10) == 2 ? 3 : -1)   /* RaceInfo::mRaceLevel : les trajectoires sont enregistrees en 150. En 50 et 100 elles iraient plus vite que le joueur, en miroir elles sont a l'envers */
#define VERT 121                                       /* hauteur du panneau vert, de 73 a 194 ; la difficulte va de 199 a 231 */
#define TETES 236                                      /* haut du panneau des tetes, qui finit a 392 */
#define TAILLE .95f                                    /* des chiffres */
#else
#define FOND G(0x803d5cd0)
#define PLUS 100
#define PAS 1
#define NIVEAUX 0
#define NIV_MIN -1
#define NIV_MAX -1
#define VERT 146
#define TETES 226
#define TAILLE 1.2f
#endif

void ouvrirPage(int n, int niv) {
    ouverte = 1; image = depuis = 0; choisi = vu = n; nivPage = niv; saut = coup[0] = coup[1] = coup[2] = coup[3] = 0;
    OSReport("[12] page ouverte, %d karts\n", n);
    ouvrirChiffres();                                  /* avant p : leur place, rendue a la fermeture, resert telle quelle */
    p = nouveau(sizeof *p); zero(p, sizeof *p); ctImage(p->pinceau);     /* refait a chaque ouverture : il vit dans le tas de l'ecran */
    PSMTXIdentity(&p->pinceau[0x80 / 4]); U8(p->pinceau, 0xb3) = 255;    /* place et opacite, que J2DPicture::drawTexCoord prend telles quelles */
    for (int i = 0; i < n; i++) p->e[i] = -(f32)i * (n < 20 ? .25f : 5.0f / n);   /* a l'ouverture, elles arrivent l'une apres l'autre */
    boite = image2d("LanNumBox01.bti", 0); cadre = image2d("Chara_Window1.bti", 0); triangle = image2d("CoomonTriangle00.bti", 0); 
    bouton[0] = image2d("FS_BTA_S3TC.bti", 0); bouton[1] = image2d("FS_BTB_S3TC.bti", 0);
    champignons = image2d("SelCourse_Kinoko1.bti", 0); coin = image2d("CommonWindow05.bti", 0);   /* le panneau vert de l'ecran des coupes ; sans son archive, on le refait avec la boite */
    if (!boite || !cadre || !triangle || !champignons || !coin || !bouton[0] || !bouton[1]) OSReport("[12] page : image manquante\n");
}

/* Une image de plus. Rend le nombre choisi (et nivPage) ; ouverte passe a 2 quand c'est valide ou quand on revient en arriere. */
int calculerPage(void) {
    static int cote, tenue, reste, son, axe, pente; int sens = 0, monte = 0, n = choisi, pas = 0;
    image++; depuis++; son++;
    for (int i = 0; i < 4; i++) {
        u32 t = U32(MANETTE(i), 0x1c), l = U32(MANETTE(i), 0x18);
        if (l & DROITE) sens = 1; else if (l & GAUCHE) sens = -1;
        if (l & HAUT) monte = 1; else if (l & BAS) monte = -1;
        if (t & 0x100) { ouverte = 2; SON(0x28); OSReport("[12] page : %d karts, niveau %d\n", choisi, nivPage); }
        if (t & 0x200) ouverte = 2;
    }
    if (ouverte == 2) { fermerChiffres(); return choisi; }
    if (NIVEAUX) {
        if (!sens && !monte) axe = 0; else if (!axe) axe = sens ? 1 : 2;   /* stick en biais : le premier sens pousse garde la main jusqu'au retour au centre */
        if (axe == 1) monte = 0; else sens = 0;
        if (monte != pente) { pente = monte; if (monte && NIV_MAX > 0 && nivPage + monte >= NIV_MIN && nivPage + monte <= NIV_MAX) { nivPage += monte; coup[monte > 0 ? 3 : 2] = 1; SON(0); } }
    }
    if (sens != cote) { cote = sens; tenue = reste = 0; }
    if (sens && ++tenue == 1) pas = 1;                 /* un coup de stick : un de plus. Stick tenu : de plus en plus vite, un par image au bout d'une seconde */
    else if (tenue > 18) { int v = 8 + (tenue - 18) * 2; reste += v < 100 ? v : 100; pas = reste / 100; reste %= 100; }
    n += sens * pas * PAS; n = n < 8 ? 8 : n > PLUS ? PLUS : n;
    if (n != choisi) { choisi = n; if (tenue == 1) depuis = 0; if (son > 4) { SON(0); son = 0; } }
    return choisi;
}

/* Un morceau d'image, de (s0, t0) a (s1, t1) en 256es, teinte de haut en bas. noir et blanc : ce que deviennent le noir et le blanc de l'image. */
static void encre(u32 noir, u32 blanc) { p->pinceau[0x14c / 4] = noir; p->pinceau[0x148 / 4] = blanc; }
static void coins(u32 a, u32 b, u32 c, u32 d) { u32 *q = &p->pinceau[0x150 / 4]; q[0] = a; q[1] = b; q[2] = c; q[3] = d; }
static void choisirImage(void *timg) { ((void *(*)(void *, void *, int))PTR(PTR(p, 0), 0x110))(p, timg, 0); }
static void coller4(f32 x, f32 y, f32 l, f32 h, int s0, int t0, int s1, int t1, int s2, int t2, int s3, int t3) {   /* les quatre coins : haut gauche, haut droite, bas gauche, bas droite */
    static f32 droit[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};      /* en 16/9, DDD elargit deja le repere (System::SetAspectRatio) : rien a corriger ici */
    ((void (*)(void *, f32, f32, f32, f32, s16, s16, s16, s16, s16, s16, s16, s16, void *))PTR(PTR(p, 0), 0x144))(p, x, y, l, h, s0, t0, s1, t1, s2, t2, s3, t3, droit);
}
static void morceau(f32 x, f32 y, f32 l, f32 h, int s0, int t0, int s1, int t1) { coller4(x, y, l, h, s0, t0, s1, t0, s0, t1, s1, t1); }
static void poserImage(void *timg, f32 cx, f32 cy, f32 l, f32 h, int miroir) { if (timg) { choisirImage(timg); morceau(cx - l / 2, cy - h / 2, l, h, miroir ? 256 : 0, 0, miroir ? 0 : 256, 256); } }
/* Une fleche orange et son bord noir. vers : 0 gauche (comme l'image du jeu), 1 droite, 2 bas, 3 haut. vive : on peut encore aller par la ; sinon, eteinte, de la couleur de son panneau (vert ou bleu). */
static void fleche(f32 cx, f32 cy, f32 t, int vers, int vive) {
    for (int i = 0; i < 2; i++) { f32 l = i ? t : t * 1.16f, x = cx - l / 2, y = cy - l / 2; int a = vers & 1 ? 256 : 0;
        if (i) encre(vive ? 0xff8a0000 : vers < 2 ? 0x34640800 : 0x10306800, vive ? 0xffffa0ff : vers < 2 ? 0x5a8c30ff : 0x3c60a0ff); else encre(0, vive ? 0x000000ff : vers < 2 ? 0x1c3c08ff : 0x000c28ff);
        if (!triangle) return; choisirImage(triangle);
        if (vers < 2) morceau(x, y, l, l, a, 0, 256 - a, 256); else coller4(x, y, l, l, 256 - a, 0, 256 - a, 256, a, 0, a, 256); }
}
static u32 entre(u32 a, u32 b, f32 k) { u32 r = 0; for (int i = 0; i < 32; i += 8) r |= (u32)((a >> i & 255) * (1 - k) + (b >> i & 255) * k) << i; return r; }
/* Panneau : les coins de l'image gardent leur taille, le reste s'etire. */
static void panneau(f32 x, f32 y, f32 l, f32 h, f32 c, u32 haut, u32 bas) {
    f32 X[4] = {x, x + c, x + l - c, x + l}, Y[4] = {y, y + c, y + h - c, y + h}; static const s16 T[4] = {0, 80, 176, 256};
    choisirImage(boite);
    for (int j = 0; j < 3; j++) { u32 a = entre(haut, bas, (Y[j] - y) / h), b = entre(haut, bas, (Y[j + 1] - y) / h); coins(a, a, b, b);
        for (int i = 0; i < 3; i++) morceau(X[i], Y[j], X[i + 1] - X[i], Y[j + 1] - Y[j], T[i], T[j], T[i + 1], T[j + 1]); }
}
/* Le panneau des coupes, vert ou bleu : ses champignons repetes, son cadre (un coin de 8 x 8, retourne et etire). */
static void panneauCoupes(f32 x, f32 y, f32 l, f32 h, u32 sombre, u32 clair) {
    if (!champignons || !coin) { encre(sombre, -1); for (int i = 0; i < 2; i++) panneau(x, y, l, h, 24, 0xfff0b0ff, 0xf0d890ff); return; }
    coins(-1, -1, -1, -1); encre(sombre, clair); choisirImage(champignons); morceau(x + 3, y + 3, l - 6, h - 6, 0, 0, (int)(l * 2), (int)(h * 4));
    f32 X[4] = {x, x + 8, x + l - 8, x + l}, Y[4] = {y, y + 8, y + h - 8, y + h}; static const s16 T[4] = {0, 240, 240, 0};
    encre(0x18000000, 0xe8d090ff); choisirImage(coin);
    for (int i = 0; i < 9; i++) { int a = i % 3, b = i / 3; if (i != 4) morceau(X[a], Y[b], X[a + 1] - X[a], Y[b + 1] - Y[b], a == 2 ? 256 : T[a], b == 2 ? 256 : T[b], a == 0 ? 256 : T[a + 1], b == 0 ? 256 : T[b + 1]); }
}
static f32 pas(char c, f32 h) { return h * (c == ' ' ? .36f : c == 'I' ? .47f : .69f); }
static f32 largeur(const char *s, f32 h) { f32 l = 0; for (; *s; s++) l += pas(*s, h); return l; }
static void mot(const char *s, f32 x, f32 cy, f32 h, u32 haut, u32 bas) {
    coins(haut, haut, bas, bas); for (; *s; s++) { f32 l = pas(*s, h); if (*s != ' ') poserImage(texteAscii(gCOMMUN, *s), x + l / 2, cy, h * .86f, h, 0); x += l; }
}

void dessinerPage(void *port) {
    int n = choisi, fr = U32(0x803d4980, 0) == 1;      /* 1 : francais */
    f32 t0 = image < 12 ? 1 - image / 12.0f : 0, entree = t0 * t0;       /* arrivee : le titre descend, le panneau monte */
    char *bandeau = G(0x803d5cd8); void *fond = FOND;   /* MenuTitleLine */
    if (n != vu) { saut = 1; coup[n > vu] = 1; vu = n; }
    if (fond) dessinerEcran(fond, 0, 0, port);
    if (bandeau) { u8 *v = &U8(PTR(bandeau, 0x120), 0xb0), avant = *v; *v = 0; dessinerEcran(bandeau + 8, 0, 0, port); *v = avant; }   /* le bandeau sans son titre */
    setPort(port); encre(0, -1);
    { const char *titre = fr ? "COMBIEN DE KARTS ?" : "HOW MANY KARTS?"; f32 h = 38, l = largeur(titre, h), x = 304 - l / 2;
        if (EN_LIGNE) { if (l > 440) { h *= 440 / l; l = 440; } x = 304 - l / 2; if (x + l > 472) x = 472 - l; }   /* a droite, le minuteur du vote */
        mot(titre, x, 40 - 70 * entree, h, 0xffff00ff, 0xffffffff); }

    /* Le nombre et ses deux fleches, sur le panneau vert des coupes. En ligne, le minuteur du vote descend a 72 : le panneau commence dessous. */
    f32 bas = 330 * entree, milieu = 73 + VERT / 2.0f + bas;
    panneauCoupes(17, 73 + bas, 574, VERT, 0x407900ff, 0x4e9000ff);
    { f32 f = (image % 50) / 50.0f, souffle = 4 * f * (1 - f); coins(-1, -1, -1, -1);
        for (int i = 0; i < 2; i++) { int vive = i ? n < PLUS : n > 8; f32 d = 196 + (vive ? 5 * souffle + 8 * coup[i] : 0), t = 70 + (vive ? 12 * coup[i] : 0), x = i ? 304 + d : 304 - d;
            fleche(x, milieu, t, i, vive); coup[i] *= .8f; } }
    encre(0, -1);
    { int c[3], k = 0; f32 s = TAILLE + .06f * saut, x; if (n > 99) c[k++] = n / 100; if (n > 9) c[k++] = n / 10 % 10; c[k++] = n % 10;
        x = 304 - (43 * (k - 1) + 60) * s / 2; saut *= .82f;
        coins(0xffffa0ff, 0xffc020ff, 0xff9a10ff, 0xffd848ff);
        for (int i = 0; i < k; i++, x += 43 * s) { void *g = chiffrePage(c[i]); if (g) poserImage(g, x + 32 * s, milieu + 3, 64 * s, 112 * s, 0); else poserImage(PTR(gCOMMUN, 4 + 4 * c[i]), x + 30 * s, milieu + 3, 80 * s, 100 * s, 0); }
        if (!(image & 7)) for (int i = 0; i < 10; i++) if (!chiffrePret(i)) { chiffrePage(i); break; } }   /* les autres chiffres, un par un, pour ne jamais faire attendre */

    /* La difficulte des bots, entre les deux panneaux : une ligne, la fleche du bas pour plus facile, celle du haut pour plus dur. */
    if (NIVEAUX) { static const struct { const char *fr, *en; u32 haut, bas; } N[] = {{"ORIGINAL", "ORIGINAL", -1, 0xa8d0ffff}, {"FACILE", "EASY", 0xd0ffa0ff, 0x50d030ff}, {"MOYEN", "MEDIUM", 0xffffa0ff, 0xffd020ff}, {"DIFFICILE", "HARD", 0xffe0a0ff, 0xff9010ff}, {"EXPERT", "EXPERT", 0xffa080ff, 0xff2818ff}};
        int v = NIV_MAX < 0 ? -1 : nivPage; f32 y = 215 + bas; const char *m = fr ? N[v + 1].fr : N[v + 1].en;
        panneauCoupes(17, 199 + bas, 574, 32, 0x001440ff, 0x001c56ff);
        for (int i = 2; i < 4 && NIV_MAX > 0; i++) { coins(-1, -1, -1, -1); fleche(i == 2 ? 200 : 408, y, 22 + 4 * coup[i], i, i == 2 ? v > NIV_MIN : v < NIV_MAX); coup[i] *= .8f; }
        encre(0, -1); mot("BOTS", 36, y, 18, -1, 0xa8d0ffff); mot(m, 304 - largeur(m, 25) / 2, y, 25, N[v + 1].haut, N[v + 1].bas);
        if (NIV_MAX < 0) { m = fr ? "NIVEAUX EN 150CC" : "LEVELS IN 150CC"; mot(m, 572 - largeur(m, 16), y, 16, -1, 0xa8d0ffff); } }   /* pourquoi le stick n'y change rien */

    /* Le peloton : une case par kart, 8, 12, 16 ou 20 par rang selon le nombre, toujours sur la meme largeur. */
    { int m = n <= 16 ? 8 : n <= 36 ? 12 : n <= 64 ? 16 : 20, rangs = (n + m - 1) / m; f32 t = 536.0f / m, gx = 36 + t / 2, gy = (TETES + 392) / 2.0f - rangs * t / 2 + t / 2, c = m < 20 ? t * .97f : 0, g = m < 20 ? .86f : 1.0f;   /* a 20 par rang, plus de cadres : de plus grandes tetes */
        panneauCoupes(17, TETES + bas, 574, 392 - TETES, 0x001440ff, 0x001c56ff);
        coins(-1, -1, -1, -1); encre(0x04102800, 0x2c447860); for (int i = n; c && i < m * rangs; i++) poserImage(cadre, gx + i % m * t, gy + i / m * t + bas, c, c, 0);
        encre(0x0c38b000, 0x74aaf4ff);
        for (int i = 0; i < 100; i++) { f32 x = gx + i % m * t, y = gy + i / m * t;
            if (i >= n) { if (p->e[i] > 1) p->e[i] = 1; p->e[i] -= .25f; if (p->e[i] < 0) p->e[i] = 0; } else if (p->e[i] < 1) p->e[i] += .125f;
            if (p->e[i] <= 0 || (i < n && p->e[i] <= .125f)) { p->x[i] = x; p->y[i] = y; } else { p->x[i] += (x - p->x[i]) * .45f; p->y[i] += (y - p->y[i]) * .45f; }
            if (i < n && c) poserImage(cadre, p->x[i], p->y[i] + bas, c, c, 0); }
        encre(0, -1);
        for (int q = 0; q < 20; q++) for (int j = 0; j < 100; j += 20) { int i = j + (q + j / 20 * 7) % 20; if (p->e[i] <= 0) continue;   /* decalees de 7 par tour : jamais deux fois la meme colonne */
            f32 e = p->e[i], s = (e < .6f ? e * 2.1f : e < 1 ? 1.26f - (e - .6f) * .65f : 1) * t * g;
            poserImage(PTR(gCOMMUN, 0x98 + 4 * q), p->x[i] + .03f * t, p->y[i] - .04f * t + bas, s, s, 0); } }

    { const char *r = fr ? "RETOUR" : "BACK"; f32 h = 25, l = 30 + largeur("OK", h) + 44 + 30 + largeur(r, h), x = 304 - l / 2, y = 412 + bas;
        for (int i = 0; i < 2; i++) { coins(-1, -1, -1, -1); poserImage(bouton[i], x + 13, y, 28, 28, 0); mot(i ? r : "OK", x + 32, y, h, -1, 0xa8d0ffff); x += 30 + largeur("OK", h) + 44; } }
}
