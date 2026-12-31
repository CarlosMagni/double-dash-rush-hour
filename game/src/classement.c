/* Classement de fin de course avec TOUS les karts : une page a nous, montree avant l'ecran de resultats du jeu (fige a 8 lignes).
   On se place devant l'appel a Result2D::calc et a Result2D::draw : dans le jeu, et dans le code en ligne de DDD (//@ddd). */
#include "douze.h"

void calcResultat(void *r2d, void *manette);           JEU(calcResultat, 0x8013a6d0)
void dessinResultat(void *r2d);                        JEU(dessinResultat, 0x801399e0)
void setForceGoal(void *checker);
int getStatus2Kart(int joueur);
void J2DFillBox(f32 x, f32 y, f32 l, f32 h, const u32 *couleur); JEU(J2DFillBox, 0x800273cc)
void dessinImage(void *img, int miroirX, int miroirY, int tourne, f32 x, f32 y, f32 l, f32 h); JEU(dessinImage, 0x8002c97c) /* J2DPicture::draw : regle la carte graphique et la remet en etat */
void *texteAscii(void *commun, int c);                 JEU(texteAscii, 0x801de75c) /* Kart2DCommon::getAsciiTexture */
#define gRACE2D G(0x803d5580)
#define gCOMMUN G(0x803d5cb8)                          /* Kart2DCommon : +0x04 chiffres[11], +0x98 tetes des 20 pilotes */
#define SECONDES(s) (50 * (s))

static struct { u32 temps; void *pilote[2]; const char *nom; u8 joueur; } ligne[128];
static u8 ordre[128];
static int n, image;
u8 page;                                               /* 0 : pas encore, 1 : a l'ecran, 2 : passee. Remis a 0 par creer() */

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

//@bl 0x80126a50 pageCalc
//@bl 0x80126b24 pageCalc
//@ddd 0x80311af0 pageCalc
//@ddd 0x80311b38 pageCalc
void pageCalc(void *r2d, void *manette) {
    if (actif && !page) { classerTous(); page = 1; image = 0; }
    if (actif && page == 1) { /* A pour passer, sinon 12 secondes */
        if (++image < 45 || (!(U32(manette, 0x1c) & 0x100) && image < SECONDES(12))) return;
        page = 2;
    }
    calcResultat(r2d, manette);
}

/* Dessin : on emprunte l'image du kart 7 de la mini-carte (IA), deja prete pour des textures teintees. */
static void *img; static void *(*changer)(void *, void *, int);
static void tex(void *timg, f32 x, f32 y, f32 l, f32 h, u32 haut, u32 bas) {
    if (!timg) return;
    changer(img, timg, 0); U32(img, 0x150) = U32(img, 0x154) = haut; U32(img, 0x158) = U32(img, 0x15c) = bas; dessinImage(img, 0, 0, 0, x, y, l, h);
}
static f32 chiffre(int c, f32 x, f32 y, f32 h, u32 haut, u32 bas) { tex(PTR(gCOMMUN, 4 + 4 * c), x, y, h * .8f, h, haut, bas); return x + h * .62f; }
static f32 point(f32 x, f32 y, f32 h) { tex(texteAscii(gCOMMUN, '.'), x - h * .06f, y, h * .8f, h, -1, 0xffe890ff); return x + h * .4f; }
static void dessinerPage(void *r2d) {
    void *ctx = PTR(r2d, 4); ((void (*)(void *))PTR(PTR(ctx, 0), 0x14))(ctx); /* J2DGrafContext::setPort */
    static const u32 fond = 0x000000a8, bande[2] = {0xffffff14, 0xffffff28}, fondJoueur[4] = {0xe0304cc0, 0x2c58e0c0, 0x28b040c0, 0xe0b020c0};
    static const u32 teinte[4][2] = {{0xfff6a0ff, 0xf0a010ff}, {0xffffffff, 0xa8b4c8ff}, {0xffd0a0ff, 0xc06830ff}, {0xf0dcffff, 0x9080f0ff}};
    int colonnes = n <= 12 ? 1 : n <= 32 ? 2 : n <= 60 ? 3 : 5, lignes = (n + colonnes - 1) / colonnes;
    f32 pas = 392.0f / lignes, l = 580.0f / colonnes, h; if (pas > 32) pas = 32; h = pas * .86f;
    img = PTR(gRACE2D, 0x1130 + 4 * 7); changer = (void *(*)(void *, void *, int))PTR(PTR(img, 0), 0x110);
    void *avant = PTR(PTR(img, 0x100), 0x20); u32 coins[4]; copier(coins, &U32(img, 0x150), 16);
    u8 visible = U8(img, 0xb0), alpha = U8(img, 0xb2); U8(img, 0xb0) = 1; U8(img, 0xb2) = 255;   /* le jeu efface la mini-carte a l'arrivee */
    J2DFillBox(-40, -20, 720, 500, &fond);
    for (int passe = 0; passe < 2; passe++) for (int r = 0; r < n; r++) { /* bandes, puis images */
        int c = r / lignes, v = r % lignes, o = ordre[r], j = ligne[o].joueur, g = image * 3 - v * 2 - c * 6; /* arrivee par la droite, ligne apres ligne */
        if (g < 0) continue;
        f32 x = 14 + c * (l + 6) + (g < 20 ? (20 - g) * (20 - g) * 1.6f : 0), y = 28 + v * pas, q; const u32 *t = teinte[r < 3 ? r : 3];
        if (!passe) { J2DFillBox(x, y, l, pas - 2, j ? &fondJoueur[(j - 1) & 3] : &bande[v & 1]); continue; }
        q = x + 4; { int d = r + 1; f32 z = h * .9f; if (d > 99) q = chiffre(d / 100, q, y + 1, z, t[0], t[1]); else if (n > 99) q += z * .62f;
            if (d > 9) q = chiffre(d / 10 % 10, q, y + 1, z, t[0], t[1]); else q += z * .62f; q = chiffre(d % 10, q, y + 1, z, t[0], t[1]) + h * .35f; }
        for (int k = 0; k < 2; k++) { u32 id = ligne[o].pilote[k] ? U16(ligne[o].pilote[k], 0) - 1 : 99; if (id < 20) tex(PTR(gCOMMUN, 0x98 + 4 * id), q, y, h, h, -1, -1); q += h * 1.05f; }
        if (ligne[o].nom) for (int k = 0; k < 3; k++) { tex(texteAscii(gCOMMUN, ligne[o].nom[k]), q, y + h * .14f, h * .6f, h * .72f, -1, j ? 0xffe890ff : 0xb0b8c8ff); q += h * .52f; }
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
void pageDessin(void *r2d) { if (actif && page == 1 && gRACE2D) dessinerPage(r2d); else dessinResultat(r2d); }
