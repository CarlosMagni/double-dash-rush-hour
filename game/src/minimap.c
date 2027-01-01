/* Heads of the added karts on the minimap. (Comments below are in French.) */
/* Mini-carte : les tetes des karts en plus, dessinees juste avant celles des 8 du jeu (qui passent donc par-dessus, le joueur en dernier). */
#include "core.h"

void drawK2D(void *img, int plein, f32 x, f32 y, f32 l, f32 h);              JEU(drawK2D, 0x8012c7bc)
void getMapPos(void *race2d, int sens, const f32 *pos, f32 *surCarte);       JEU(getMapPos, 0x8014e640)
#define gRACE2D G(0x803d5580)

/* En ligne, seuls les vrais joueurs gardent leur nom au-dessus du kart et leur numero sur la carte : pas les bots du serveur, comme les karts en plus.
   Le jeu remonte l opacite des noms de 8 par image quand le kart est en vue : remise a 0 a chaque image, elle reste invisible. */
static void cacherEtiquettes(char *r) {
#ifdef DDD
    if (EN_LIGNE) for (int i = 0; i < 8; i++) if (bot(i)) {
        U8(PTR(r, 0x1150 + 4 * i), 0xb2) = 0;                                    /* Race2D::m_playerPictures */
        for (int e = 0; e < 4; e++) U8(PTR(r, 0x238 + 32 * e + 4 * i), 0xb2) = 0; /* Race2D::m_playerMarkPictures, dont les lettres du nom copient l opacite */
    }
#endif
}

typedef void *(*ChangerTexture)(void *img, void *timg, int);                 /* rend la texture d avant */

/* Appel remplace : dessin de la ligne de depart sur la carte, dans drawCourse. glisse : decalage de la carte a son entree, encore dans f5 a cet endroit. */
//@bl 0x80148ef4 tetesCarte
void tetesCarte(void *ligne, int plein, f32 x, f32 y, f32 l, f32 h, f32 glisse) {
    drawK2D(ligne, plein, x, y, l, h); cacherEtiquettes(gRACE2D); if (!ici()) return;
    void *r = gRACE2D, *img = PTR(r, 0x1130 + 4 * 7), *avant = 0; f32 p[2];  /* on emprunte l image du kart 7 (IA) : le jeu lui remet teinte et rotation juste apres, nous la texture */
    ChangerTexture changer = (ChangerTexture)PTR(PTR(img, 0), 0x110);
    f32 e = nbCrees <= 16 ? 1.0f : nbCrees < 64 ? 0.75f : 0.55f;
    l = (F32(img, 0x28) - F32(img, 0x20)) * e; h = (F32(img, 0x2c) - F32(img, 0x24)) * e;
    F32(img, 0xc0) = 0; for (int i = 0; i < 4; i++) U32(img, 0x150 + 4 * i) = -1;   /* pleine couleur : a demi transparentes comme les IA du jeu, on ne les voit pas */
    CHAQUE for (int i = 0; i < NB; i++) {
        if (U16(kd + i * 0x178, 0x18)) continue;   /* kart cache : le jeu fait pareil pour ses 8 */
        char *k = (char *)infoB + 0x30 + 0x18 * i; void *pilote = PTR(k, U8(PTR(bCtrl, 0xa0 + 4 * i), 0x5b2) ? 8 : 0x10); /* comme WhichDriver : les duos echangent leur place */
        u32 id = pilote ? U16(pilote, 0) : 0; void *timg = id - 1 < 20 ? PTR(r, 4 * id - 4) : 0;
        if (!timg) continue;
        timg = changer(img, timg, 0); if (!avant) avant = timg;
        getMapPos(r, U32(r, 0x1120), &F32(PTR(rcmB, 0x48 + 4 * i), 0x5c), p);
        drawK2D(img, 1, glisse + p[0] - l * 0.5f, p[1] - h * 0.5f, l, h);
    }
    if (avant) changer(img, avant, 0);
}
