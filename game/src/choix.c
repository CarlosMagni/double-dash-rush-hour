/* Nombre de karts choisi dans le jeu : croix (ou stick C) gauche/droite sur l'ecran des coupes du Grand Prix.
   Les deux crochets sont des appels de cet ecran seul (SceneCourseSelect) : rien ne tourne ailleurs ni en course. */
#include "douze.h"

void etatChoix(void *scene);                           JEU(etatChoix, 0x80169bd8)      /* ecran en place, attend une touche */
void dessinerEcran(void *, f32 x, f32 y, void *port);  JEU(dessinerEcran, 0x80030f4c)  /* J2DScreen::draw */
void setPort(void *port);                              JEU(setPort, 0x800270a0)        /* J2DOrthoGraph::setPort */
void ctPrint(void *, void *police, f32);               JEU(ctPrint, 0x8002e484)
f32 ecrire(void *, f32 x, f32 y, const char *, ...);   JEU(ecrire, 0x8002e950)
void sonMenu(void *, u32);                             JEU(sonMenu, 0x80115ea4)
#define GRAND_PRIX(scene) (U32(scene, 0x334) == 1) /* choix d'une coupe ; 2 = choix d'un circuit (contre la montre, VS), ou la greffe ne sert pas */
#define GAUCHE 0x10001 /* stick C, croix */
#define DROITE 0x20002

/* Cran suivant ou precedent ; un nombre hors liste (lanceur) rejoint son voisin. */
static int cran(int n, int sens) {
#ifdef DDD
    static const u8 crans[] = {8, 12, 16, 20, 24, 32, 48, 64, 80}; /* 28 Mo reserves dans DDD : 88 karts au plus */
#else
    static const u8 crans[] = {8, 12, 16, 20, 24, 32, 48, 64, 100};
#endif
    int i, r = n;
    if (sens > 0) { for (i = 8; i >= 0; i--) if (crans[i] > n) r = crans[i]; }
    else for (i = 0; i < 9; i++) if (crans[i] < n) r = crans[i];
    return r;
}

static int dit; /* dernier nombre ecrit au journal ; remis a zero a chaque entree dans l'ecran */

//@bl 0x80169360 choisir
void choisir(void *scene) {
    int n = nbKarts;
    if (GRAND_PRIX(scene)) {
        for (int i = 0; i < 4; i++) {
            u32 t = U32(((void **)0x8035c638)[i], 0x1c); /* gpaGamePad[i] : touches qui viennent d'etre enfoncees */
            if (t & DROITE) n = cran(n, 1); else if (t & GAUCHE) n = cran(n, -1);
        }
        if (n != nbKarts) { nbKarts = n; sonMenu(G(0x803d5498), 0x20000); }
        if (n != dit) OSReport("[12] choix : %d karts\n", dit = n);
    }
    etatChoix(scene);
}

//@bl 0x801692fc crochetChoix
__asm__(".globl crochetChoix\ncrochetChoix: mr 5, 28\n b dessinerChoix\n");
void dessinerChoix(void *ecran, f32 x, f32 y, void *port, void *scene) {
    static u32 p[0x5c / 4]; int n = nbKarts;
    dessinerEcran(ecran, x, y, port);
    if (!GRAND_PRIX(scene)) return;
    if (!U32(scene, 0x338)) dit = 0; /* 0 : l'ecran arrive */
    setPort(port); ctPrint(p, G(0x803d5c00), 0); /* police du jeu, kartfont.bfn */
    F32(p, 0x50) = F32(p, 0x54) = 22;
    for (int i = 0; i < 2; i++) { /* ombre, puis texte ; places fixes pour que rien ne bouge quand le nombre change */
        f32 h = F32(scene, 0x358) + 24 - 2 * i, v = 84 - 2 * i; /* 0x358 : glissement de l'ecran a l'entree et a la sortie */
        U32(p, 0x40) = U32(p, 0x44) = i ? 0xffffffff : 0x000000c0;
        ecrire(p, h, v, "KARTS");
        ecrire(p, h + (n > 99 ? 138 : n > 9 ? 143 : 151), v, "%d", n);
        if (i) U32(p, 0x40) = U32(p, 0x44) = 0xffd800ff; /* jaune du stick C : la commande */
        ecrire(p, h + 96, v, "C"); ecrire(p, h + 117, v, "<"); ecrire(p, h + 182, v, ">");
    }
}
