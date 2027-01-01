/* Shared definitions: packs of karts, addresses of the game, directives for the build. (Comments below are in French.) */
#pragma once
/* 12 karts : un second paquet de 4 karts IA, joue en echangeant les pointeurs globaux du jeu (GM4P01). */
#define JEU(nom, adr)
typedef unsigned int u32; typedef unsigned short u16; typedef short s16; typedef unsigned char u8; typedef float f32;
#define U32(p, o) (*(u32 *)((char *)(p) + (o)))
#define S16(p, o) (*(s16 *)((char *)(p) + (o)))
#define U16(p, o) (*(u16 *)((char *)(p) + (o)))
#define U8(p, o) (*(u8 *)((char *)(p) + (o)))
#define F32(p, o) (*(f32 *)((char *)(p) + (o)))
#define PTR(p, o) (*(void **)((char *)(p) + (o)))
#define G(adr) (*(void **)(adr))
/* Nombre de karts : total voulu (joueur + 7 IA du jeu compris) et karts par paquet (1 a 8). Reglables par construire.py --karts N --paquet M. */
#ifndef KARTS
#define KARTS 8
#endif
#ifndef PAR_PAQUET
#define PAR_PAQUET 8
#endif
#define MAX_PAQUETS 24
typedef struct { u32 rcm[0x40], info[0xa8], drawer[0x19], rival[0x164 / 4], decor[0x350 / 4], objets[0x220 / 4], attente[8]; void *ctrl, *feel; char *kd; int n, premier; } Paquet; /* decor, objets : chocs du decor et des objets sur ce paquet (items.c), relus par le jeu via les leurres */
#ifdef DDD
#define paquets ((Paquet *)0x91800000)   /* haut de MEM2 rendu par DDD (ddd.c), le tas des karts suit */
#else
extern Paquet paquets[MAX_PAQUETS];
#endif
extern Paquet *pq; extern int nPaquets, nbKarts, nbCrees; /* nbKarts : total voulu, a ecrire avant la course */
extern int niveau;                 /* menu.c : difficulte hors ligne, 0 a 3 (network.c), -1 : l'IA du jeu */
/* pq : paquet courant ; les anciens noms du paquet B designent maintenant ses champs. */
#define NB (pq->n)
#define rcmB (pq->rcm)
#define infoB (pq->info)
#define drawerB (pq->drawer)
#define rival (pq->rival)
#define bCtrl (pq->ctrl)
#define bFeel (pq->feel)
#define kd (pq->kd)
#define CHAQUE for (pq = paquets; pq < paquets + nPaquets || (pq = paquets, 0); pq++) /* pas de break ni de return dedans */
/* Memoire (essai hors ligne, Dolphin regle sur 64 Mo) : fin de l'arene a 0x83e00000, tas de course de 6 a 44 Mo (320 Ko par kart). */
//@gc mot 0x800e5cb0 0x3c6083e0
//@gc mot 0x801cce3c 0x3c8002c0
/* __OSInitMemoryProtection limite les BAT a 48 Mo (rien au-dela de 0x83000000) : on saute ce reglage, la carte de 256 Mo du chargeur reste. */
//@gc mot 0x800e9610 0x48000010

void OSReport(const char *, ...);                      JEU(OSReport, 0x800e803c)
void *nouveau(u32);                                    JEU(nouveau, 0x800155a8)
u32 placeLibre(void *tas);                             JEU(placeLibre, 0x80014d3c)
void DynamicsInit(void *ctrl, int);                    JEU(DynamicsInit, 0x8029f63c)
void DynamicsReset(void *ctrl);                        JEU(DynamicsReset, 0x8029fb60)
void DynamicsStage1(void *ctrl);                       JEU(DynamicsStage1, 0x8029fd1c)
void DynamicsStage2(void *ctrl);                       JEU(DynamicsStage2, 0x802a01b4)
void DoLod(void *ctrl);                                JEU(DoLod, 0x802b0e04)
void *makeKartCtrl(void);                              JEU(makeKartCtrl, 0x8029f614)
void createLight(void *rcm);                           JEU(createLight, 0x801878c4)
void createKartModel(void *rcm);                       JEU(createKartModel, 0x80187614)
void checkKart(void *rcm);                             JEU(checkKart, 0x80188198)
void checkRank(void *rcm);                             JEU(checkRank, 0x80188344)
void RivalReset(void);                                 JEU(RivalReset, 0x80235b20)
void doItemCtrl(void *);                               JEU(doItemCtrl, 0x802419d0)
int getStartPoint(void *rcm, f32 *pos, f32 *dir, int);JEU(getStartPoint, 0x8018913c)
void *ctKartDrawer(void *);                            JEU(ctKartDrawer, 0x8018ebc4)
void creerDrawer(void *, int, int, int, int);          JEU(creerDrawer, 0x8018ee98)
void resetDrawer(void *);                              JEU(resetDrawer, 0x8018edf4)
void updateDrawer(void *);                             JEU(updateDrawer, 0x8018fad0)
void drawKart(void *, u32 vue, u32 passe);             JEU(drawKart, 0x8018f744)
void drawDriver(void *, u32 vue, u32 passe);           JEU(drawDriver, 0x8018f918)
void reinitGX(void *);                                 JEU(reinitGX, 0x8004e3c8)
void *ctChecker(void *, int, void *info, int, int);    JEU(ctChecker, 0x80184598)
void resetChecker(void *);                             JEU(resetChecker, 0x80184744)
void *ctLoader(void *, int, void *info, int, int, int);JEU(ctLoader, 0x80182e1c)
void resetLoader(void *);                              JEU(resetLoader, 0x80183048)
void PSMTXIdentity(void *);                            JEU(PSMTXIdentity, 0x800a9714)

#define gRCM  G(0x803d5628)
#define gCTRL G(0x803d63c8)
#define gFEEL G(0x803d5b00)
#define gPILOTES G(0x803d5af0)
#define gOBJETS G(0x803d5d80)
#define gDECOR G(0x803d5d00)

/* Etat partage par les fichiers de la greffe. */
extern u8 page;                    /* classement de fin de course (standings.c) */
extern u8 dansB, actif;            /* dansB : les pointeurs du jeu designent le paquet B */
extern void *rcmA;                 /* RaceMgr de A */
extern u32 tempsB;                 /* cumul de temps CPU emule passe dans les paquets B, en tics de 40,5 MHz */
u32 tb(void); void grille(void *rcm, f32 *pos, f32 *dir, int n); void releve(void);
/* Le tirage des objets n'a que 8 lignes : place (1 a n) ramenee sur 8, 0 pour le premier. A mi-chemin entre la place brute et la place ramenee : ramenee tout court, un 5e sur 24 n'aurait presque plus de champignons. Bornee : avant le premier classement d'une course, la place est encore celle de la course d'avant. */
static inline int ligneObjets(int place, int n) { int p = place - 1, brut = p > 7 ? 7 : p, l = (brut * n + 8 * p + n) / (2 * n); return l < 0 ? 0 : l > 7 ? 7 : l; }
void preparerChiffres(void);       /* digits.c */
void debuterPersos(void *info); void persoSuivant(void *k);   /* cast.c : duo et kart des karts en plus */
void chargerCous(void *mgr);                           JEU(chargerCous, 0x8023a40c)   /* CharIKParamMgr : reglages du cou (.ikp), pris dans MRAM.arc pour les seuls personnages de gRCM */
void entrer(void);                 /* bascule sur B (jamais imbrique) */
void sortir(void);
int ici(void);                     /* vrai si le paquet B existe et qu'on est cote A */
f32 racine(f32); void zero(void *, u32); void copier(void *, const void *, u32);
#define NOMBRE(c) (8 + ((c) - 16) % 9 * 2)           /* code du vote en ligne (vote.c) : nombre de karts et niveau */
#define NIVEAU(c) (((c) - 16) / 9)
int coder(int n, int niv);
#ifdef DDD                         /* tas de B en MEM2, ddd.c */
#define EN_LIGNE (U8(0x803bad54, 0x2a) & 0x80)   /* SequenceInfo::m_isOnline */
#define BOUCLES ((void *)0x91811020)                 /* trajectoires, entre les paquets et le tas (ddd.c) ; copiees la au demarrage, somme de controle au mot d'avant */
extern int voeu; extern u8 nbTouche; int salleBots(void); int jeChoisis(void); int codeVoulu(void);   /* vote.c : code voulu en ligne */
extern int suivi, nbEnLigne, nivEnLigne; extern u8 enLigne;     /* suivi : karts en plus (et IA du jeu hors ligne) tenus par network.c ; enLigne : EN_LIGNE vu de A, a la creation */
int iaTenue(int i); int suivrePret(int niveau); void suivre(void); void surGrille(int k, f32 *pos); void choque(int k); void heurtA(u32 a, u32 b); void bornerA(void); void releveSuivi(void); int boucleValide(void);
void coupObjet(void *jeu, void *objet); int bot(u32 i);   /* hits.c ; bot : ce kart est-il un bot du serveur ? */
void tasPourB(void *rcm); void rendreTas(void *rcm); void tasFini(void); void reseauCache(void); void reseauRendu(void);
void garage(int ouvrir);           /* cast.c */
#else
#define garage(o) ((void)0)
#define EN_LIGNE 0
#define coupObjet(jeu, o) ((void)0)
#define suivi 0
#define iaTenue(i) 0
#define enLigne 0
#define nbEnLigne 8
#define suivrePret(niveau) 0
#define suivre() ((void)0)
#define surGrille(k, p) ((void)0)
#define choque(k) ((void)0)
#define bornerA() ((void)0)
#define releveSuivi() ((void)0)
#define tasPourB(rcm) ((void)0)
#define rendreTas(rcm) ((void)0)
#define tasFini() ((void)0)
#define reseauCache() ((void)0)
#define reseauRendu() ((void)0)
#endif
