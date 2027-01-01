/* How fast each bot drives: a spread-out field, with a pace that drifts during the race. */
#pragma once
/* At what pace a held kart drives (network.c), as a share of the recorded player's. Depends only on the course, the kart number and the frame counter: online, it is the same computation on both Macs. Test on the Mac: outils/allure_essai.c */
static f32 part(f32 x) { return x - (int)x; }
/* g: kart number, game AI (1 to 7) and added karts (8 and above) mixed. The best is at level + 2 points, the last 12 points behind, the bulk of the field packed in the middle. The golden ratio sequence spreads well whatever the number of karts. The best is one of the 7 AI, not the same from one course to another. */
static f32 paceOf(int g, u32 course, f32 level) { f32 x = 2 * part((g + 20 - (int)(course % 7)) * .618034f + .0214f) - 1; return level + .02f - .06f * (1 + .45f * x + .55f * x * x * x); }
static f32 wave(f32 x) { x = part(x); return x < .5f ? x * (.5f - x) * 16 : (.5f - x) * (1 - x) * 16; }
static f32 waveSum(f32 x) { int b = (x = part(x)) >= .5f; if (b) x -= .5f; x = x * x * (4 - 16 * x / 3); return b ? 1 / 3.0f - x : x; }   /* integral of wave from 0 */
/* Distance covered, in frames of the recorded lap, t frames after the start. The pace breathes by two points at most, over 25 and 60 seconds: it is its integral that is added, never a changed pace multiplied by all the elapsed time (the kart would jump). */
static f32 pathOf(int g, u32 course, f32 level, f32 t) {
    f32 c = paceOf(g, course, level) * (t <= 0 ? 0 : t < 150 ? t * t / 300 : t - 75), a = part(g * .7548777f), b = part(g * .5698403f); if (t <= 150) return c; t -= 150;
    return c + .012f * 1500 * (waveSum(a + t / 1500) - waveSum(a)) + .008f * 3700 * (waveSum(b + t / 3700) - waveSum(b));
}
