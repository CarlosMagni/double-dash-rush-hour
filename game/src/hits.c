/* Online: tells the server which bot the player has just hit. (Comments below are in French.) */
/* En ligne : dit au serveur quel bot un kart LOCAL vient de toucher. Le protocole de DDD a deja les champs (hit_counter, hit_kind, hit_kart), laisses a 0.
   Seul le Mac dont le kart a lance l'objet, ou percute, le signale : jamais deux fois le meme coup. */
#include "core.h"
#ifdef DDD
#define CLIENT_COURSE G(0x8080fd50)                    /* RaceClient::s_instance */
#define KART_LIGNE(i) ((u8 *)0x8080fbf8 + 0x98 + 16 * (i))  /* OnlineInfo::m_karts : +0 local, +3 nom */
#define NUMERO(corps) U8(corps, 0x5b3)
/* Genre envoye : les 4 bits du bas disent l'accident (KartBody +0x584 : 1 tete-a-queue, 4 culbute, 5 tonneau, 6 explosion, 7 demi-tour), ceux du haut l'objet. */
enum { CULBUTE = 4, BOUSCULADE = 15, CHAMPIGNON = 5, ETOILE = 6 };

static struct { u8 genre, kart; } coups[16];
static u16 notes, montres;                             /* coups notes par le jeu, puis montres au serveur un par un */
static u8 tenu;

int bot(u32 i) { u8 *k = KART_LIGNE(i); return i < 8 && !k[0] && k[3] == 'B' && k[4] == 'O' && k[5] >= '1' && k[5] <= '7'; }
static void coup(u32 lanceur, u32 kart, int genre) {
    if (!EN_LIGNE || !CLIENT_COURSE || lanceur >= 8 || !KART_LIGNE(lanceur)[0] || !bot(kart)) return;
    coups[notes & 15].genre = genre; coups[notes & 15].kart = kart; notes++;
    OSReport("[12] coup %d : kart %d touche bot %d, genre %x, image %d\n", notes, lanceur, kart, genre, U32(gRCM, 0x24) + 360);
}

/* KartGame::ItemWatchMan : le jeu l'appelle une fois par kart mis en accident par un objet (items.c). */
void coupObjet(void *jeu, void *o) { if (o) { void *corps = PTR(jeu, 0); coup(U32(o, 0x120), NUMERO(corps), (U32(o, 0x7c) & 15) << 4 | (U32(corps, 0x584) & 15)); } }

/* KartBody::RigidReflectionPower : deux karts se touchent, a chaque image de contact. */
int forceChoc(void *, void *a, void *b, f32 *, f32 *);  JEU(forceChoc, 0x8029991c)
static u32 repos[8];
static void percute(void *a, void *b) {
    if (!a || !b || NUMERO(b) >= 8) return;
    u32 i = NUMERO(b), t = U32(gRCM, 0x24), s = U32(a, 0x574); f32 *u = &F32(a, 0x260), *v = &F32(b, 0x260), x = u[0] - v[0], z = u[2] - v[2];
    if (t - repos[i] < 45 && t >= repos[i]) return;
    int genre = s & 0x40000 ? ETOILE << 4 | CULBUTE : s & 0x4000 ? CHAMPIGNON << 4 | CULBUTE : BOUSCULADE;
    if (genre == BOUSCULADE && x * x + z * z < 25.f * 25.f) return;   /* simple frottement */
    if (KART_LIGNE(NUMERO(a) & 7)[0] && bot(i)) { repos[i] = t; coup(NUMERO(a), i, genre); }
}
//@enligne bl 0x80299e8c heurt
int heurt(void *moi, void *a, void *b, f32 *x, f32 *y) {
    if (!dansB && a && b) {                            /* dansB : un kart en plus est dans la paire, et croiser() (core.c) l'a renumerotee 0 et 1. Ce ne sont pas les karts 0 et 1 du serveur */
        if (EN_LIGNE && CLIENT_COURSE) { percute(a, b); percute(b, a); } else heurtA(NUMERO(a), NUMERO(b));   /* network.c */
    }
    return forceChoc(moi, a, b, x, y);
}

/* Essai seulement (-DESSAI_COUPS=genre d'objet, 99 pour les chocs de karts) : toutes les 200 images, le kart 0 se retrouve derriere un bot (devant pour une banane), objet en main.
   Le lancer reste celui du jeu : l'essai appuie sur X. */
#ifdef ESSAI_COUPS
u8 donner(void *mgr, u32 genre, u32 kart, u32 perso, int, int); JEU(donner, 0x802090f0)
#define VIRTUEL(o, n) PTR(PTR(o, 0), n)
void *naitre(void *mgr, u32 genre, f32 *p, f32 *v);    JEU(naitre, 0x8020926c)
void calmer(void *objet);                              JEU(calmer, 0x80215e78)
static void tirer(void *mgr, char *moi) {              /* carapace lachee par le kart 0 : comme lancer() d'items.c, initRelease du jeu fait la vitesse */
    f32 v[3] = {0, 0, 0}, p[3]; for (int j = 0; j < 3; j++) p[j] = F32(moi, 0x23c + 4 * j) + F32(moi, 0x118 + 16 * j) * 120 + (j == 1) * 30;
    char *o = naitre(mgr, ESSAI_COUPS, p, v); if (!o) return;
    U32(o, 0x118) = 2; U32(o, 0x11c) = 0; copier(o + 0x144, (void *)0x8035fdb0, 12); calmer(o);
    U32(o, 0x120) = 0; U8(o, 0x124) = 0; ((void (*)(void *))VIRTUEL(o, 0x58))(o); U32(o, 0x138) = ~1u;
    OSReport("[12] essai : carapace du kart 0, image %d\n", U32(gRCM, 0x24) + 360);
}
static void essaiCoups(void *mgr) {
    static u32 vu; u32 t = U32(gRCM, 0x24);
    if (!EN_LIGNE || !CLIENT_COURSE || t == vu || t < 700) return;
    vu = t; char *moi = PTR(gCTRL, 0xa0);
    static void *main_; void *m = PTR(mgr, 0x2cc) ? PTR(mgr, 0x2cc) : PTR(mgr, 0x2d0);
    if (main_ && !m) OSReport("[12] essai : objet lance au bouton, image %d\n", t + 360);
    if (ESSAI_COUPS != 99 && !m) donner(mgr, ESSAI_COUPS, 0, U8(moi, 0x5b2) ^ 1, 0, 0);
    main_ = PTR(mgr, 0x2cc) ? PTR(mgr, 0x2cc) : PTR(mgr, 0x2d0);
    if (t % 200 == 25 && ESSAI_COUPS != 99 && ESSAI_COUPS != 3 && t / 200 % 2) tirer(mgr, moi);   /* une fois sur deux sans le bouton */
    char *lui = PTR(gCTRL, 0xa4 + 4 * (t / 200 % 6)); f32 *v = &F32(lui, 0x260), l = 232, d = ESSAI_COUPS == 99 ? -330 : ESSAI_COUPS == 3 ? 700 : -500; f32 p[3];
    if (U32(lui, 0x584) || v[0] * v[0] + v[2] * v[2] < 150.f * 150.f) return;
    copier(moi + 0x110, lui + 0x110, 0x60);            /* memes matrices : meme cap */
    for (int j = 0; j < 3; j++) { p[j] = F32(lui, 0x23c + 4 * j) + d * v[j] / l * (j != 1) + (j == 1) * 30; F32(moi, 0x23c + 4 * j) = p[j]; F32(moi, 0x260 + 4 * j) = v[j] * (ESSAI_COUPS == 99 ? 1.5f : 1); for (int m = 0; m < 2; m++) F32(moi, 0x11c + 0x30 * m + 0x10 * j) = p[j]; }
    if (t % 200 == 0) OSReport("[12] essai : place a %d du kart %d, image %d\n", (int)d, NUMERO(lui), t + 360);
}
#else
#define essaiCoups(mgr) ((void)0)
#endif

/* Session::write chiffre le message : les champs du dernier kart local sont a 36 octets de la fin. */
void chiffrer(void *session, u8 *m, u32 taille, u8 *mac, u8 *nonce); JEU(chiffrer, 0x802f2620)
//@ddd 0x80302294 envoi
void envoi(void *session, u8 *m, u32 taille, u8 *mac, u8 *nonce) {
    int local = 0; for (int i = 0; i < 8; i++) local |= KART_LIGNE(i)[0];
    if (m[0] == 7 && local && taille > 61) {           /* ClientState::Race ; un spectateur n'a pas de kart dans son message */
        if (montres != notes && (tenu >= 6 || !montres)) { montres++; tenu = 0; }   /* chaque coup reste 6 messages : un paquet perdu ne l'efface pas */
        essaiCoups(gOBJETS);
        if (tenu < 255) tenu++;
        u8 *c = m + taille - 36; c[2] = 0xff;             /* rien encore : le serveur sait que cette greffe est la */
        if (montres) { c[0] = montres >> 8; c[1] = montres; c[2] = coups[(montres - 1) & 15].genre; c[3] = coups[(montres - 1) & 15].kart; }
    }
    chiffrer(session, m, taille, mac, nonce);
}

#endif
