/* Starting grid, memory and speed measurements. (Comments below are in French.) */
/* Nombre de karts reglable : grille de depart des karts en plus, et releve de vitesse. */
#include "core.h"

u32 tb(void) { u32 t; __asm__ volatile("mftb %0" : "=r"(t)); return t; }

/* Grille : VOIES karts par ligne, derriere les 8 du jeu (qui occupent +250 a -1350 le long de la piste, +/-600 en travers).
   Les lignes remontent la piste en suivant la ligne centrale du circuit (celle des IA), virages compris. */
#define VOIES 5
#define ECART 280.0f
void *getFirstCLPoint(void *course, int groupe); JEU(getFirstCLPoint, 0x80178eb4) /* CLPoint : +4 donnees (x, y, z, .., echelle +0x10), +8 precedents[4] */
f32 racine(f32 x) { double r; if (x <= 0) return 0; __asm__("frsqrte %0, %1" : "=f"(r) : "f"((double)x)); for (int i = 0; i < 3; i++) r = r * (1.5 - 0.5 * x * r * r); return (f32)(x * r); }
void grille(void *rcm, f32 *pos, f32 *dir, int n) {
    f32 c = getStartPoint(rcm, pos, dir, 0) & 0xff ? 600.0f : -600.0f; int k = pq->premier + n, i;
    f32 f[3] = { pos[0] - dir[0] * 250.0f + dir[2] * c, pos[1], pos[2] - dir[2] * 250.0f - dir[0] * c }; /* milieu de la piste au point de depart */
    surGrille(k, pos); f32 d = 1650.0f + (k / VOIES) * ECART, l = 0, x = 0, z = 0, m = 1e18f, *b;
    char *p = getFirstCLPoint(PTR(rcm, 0x44), 0), *q = 0;
    for (i = 0; i < 300 && p; i++, p = PTR(p, 8)) { /* point central le plus proche derriere le depart */
        b = PTR(p, 4); x = b[0] - f[0]; z = b[2] - f[2];
        if (x * dir[0] + z * dir[2] < -100.0f && x * x + z * z < m) { m = x * x + z * z; q = p; }
    }
    for (i = 0; i < 60 && q; i++) {
        b = PTR(q, 4); x = f[0] - b[0]; z = f[2] - b[2]; l = racine(x * x + z * z);
        if (d <= l) break;
        d -= l; f[0] = b[0]; f[1] = b[1]; f[2] = b[2]; q = PTR(q, 8);
    }
    if (!q || l <= 0) return;
    x /= l; z /= l; f32 t = (k % VOIES - (VOIES - 1) / 2) * ECART;
    pos[0] = f[0] - x * d + z * t; pos[1] = f[1] + (b[1] - f[1]) * d / l + 60.0f; pos[2] = f[2] - z * d - x * t;
    dir[0] = x; dir[1] = 0; dir[2] = z; surGrille(k, pos);
    if (n == 0) OSReport("[12] grille kart %d : %d %d %d echelle %d\n", 9 + k, (int)pos[0], (int)pos[1], (int)pos[2], (int)b[4]);
}

/* Toutes les 120 images : images par seconde EMULEE (dit si le CPU emule suit, quelle que soit la vitesse de l'hote), temps passe dans les paquets, avancee. */
void releve(void) {
    static u32 image, avant; static f32 vu[MAX_PAQUETS * 8][3];
    if (image++ % 120) return;
    u32 t = tb(), d = t - avant, b = tempsB; avant = t; tempsB = 0;
    int bouge = 0, hors = 0, i = 0; f32 mn = 1e9f, mx = -1e9f, bas = 1e9f;
    CHAQUE for (int j = 0; j < NB; j++, i++) {
        f32 *p = &F32(PTR(rcmB, 0x48 + 4 * j), 0x5c), a = p[-2], dx = p[0] - vu[i][0], dz = p[2] - vu[i][2];
        if (dx * dx + dz * dz > 1e4f) bouge++;
        if (p[1] < vu[i][1] - 3000.0f) hors++; /* chute */
        for (int k = 0; k < 3; k++) vu[i][k] = p[k];
        if (a < mn) mn = a;
        if (a > mx) mx = a;
        if (p[1] < bas) bas = p[1];
    }
    OSReport("[12] image %d karts %d img/s*10 %d paquets us/img %d bougent %d/%d avance %d a %d chutes %d ybas %d joueur %d\n", image, nbCrees, (int)(48600000000.0f / (f32)d),
        (int)((f32)b / (40.5f * 120.0f)), bouge, nbCrees - 8, (int)(mn * 1000), (int)(mx * 1000), hors, (int)bas, (int)(F32(PTR(rcmA, 0x48), 0x54) * 1000));
}

/* La table des fichiers du disque est chargee juste sous 0x83000000, en plein dans l'arene agrandie : on la monte en haut des 64 Mo avant d'ouvrir l'arene. */
void OSSetArenaHi(void *); JEU(OSSetArenaHi, 0x800e6d84)
//@gc bl 0x800e5cc8 ouvrirArene
void ouvrirArene(void *haut) {
    void *fst = G(0x80000038), *la = (void *)0x83f00000;
    if (fst < la) { copier(la, fst, (U32(0x8000003c, 0) + 3) & ~3u); G(0x80000038) = la; }
    OSSetArenaHi(haut);
}
