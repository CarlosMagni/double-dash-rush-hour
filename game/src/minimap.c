/* Heads of the added karts on the minimap. */
/* Minimap: the heads of the added karts, drawn just before those of the game's 8 (which therefore go on top, the player last). */
#include "core.h"

void drawK2D(void *img, int solid, f32 x, f32 y, f32 l, f32 h);              GAME(drawK2D, 0x8012c7bc)
void getMapPos(void *race2d, int direction, const f32 *pos, f32 *onMap);       GAME(getMapPos, 0x8014e640)
#define gRACE2D G(0x803d5580)

/* Online, only real players keep their name above the kart and their number on the map: not the server bots, like the added karts.
   The game raises the opacity of the names by 8 per frame when the kart is in view: reset to 0 on each frame, it stays invisible. */
static void hideTags(char *r) {
#ifdef DDD
    if (ONLINE) for (int i = 0; i < 8; i++) if (bot(i)) {
        U8(PTR(r, 0x1150 + 4 * i), 0xb2) = 0;                                    /* Race2D::m_playerPictures */
        for (int e = 0; e < 4; e++) U8(PTR(r, 0x238 + 32 * e + 4 * i), 0xb2) = 0; /* Race2D::m_playerMarkPictures, whose opacity the letters of the name copy */
    }
#endif
}

typedef void *(*ChangeTexture)(void *img, void *timg, int);                 /* restores the previous texture */

/* Replaced call: drawing of the start line on the map, in drawCourse. glisse: offset of the map as it enters, still in f5 at this point. */
//@bl 0x80148ef4 mapHeads
void mapHeads(void *row, int solid, f32 x, f32 y, f32 l, f32 h, f32 slide) {
    drawK2D(row, solid, x, y, l, h); hideTags(gRACE2D); if (!packsReady()) return;
    void *r = gRACE2D, *img = PTR(r, 0x1130 + 4 * 7), *before = 0; f32 p[2];  /* we borrow the picture of kart 7 (AI): the game restores its tint and rotation right after, we restore its texture */
    ChangeTexture change = (ChangeTexture)PTR(PTR(img, 0), 0x110);
    f32 e = createdCount <= 16 ? 1.0f : createdCount < 64 ? 0.75f : 0.55f;
    l = (F32(img, 0x28) - F32(img, 0x20)) * e; h = (F32(img, 0x2c) - F32(img, 0x24)) * e;
    F32(img, 0xc0) = 0; for (int i = 0; i < 4; i++) U32(img, 0x150 + 4 * i) = -1;   /* full color: half transparent like the game's AI, they cannot be seen */
    EACH_PACK for (int i = 0; i < NB; i++) {
        if (U16(kd + i * 0x178, 0x18)) continue;   /* hidden kart: the game does the same for its 8 */
        char *k = (char *)infoB + 0x30 + 0x18 * i; void *driver = PTR(k, U8(PTR(bCtrl, 0xa0 + 4 * i), 0x5b2) ? 8 : 0x10); /* like WhichDriver: the pairs swap places */
        u32 id = driver ? U16(driver, 0) : 0; void *timg = id - 1 < 20 ? PTR(r, 4 * id - 4) : 0;
        if (!timg) continue;
        timg = change(img, timg, 0); if (!before) before = timg;
        getMapPos(r, U32(r, 0x1120), &F32(PTR(rcmB, 0x48 + 4 * i), 0x5c), p);
        drawK2D(img, 1, slide + p[0] - l * 0.5f, p[1] - h * 0.5f, l, h);
    }
    if (before) change(img, before, 0);
}
