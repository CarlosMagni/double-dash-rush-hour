/* Small drawing helpers shared by the screens. (Comments below are in French.) */
/* Dessin 2D commun (standings.c) : textures du jeu teintees, chiffres et lettres de Kart2DCommon, toujours en memoire. */
void J2DFillBox(f32 x, f32 y, f32 l, f32 h, const u32 *couleur); JEU(J2DFillBox, 0x800273cc)
void *texteAscii(void *commun, int c);                 JEU(texteAscii, 0x801de75c) /* Kart2DCommon::getAsciiTexture */
#define gCOMMUN G(0x803d5cb8)                          /* Kart2DCommon : +0x04 chiffres[11], +0x98 tetes des 20 pilotes */
void choisirPinceau(void *image);                      /* J2DPicture qui servira aux dessins suivants */
void tex(void *timg, f32 x, f32 y, f32 l, f32 h, u32 haut, u32 bas);
f32 chiffre(int c, f32 x, f32 y, f32 h, u32 haut, u32 bas);
/* screen.c */
extern int ouverte, nivPage; void ouvrirPage(int n, int niv); int calculerPage(void); void dessinerPage(void *port);
/* digits.c : chiffres en relief, 64 x 112, pour screen.c */
void ouvrirChiffres(void); void fermerChiffres(void); int chiffrePret(int d); void *chiffrePage(int d);
