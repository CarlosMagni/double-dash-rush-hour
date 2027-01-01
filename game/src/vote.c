/* Online: the number of karts and the level of the bots, carried by a spare part of the vote. */
/* Number of karts and difficulty online: they travel in the "swapped" byte of the vote (protocol 34 unchanged; the server gives the first human's code back to everyone).
   Byte = touche<<7 | code<<1 | original swapped. code: 16 + 9 * level + (number - 8) / 2, even number from 8 to 24, level from 0 to 3.
   Any other code = no up-to-date mod on the other side: 0 for the original game, a bot or a vote filled by the server, 4 to 15 for our old versions. */
#include "core.h"
#ifdef DDD
static u8 received[8] __attribute__((aligned(4))); u8 countTouched; int onlineCount = 8, onlineLevel = 2;
#endif

/* Beyond 24, the online game saturates (screen.c). ORIGINAL does not exist online: level 2. */
int encode(int n, int level) { n = n < 8 ? 8 : n > 24 ? 24 : n; return 16 + 9 * (level < 0 ? 2 : level) + (n - 8) / 2; }
/* Same computation on both Macs, on the same message. bot[i]: kart held by the server. The first human decides; 0 if a human has no valid code: nobody gets an added kart. */
int agree(const u8 *o, const u8 *bot, int karts) {
    int c = 0;
    for (int i = 0; i < karts; i++) {
        int v = o[i] >> 1 & 63;
        if (bot[i]) continue;
        if (v < 16 || v > 51) return 0;
        if (!c) c = v;
    }
    return c;
}
#ifdef DDD
u8 readSwap(void *);        GAME(readSwap, 0x802f6df4)   /* ClientStatePoll::getSwapped */
void setSwap(void *, u8); GAME(setSwap, 0x802f6ce0)  /* ClientStatePoll::setSwapped */
#define NAME(k) ((u8 *)0x8080fc93 + 16 * (k))                  /* OnlineInfo::m_karts[k].players[0].name */
static int isBot(int k) { u8 *n = NAME(k); return n[0] == 'B' && n[1] == 'O' && n[2] >= '1' && n[2] <= '7'; }
int wish; /* last known code: chosen here, or returned by the server; 0: none. The choice screen writes it and sets countTouched = 1 */
int roomBots(void) { int n = 0; for (int k = 0; k < 8; k++) n += isBot(k); return n; } /* bots: it is our server */
int iChoose(void) { int k = 0; while (k < 7 && isBot(k)) k++; return NAME(k)[-3]; } /* a single player chooses for the room: the first human. Is his kart here? (Kart::local) */
int wantedCode(void) { return wish ? wish : iChoose() ? encode(kartCount, levelOf) : encode(8, 2); } /* the offline setting serves as a starting point, without counting as a choice */
//@ddd 0x802f7858 sendVote
u8 sendVote(void *state) { /* without a bot in the room, it is not our server: we send the original byte */
    return roomBots() ? readSwap(state) | wantedCode() << 1 | (iChoose() ? countTouched << 7 : 0) : readSwap(state);
}
//@ddd 0x802f756c receiveVote
void receiveVote(void *state, u8 o) {
    u32 i = U32(state, 0xac), k = U8(state, 0xb4 + ((U32(state, 0xbc) + i) & 7)) & 7, total = U8(state, 0xc4);
    if (i == 0) clear(received, 8);
    received[k] = o; setSwap(state, o & 1);
    if (i + 1 == total) {
        u8 bot[8]; for (int j = 0; j < 8; j++) bot[j] = isBot(j);
        int c = agree(received, bot, total), n = c ? COUNT(c) : 8, v = c ? LEVEL(c) : onlineLevel;
        if (n != onlineCount || v != onlineLevel) OSReport("[12] en ligne : %d karts, niveau %d\n", n, v); /* the message comes back 60 times per second */
        onlineCount = n; onlineLevel = v; if (c) wish = c; countTouched = 0; /* the votes are frozen: both Macs start again from the same code */
    }
}
#endif
