/* Small drawing helpers shared by the screens. */
/* Common 2D drawing (standings.c): tinted game textures, digits and letters of Kart2DCommon, always in memory. */
void J2DFillBox(f32 x, f32 y, f32 l, f32 h, const u32 *color); GAME(J2DFillBox, 0x800273cc)
void *asciiTexture(void *common, int c);                 GAME(asciiTexture, 0x801de75c) /* Kart2DCommon::getAsciiTexture */
#define gCOMMON G(0x803d5cb8)                          /* Kart2DCommon: +0x04 digits[11], +0x98 heads of the 20 drivers */
void selectBrush(void *image);                      /* J2DPicture that will be used for the next drawings */
void tex(void *timg, f32 x, f32 y, f32 l, f32 h, u32 high, u32 low);
f32 digit(int c, f32 x, f32 y, f32 h, u32 high, u32 low);
/* screen.c */
extern int opened, screenLevel, fanCourses; void openScreen(int n, int level); int updateScreen(void); void drawScreen(void *port);
/* digits.c: relief digits, 64 x 112, for screen.c */
void openDigits(void); void closeDigits(void); int digitReady(int d); void *screenDigit(int d);
