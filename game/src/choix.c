/* Branche l'ecran "combien de karts ?" (page.c) : avant la coupe en Grand Prix, avant le circuit en ligne. */
#include "douze.h"
#include "dessin.h"

void etatChoix(void *scene);                           JEU(etatChoix, 0x80169bd8)      /* ecran en place, attend une touche */
void dessinerEcran(void *, f32 x, f32 y, void *port);  JEU(dessinerEcran, 0x80030f4c)  /* J2DScreen::draw */
#define GRAND_PRIX(scene) (U32(scene, 0x334) == 1) /* choix d'une coupe ; 2 = choix d'un circuit (contre la montre, VS), ou la greffe ne sert pas */

//@bl 0x80169360 choisir
void choisir(void *scene) {
    if (GRAND_PRIX(scene) && ouverte < 2) {
        if (!ouverte) ouvrirPage(nbKarts);
        nbKarts = calculerPage();
        if (!(U32(((char **)0x8035c638)[0], 0x1c) & 0x200)) return; /* B : l'ecran des coupes fait son retour habituel */
    }
    etatChoix(scene);
}

//@bl 0x801692fc crochetChoix
__asm__(".globl crochetChoix\ncrochetChoix: mr 5, 28\n b dessinerChoix\n");
void dessinerChoix(void *ecran, f32 x, f32 y, void *port, void *scene) {
    dessinerEcran(ecran, x, y, port);
    if (!GRAND_PRIX(scene)) return;
    if (!U32(scene, 0x338)) ouverte = 0; /* 0 : l'ecran arrive, a l'aller comme au retour */
    if (ouverte == 1) dessinerPage(port);
}

#ifdef DDD
/* En ligne : le nombre part avec le vote (canal.c), et le serveur le rend identique a tous. */
u32 lireServeur(void *client, void *info);             JEU(lireServeur, 0x8034c6ac)    /* CubeClient::read */
void dessinerMinuteur(void *minuteur, void *port);     JEU(dessinerMinuteur, 0x80310fe8) /* OnlineTimer::draw */
static u32 derniere; static int attente;
//@ddd 0x8032015c choisirEnLigne
u32 choisirEnLigne(void *client, void *info) {
    u32 r = lireServeur(client, info), t = tb(); int n = voeu ? voeu : nbKarts, m;
    if (t - derniere > 60750000 / 2) { ouverte = 0; attente = 0; }           /* plus d'une demi-seconde sans passer ici : on vient d'arriver */
    derniere = t;
    if (!salleBots() || ouverte > 1) return r;
    n = n > 24 ? 24 : n & ~1; voeu = n;                                      /* le reglage hors ligne sert de point de depart, sans compter comme un choix */
    if (!ouverte) ouvrirPage(n);
    m = calculerPage(); if (++attente > 600) ouverte = 2;                    /* 10 secondes : le vote a son propre minuteur */
    if (m != n) { voeu = m; nbTouche = 1; }
    for (int i = 0; i < 4; i++) { char *p = ((char **)0x8035c638)[i]; U32(p, 0x1c) = U32(p, 0x30) = 0; } /* rien pour l'ecran cache */
    return r;
}
//@ddd 0x803200f8 dessinerEnLigne
void dessinerEnLigne(void *minuteur, void *port) { if (ouverte == 1 && salleBots()) dessinerPage(port); dessinerMinuteur(minuteur, port); }
#endif
