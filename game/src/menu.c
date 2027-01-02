/* Where the "how many karts" screen opens, offline and online. */
/* Hooks up the "how many karts?" screen (screen.c): before the cup in Grand Prix, before the course online. */
#include "core.h"
#include "draw.h"

void stateChoice(void *scene);                           GAME(stateChoice, 0x80169bd8)      /* screen in place, waiting for a button */
void drawScreen2D(void *, f32 x, f32 y, void *port);  GAME(drawScreen2D, 0x80030f4c)  /* J2DScreen::draw */
void goBack(void *scene);                                GAME(goBack, 0x8016a1d8)           /* +0x350: next scene, 1 the menu, 4 the packs */
#ifndef TEST_LEVEL                                                           /* test: starting level, to avoid going there with the stick */
#define TEST_LEVEL -1
#endif
int levelOf = TEST_LEVEL;                                                     /* offline difficulty, 0 to 3; -1: ORIGINAL, the game's AI */
#define GRAND_PRIX(scene) (U32(scene, 0x334) == 1) /* choice of a cup; 2 = choice of a course (time trial, VS), where the mod is of no use */

//@bl 0x80169360 choose
void choose(void *scene) {
    if (GRAND_PRIX(scene) && opened < 2) {
        if (!opened) openScreen(kartCount, levelOf);
        kartCount = updateScreen(); levelOf = screenLevel;
#ifdef DDD
        /* Fan courses: the cup screen closes as if going back, but towards the packs of DDD. VS with the 8 karts of the Grand Prix, set up by the menu: the game's 7 AI drive too, and the race ends on "another course?". */
        if (fanCourses) { fanCourses = 0; U32(0x803bb27c, 8) = 3; goBack(scene); U32(scene, 0x350) = 4; return; }
#endif
        if (!(U32(((char **)0x8035c638)[0], 0x1c) & 0x200)) return; /* B: the cup screen does its usual back */
    }
    stateChoice(scene);
}

//@bl 0x801692fc hookChoice
__asm__(".globl hookChoice\nhookChoice: mr 5, 28\n b drawChoice\n");
void drawChoice(void *screen, f32 x, f32 y, void *port, void *scene) {
    drawScreen2D(screen, x, y, port);
    if (!GRAND_PRIX(scene)) return;
    if (!U32(scene, 0x338)) opened = 0; /* 0: the screen is arriving, going forward as well as back */
    if (opened == 1) drawScreen(port);
}

#ifdef DDD
/* Online: the first human's choice leaves with his vote (vote.c), and the server makes it identical for everyone. Only he sees the screen: the others go straight to the course, controllers untouched. */
u32 readServer(void *client, void *info);             GAME(readServer, 0x8034c6ac)    /* CubeClient::read */
void drawTimer(void *timer, void *port);     GAME(drawTimer, 0x80310fe8) /* OnlineTimer::draw */
static u32 lastOne; static int waiting;
//@ddd 0x8032015c chooseOnline
u32 chooseOnline(void *client, void *info) {
    u32 r = readServer(client, info), t = tb(); int c;
    if (t - lastOne > 60750000 / 2) { opened = 0; waiting = 0; }           /* more than half a second without passing here: we have just arrived */
    lastOne = t;
    if (!roomBots() || !iChoose() || opened > 1) return r;
    wish = wantedCode();
    if (!opened) openScreen(COUNT(wish), LEVEL(wish));
    c = encode(updateScreen(), screenLevel); if (++waiting > 600) { opened = 2; closeDigits(); }   /* 10 seconds without changing anything: the vote has its own timer */
    if (c != wish) { wish = c; countTouched = 1; waiting = 0; }
    for (int i = 0; i < 4; i++) { char *p = ((char **)0x8035c638)[i]; U32(p, 0x1c) = U32(p, 0x30) = 0; } /* nothing for the hidden screen */
    return r;
}
//@ddd 0x803200f8 drawOnline
void drawOnline(void *timer, void *port) { if (opened == 1 && roomBots()) drawScreen(port); drawTimer(timer, port); }
#endif
