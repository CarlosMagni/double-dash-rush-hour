/* Starting grid, memory and speed measurements. */
/* Adjustable number of karts: starting grid of the added karts, and speed log. */
#include "core.h"

u32 tb(void) { u32 t; __asm__ volatile("mftb %0" : "=r"(t)); return t; }

/* Grid: VOIES karts per row, behind the game's 8 (which occupy +250 to -1350 along the track, +/-600 across).
   The rows go back up the track following the course's center line (the AI one), bends included. */
#define LANES 5
#define GAP 280.0f
void *getFirstCLPoint(void *race, int group); GAME(getFirstCLPoint, 0x80178eb4) /* CLPoint: +4 data (x, y, z, .., scale +0x10), +8 previous[4] */
f32 root(f32 x) { double r; if (x <= 0) return 0; __asm__("frsqrte %0, %1" : "=f"(r) : "f"((double)x)); for (int i = 0; i < 3; i++) r = r * (1.5 - 0.5 * x * r * r); return (f32)(x * r); }
void placeOnGrid(void *rcm, f32 *pos, f32 *dir, int n) {
    f32 c = getStartPoint(rcm, pos, dir, 0) & 0xff ? 600.0f : -600.0f; int k = pq->first + n, i;
    f32 f[3] = { pos[0] - dir[0] * 250.0f + dir[2] * c, pos[1], pos[2] - dir[2] * 250.0f - dir[0] * c }; /* middle of the track at the start point */
    onGrid(k, pos); f32 d = 1650.0f + (k / LANES) * GAP, l = 0, x = 0, z = 0, m = 1e18f, *b;
    if (placeOnLap(f, pos, dir, d, (k % LANES - (LANES - 1) / 2) * GAP)) { onGrid(k, pos); return; }
    char *p = getFirstCLPoint(PTR(rcm, 0x44), 0), *q = 0;
    for (i = 0; i < 300 && p; i++, p = PTR(p, 8)) { /* closest center point behind the start */
        b = PTR(p, 4); x = b[0] - f[0]; z = b[2] - f[2];
        if (x * dir[0] + z * dir[2] < -100.0f && x * x + z * z < m) { m = x * x + z * z; q = p; }
    }
    for (i = 0; i < 60 && q; i++) {
        b = PTR(q, 4); x = f[0] - b[0]; z = f[2] - b[2]; l = root(x * x + z * z);
        if (d <= l) break;
        d -= l; f[0] = b[0]; f[1] = b[1]; f[2] = b[2]; q = PTR(q, 8);
    }
    if (!q || l <= 0) return;
    x /= l; z /= l; f32 t = (k % LANES - (LANES - 1) / 2) * GAP;
    pos[0] = f[0] - x * d + z * t; pos[1] = f[1] + (b[1] - f[1]) * d / l + 60.0f; pos[2] = f[2] - z * d - x * t;
    dir[0] = x; dir[1] = 0; dir[2] = z; onGrid(k, pos);
    if (n == 0) OSReport("[12] grille kart %d : %d %d %d echelle %d\n", 9 + k, (int)pos[0], (int)pos[1], (int)pos[2], (int)b[4]);
}

/* Every 120 frames: frames per EMULATED second (tells whether the emulated CPU keeps up, whatever the host's speed), time spent in the packs, progress. */
void report(void) {
    static u32 image, before; static f32 seen[MAX_PACKS * 8][3];
    if (image++ % 120) return;
    u32 t = tb(), d = t - before, b = timeB; before = t; timeB = 0;
    int moves = 0, outside = 0, i = 0; f32 mn = 1e9f, mx = -1e9f, low = 1e9f;
    EACH_PACK for (int j = 0; j < NB; j++, i++) {
        f32 *p = &F32(PTR(rcmB, 0x48 + 4 * j), 0x5c), a = p[-2], dx = p[0] - seen[i][0], dz = p[2] - seen[i][2];
        if (dx * dx + dz * dz > 1e4f) moves++;
        if (p[1] < seen[i][1] - 3000.0f) outside++; /* fall */
        for (int k = 0; k < 3; k++) seen[i][k] = p[k];
        if (a < mn) mn = a;
        if (a > mx) mx = a;
        if (p[1] < low) low = p[1];
    }
    OSReport("[12] image %d karts %d img/s*10 %d paquets us/img %d bougent %d/%d avance %d a %d chutes %d ybas %d joueur %d\n", image, createdCount, (int)(48600000000.0f / (f32)d),
        (int)((f32)b / (40.5f * 120.0f)), moves, createdCount - 8, (int)(mn * 1000), (int)(mx * 1000), outside, (int)low, (int)(F32(PTR(rcmA, 0x48), 0x54) * 1000));
}

/* The disc's file table is loaded just below 0x83000000, right in the enlarged arena: we move it to the top of the 64 MB before opening the arena. */
void OSSetArenaHi(void *); GAME(OSSetArenaHi, 0x800e6d84)
//@gc bl 0x800e5cc8 openArena
void openArena(void *high) {
    void *fst = G(0x80000038), *la = (void *)0x83f00000;
    if (fst < la) { copy(la, fst, (U32(0x8000003c, 0) + 3) & ~3u); G(0x80000038) = la; }
    OSSetArenaHi(high);
}
