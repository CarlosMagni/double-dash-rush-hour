/* A lap for the fan courses, which have none in LOOPS: from the route of the game's AI (.bol) and the road (.bco), both in the course file. */
#pragma once
/* Only the bytes of the two files go in: same computation on both Macs, and on the Mac itself (outils/circuits.py), where it is measured against the 16 recorded laps. */
#ifndef TOP
#define TOP 90.0f               /* units per frame on the straights, the kart's turbos included */
#define GRIP 1.2f               /* v * v / radius in the bends */
#define THRUST .8f              /* units per frame, per frame, to get back to speed. Braking: twice that */
#define CANNON 281.0f
#define SMOOTH 6
#define WIDTH .4f               /* share of the road given to the field */
#endif
#define STEPS 4096
typedef struct { f32 p[3], lift, v, bend; u8 kind; } Step;          /* lift: from the route to the road; kind: what the road is made of */
typedef struct { f32 q[512][4]; Step s[STEPS]; f32 tmp[STEPS]; } Work;
static u32 be32(const u8 *b) { return (u32)b[0] << 24 | b[1] << 16 | b[2] << 8 | b[3]; }
static int be16(const u8 *b) { return (s16)(b[0] << 8 | b[1]); }
static f32 bef(const u8 *b) { union { u32 u; f32 f; } x = {be32(b)}; return x.f; }
#define VOID -1e9f
enum { ABYSS = 255 };

/* Height of the highest road under (x, y, z), void and walls excluded. The file cuts the plane into cells, then each crowded cell into four. */
static f32 ground(const u8 *c, f32 x, f32 y, f32 z, u8 *kind) {
    int nx = be16(c + 4), nz = be16(c + 6), first = 0; f32 x0 = (int)be32(c + 8), z0 = (int)be32(c + 12), wx = (int)be32(c + 16), wz = (int)be32(c + 20), best = VOID; const u8 *cell;
    *kind = ABYSS;
    for (;;) {
        if (x < x0 || z < z0 || x >= x0 + nx * wx || z >= z0 + nz * wz) return VOID;
        int i = (int)((x - x0) / wx), j = (int)((z - z0) / wz); if (i >= nx) i = nx - 1;
        if (j >= nz) j = nz - 1;
        cell = c + 0x2c + 8 * (first + i + j * nx); if (!be16(cell + 2)) break;
        first = be16(cell + 2) & 0xffff; x0 += i * wx; z0 += j * wz; wx *= .5f; wz *= .5f; nx = nz = 2;
    }
    const u8 *list = c + be32(c + 0x1c) + 2 * be32(cell + 4);
    for (int i = 0; i < cell[0]; i++) {
        const u8 *g = c + be32(c + 0x20) + 0x24 * (be16(list + 2 * i) & 0xffff), *v[3]; int a = g[0x16];
        if (a == 2 || a == 5 || a == 6 || a == 10 || (a >= 14 && a <= 18)) continue;
        for (int j = 0; j < 3; j++) v[j] = c + be32(c + 0x24) + 12 * be32(g + 4 * j);
        f32 ax = bef(v[0]), az = bef(v[0] + 8), bx = bef(v[1]) - ax, bz = bef(v[1] + 8) - az, cx = bef(v[2]) - ax, cz = bef(v[2] + 8) - az, d = bx * cz - bz * cx, px = x - ax, pz = z - az;
        if (d > -1 && d < 1) continue;                             /* upright */
        f32 s = (px * cz - pz * cx) / d, t = (bx * pz - bz * px) / d; if (s < -.001f || t < -.001f || s + t > 1.001f) continue;
        f32 ay = bef(v[0] + 4), h = ay + s * (bef(v[1] + 4) - ay) + t * (bef(v[2] + 4) - ay);
        if (h <= y && h > best) { best = h; *kind = a; }
    }
    return best;
}

/* Tells the courses apart: the number in the file is that of the course it replaces. */
static u32 printOf(const u8 *b) { const u8 *e = b + be32(b + 0x44); u32 h = be16(b + 0x1a); for (int i = h * 8; i-- > 0; e += 4) h = h * 31 + be32(e); return h; }

/* Worth of a branch at a fork, the lowest wins: its length, and far behind if it is reserved for the items (+0x15 of its first point). */
static f32 branch(const u8 *e, int from, int to) { f32 l = e[32 * from + 0x15] ? 1e7f : 0; for (; from < to; from++) { const u8 *a = e + 32 * from; f32 x = bef(a + 32) - bef(a), y = bef(a + 36) - bef(a + 4), z = bef(a + 40) - bef(a + 8); l += root(x * x + y * y + z * z); } return l; }
/* The points of one lap: groups chained by their links. Two branches that meet again at once: the shortest. Otherwise the first one in the file that is not reserved. */
static int lapOf(const u8 *b, f32 (*q)[4], int max) {
    const u8 *e = b + be32(b + 0x44); int total = be16(b + 0x1a), n = 0, groups = 0, g = 0; u16 first[97]; s16 at[96];
#define LINK(i) be16(e + 32 * (i) + 14)
    if (be32(b) >> 8 != 0x303031 || total < 4) return 0;
    for (int i = 0; i < total && groups < 96; groups++) { at[groups] = -1; first[groups] = i++; while (i < total && LINK(i) < 0) i++; i++; first[groups + 1] = i < total ? i : total; }
    for (;;) {
        if (at[g] >= 0) { int cut = at[g]; n -= cut; for (int i = 0; i < n; i++) for (int j = 0; j < 4; j++) q[i][j] = q[i + cut][j]; break; }   /* back on a known group: what came before it was the way in */
        at[g] = n;
        for (int i = first[g]; i < first[g + 1]; i++) { const u8 *p = e + 32 * i; f32 x = bef(p), y = bef(p + 4), z = bef(p + 8);
            if (n) { f32 *l = q[n - 1], dx = x - l[0], dy = y - l[1], dz = z - l[2]; if (dx * dx + dy * dy + dz * dz < 1e4f) continue; }
            if (n == max) return 0;
            q[n][0] = x; q[n][1] = y; q[n][2] = z; q[n++][3] = bef(p + 16); }
        int link = LINK(first[g + 1] - 1), next = -1; if (link < 0) break;
        for (int i = 0; i < groups; i++) if (LINK(first[i]) == link) { if (next < 0) { next = i; continue; } f32 a = branch(e, first[next], first[next + 1] - 1), b = branch(e, first[i], first[i + 1] - 1); if (LINK(first[next + 1] - 1) == LINK(first[i + 1] - 1) ? b < a : b < 1e7f && a >= 1e7f) next = i; }
        if (next < 0) break;
        g = next;
    }
#undef LINK
    while (n > 1) { f32 dx = q[0][0] - q[n - 1][0], dy = q[0][1] - q[n - 1][1], dz = q[0][2] - q[n - 1][2]; if (dx * dx + dy * dy + dz * dz >= 1e4f) break; n--; }
    return n;
}

/* Moving average over 2r + 1 steps of a closed lap. field: place in Step, in floats. */
static void average(Work *w, int n, int field, int r) {
#define AT(i) ((f32 *)&w->s[((i) + n) % n])[field]
    f32 sum = 0; if (r > n / 3) r = n / 3;
    for (int i = -r; i <= r; i++) sum += AT(i);
    for (int i = 0; i < n; i++) { w->tmp[i] = sum / (2 * r + 1); sum += AT(i + r + 1) - AT(i - r); }
    for (int i = 0; i < n; i++) AT(i) = w->tmp[i];
#undef AT
}

/* out: points spread evenly in time, 7 frames apart if max allows. Returns their number, 0 if there is no lap to draw; lap: its duration in frames. */
static int route(const u8 *bol, const u8 *bco, Work *w, Point *out, int max, int *lap) {
    Step *s = w->s; f32 (*q)[4] = w->q, sum = 0; int m = lapOf(bol, q, 512), n = 0; if (m < 4) return 0;
#define GAPQ(i, j) root((q[j][0] - q[i][0]) * (q[j][0] - q[i][0]) + (q[j][1] - q[i][1]) * (q[j][1] - q[i][1]) + (q[j][2] - q[i][2]) * (q[j][2] - q[i][2]))
    for (int i = 0; i < m; i++) { f32 d = GAPQ(i, (i + 1) % m); if (!(d < 100000)) return 0; sum += d; }
    f32 pace = sum / (STEPS - m - 1); if (pace < 60) pace = 60;
    for (int i = 0; i < m; i++) {                                     /* cubic through the points, timed by their distance: they can be 300 or 6000 apart */
        int a = (i + m - 1) % m, c = (i + 1) % m, d = (i + 2) % m; f32 ha = GAPQ(a, i), h = GAPQ(i, c), hc = GAPQ(c, d); int k = (int)(h / pace) + 1;
        for (int j = 0; j < k; j++, n++) { f32 t = (f32)j / k;
            for (int x = 0; x < 3; x++) { f32 u = (q[i][x] - q[a][x]) / ha, v = (q[c][x] - q[i][x]) / h, z = (q[d][x] - q[c][x]) / hc, ti = (u * h + v * ha) / (ha + h) * h, tc = (v * hc + z * h) / (h + hc) * h, e = q[c][x] - q[i][x];
                s[n].p[x] = q[i][x] + t * (ti + t * (3 * e - 2 * ti - tc + t * (ti + tc - 2 * e))); } }
    }
    average(w, n, 0, SMOOTH); average(w, n, 2, SMOOTH);               /* corners rounded, as a driver does */
    int last = -1, known = 0, cannon = 0;
    for (int i = 0; i < 2 * n; i++) { Step *p = s + i % n;            /* the road under the route; above a jump, the height carries on from one edge to the other */
        f32 y = ground(bco, p->p[0], p->p[1] + 300, p->p[2], &p->kind); int on = y > p->p[1] - 900;
        if (!on) { y = ground(bco, p->p[0], p->p[1] + 1000, p->p[2], &p->kind); if (!(on = y > p->p[1])) p->kind = ABYSS; }   /* few points on a hump: the route goes through the hill */
        if (on) { p->lift = y - p->p[1]; if (last >= 0) { int gap = i - last; f32 from = s[last % n].lift; for (int j = 1; j < gap; j++) s[(last + j) % n].lift = from + (p->lift - from) * j / gap; } last = i; known++; }
        if (p->kind == 9) cannon = 1; else if (on) cannon = 0;
        p->v = cannon && !on ? CANNON : TOP;
    }
    if (known < n / 2) return 0;
    for (int i = 0; i < n; i++) s[i].p[1] += s[i].lift;
    average(w, n, 1, 3);
    for (int i = 0; i < n; i++) { f32 *a = s[(i + n - 8) % n].p, *b = s[i].p, *c = s[(i + 8) % n].p, ux = b[0] - a[0], uz = b[2] - a[2], vx = c[0] - b[0], vz = c[2] - b[2], x = c[0] - a[0], z = c[2] - a[2];
        s[i].bend = 2 * (ux * vz - uz * vx) / (root((ux * ux + uz * uz) * (vx * vx + vz * vz)) * root(x * x + z * z) + 1); }   /* 1 / radius, signed: of the circle through the three points */
    average(w, n, 5, 12);
    for (int i = 0; i < n; i++) { f32 k = s[i].bend < 0 ? -s[i].bend : s[i].bend, v = k > 1e-9f ? root(GRIP / k) : TOP; if (v < 25) v = 25; if (s[i].v == TOP && v < TOP) s[i].v = v; }
#define GAPS(a, b) root((b->p[0] - a->p[0]) * (b->p[0] - a->p[0]) + (b->p[1] - a->p[1]) * (b->p[1] - a->p[1]) + (b->p[2] - a->p[2]) * (b->p[2] - a->p[2]))
    for (int i = 0; i < 2 * n; i++) { Step *a = s + i % n, *b = s + (i + 1) % n; f32 v = root(a->v * a->v + 2 * THRUST * GAPS(a, b)); if (b->v > v && b->v <= TOP) b->v = v; }
    for (int i = 2 * n; i-- > 0;) { Step *a = s + i % n, *b = s + (i + 1) % n; f32 v = root(b->v * b->v + 4 * THRUST * GAPS(a, b)); if (a->v > v && a->v <= TOP) a->v = v; }
    f32 time = 0; for (int i = 0; i < n; i++) time += 2 * GAPS((s + i), (s + (i + 1) % n)) / (s[i].v + s[(i + 1) % n].v);
    if (!(time > 600 && time < 60000)) return 0;
    int count = (int)(time / 7); if (count > max) count = max;
    f32 t = 0, beat = time / count; int k = 0; *lap = (int)(time + .5f);
    for (int i = 0; i < n && k < count; i++) { Step *a = s + i, *b = s + (i + 1) % n; f32 d = 2 * GAPS(a, b) / (a->v + b->v);
        for (; k < count && k * beat < t + d; k++) { f32 u = (k * beat - t) / d, p[3], x = b->p[0] - a->p[0], z = b->p[2] - a->p[2], r = root(x * x + z * z) + .01f, y; u8 kind, side[2];
            for (int j = 0; j < 3; j++) p[j] = a->p[j] + u * (b->p[j] - a->p[j]);
            for (int j = 0; j < 2; j++) {                              /* room on each side: as far as the road goes on, without leaving the inside of the bend */
                f32 g = j ? 100 : -100, far = 0, most = a->bend * (j ? -1 : 1) > 1e-6f ? .6f / (a->bend * (j ? -1 : 1)) : 900; y = p[1];
                for (int l = 1; l <= 10; l++) { f32 h = ground(bco, p[0] + z / r * g * l, y + 60, p[2] - x / r * g * l, &kind); if (h < y - 60 || (kind != a->kind && kind != 1)) break; y = h; far = 100 * l; }
                far = far * WIDTH - 60; if (far > most) far = most; if (far < 0) far = 0;
                side[j] = (u8)(far / 4); }
            for (int j = 0; j < 3; j++) { if (p[j] > 131000 || p[j] < -131000) return 0; (&out[k].x)[j] = (s16)(p[j] / 4); }
            out[k].left = side[0]; out[k].right = side[1]; }
        t += d; }
    if (k < count) { count = k; }
    for (int j = 0; j < 2; j++) for (int pass = 0; pass < 2; pass++) { /* the narrowest of the 7 around, then an average: no kart steps sideways at once */
        for (int i = 0; i < count; i++) { f32 x = pass ? 0 : 255; for (int l = -3; l <= 3; l++) { f32 v = (&out[(i + l + count) % count].left)[j]; if (pass) x += v / 7; else if (v < x) x = v; } w->tmp[i] = x; }
        for (int i = 0; i < count; i++) (&out[i].left)[j] = (u8)w->tmp[i]; }
    return count;
}
