/* Genererad av tools/data.mjs ur Thohig/tornet f58dc9c. Ändra inte för hand. */
#ifndef DATA_H
#define DATA_H

/* konstanter (config.js) */
#define K_CAP 8.0
#define K_VMAX 2.6
#define K_ACC 1.9
#define K_DOOR_T 0.55
#define K_DWELL 1.3
#define K_WALK 150.0
#define K_STOP_COST 3.768421052631579
#define K_BALANCE 0.45
#define K_FLOOR_M 3.5
#define K_MAXP 240.0
#define K_RATED_KG 800.0
#define K_FULL_LOAD 0.8
#define K_START_H 6.0
#define K_END_H 30.0
#define K_REF_SCALE 210.0
#define K_GROUND_Y 1932.0
#define K_FLOOR_H 112.0
#define K_WAIT_X1 590.0
#define K_STAIR_X 66.0
#define K_TRAIN_X0 506.0
#define K_TRAIN_X1 616.0
#define K_TRAIN_LEN 110.0
#define K_CAR_W 96.0
#define K_CAR_H 84.0
#define K_INNER_X1 619.0
#define K_DOOR_X 282.0
#define K_BOILER_X 406.0
#define K_BOILER_STAND 366.0
#define V_CAFE 9
#define V_CONTROL 2
#define V_BREAK 1
#define V_SKY 9
#define V_ROOF 18
#define V_DOCK 2
#define V_STATION 0
#define V_MEZZ 4
#define V_TERRACE_F 11
#define V_LOBBY 3
#define V_FLOORS 19
#define V_TOP 18
#define V_SEAM_F 11
#define HAS_TOWER 1
#define K_FLOOR_Y(f) (K_GROUND_Y - ((f) - V_LOBBY) * K_FLOOR_H)

/* dygnets tempo (TEMPOS): från klockslag, till klockslag, spelsekunder per simuleringssekund */
typedef struct { double from, to, scale; } Fas;
typedef struct { const char *namn; double wear; int n; Fas fas[12]; } Tempo;
#define TEMPON 2
extern const Tempo tempon[TEMPON];
#define TEMPO_LANG 0

/* våningarnas taggar som bitar */
#define TAG_STATION 0x1UL
#define TAG_BASEMENT 0x2UL
#define TAG_GARAGE 0x4UL
#define TAG_BREAK 0x8UL
#define TAG_DOCK 0x10UL
#define TAG_CONTROL 0x20UL
#define TAG_LOBBY 0x40UL
#define TAG_OFFICE 0x80UL
#define TAG_DENTIST 0x100UL
#define TAG_LAW 0x200UL
#define TAG_BANK 0x400UL
#define TAG_SKY 0x800UL
#define TAG_CAFE 0x1000UL
#define TAG_RADIO 0x2000UL
#define TAG_AEROBIC 0x4000UL
#define TAG_SERVER 0x8000UL
#define TAG_SPA 0x10000UL
#define TAG_HOME 0x20000UL
#define TAG_HATCH 0x40000UL
#define TAG_ROOF 0x80000UL
#define TAG_HELIPAD 0x100000UL

/* våningens tema */
enum { TEMA_INGEN = 0, TEMA_STATION = 1, TEMA_GARAGE = 2, TEMA_DOCK = 3, TEMA_LOBBY = 4, TEMA_DENTIST = 5, TEMA_GAME = 6, TEMA_AD = 7, TEMA_LAW = 8, TEMA_BANK = 9, TEMA_SKY = 10, TEMA_RADIO = 11, TEMA_AEROBIC = 12, TEMA_SERVER = 13, TEMA_SPA = 14, TEMA_LAB = 15, TEMA_APARTMENTS = 16, TEMA_ROOF = 17 };
extern const char *const tema_namn[18];

typedef struct { const char *etikett; const char *namn; const char *kort; const char *besok; int tema; unsigned long tags; double oppnar, stanger; char lit, open; int variant; } Vaningsdata;
extern const Vaningsdata vaningsdata[V_FLOORS];

/* hissgrupp */
enum { GRUPP_INGEN = 0, GRUPP_LAG = 1, GRUPP_TBANA = 2, GRUPP_EXPRESS = 3, GRUPP_HOG = 4, GRUPP_VARU = 5, GRUPP_PANORAMA = 6 };
extern const char *const grupp_namn[7];

/* hissarna (EL): våningslistor slutar med -1; park = parkeringsvåning dag, lunch, kväll (-1 = ingen) */
typedef struct {
	const char *namn; unsigned long farg; int grupp;
	int stops[20], serves[20], upper[20]; int nstops, nserves, nupper;
	int minF, maxF, topF, startF, home, terraceF, deck2, freight, express, facade; double ratedKg;
	int park[3]; double shaftX;
} Hissdata;
#define HISSAR 8
extern const Hissdata hissdata[HISSAR];

/* platsens sort (k) */
enum { PLATS_INGEN = 0, PLATS_STAND = 1, PLATS_CHAIR = 2, PLATS_DOOR = 3, PLATS_DESK = 4 };
extern const char *const plats_namn[5];

/* var den som sitter på platsen syns (win) */
enum { SYNS_INGEN = 0, SYNS_HALL = 1, SYNS_BREAK = 2, SYNS_CONTROL = 3, SYNS_RECEPTION = 4, SYNS_TERRACE = 5, SYNS_GONDOLA = 6 };
extern const char *const syns_namn[7];

/* personalens post (post) */
enum { POST_INGEN = 0, POST_CHIEF = 1, POST_PRODUCER = 2, POST_BOILER = 3, POST_RECEPTION = 4, POST_TERRACE = 5, POST_GONDOLA = 6 };
extern const char *const post_namn[7];

/* rastmål (where och CREW.breaks) */
enum { MAL_INGEN = 0, MAL_PLATFORM = 1, MAL_KIOSK = 2, MAL_DOCK = 3, MAL_VENDING = 4, MAL_ROOF = 5, MAL_BREAK = 6, MAL_CAFE = 7, MAL_JOB = 8 };
extern const char *const mal_namn[9];

/* roller (role) */
enum { ROLL_INGEN = 0, ROLL_VAKTMASTARE = 1, ROLL_NATTDJ = 2, ROLL_NATTEKNIKER = 3, ROLL_DRIFTCHEF = 4, ROLL_BILDPRODUCENT = 5, ROLL_RECEPTIONIST = 6, ROLL_FONSTERPUTSARE = 7, ROLL_LASTARE = 8, ROLL_VIKARIE = 9, ROLL_KVALLSVARD = 10, ROLL_VAKTARE = 11, ROLL_STADARE = 12, ROLL_BUD = 13, ROLL_HISSTEKNIKER = 14, ROLL_FLYTTGUBBE = 15, ROLL_AMBULANS = 16, ROLL_ARBETSLEDARE = 17, ROLL_RANARE = 18, ROLL_BRANDMAN = 19, ROLL_RADDARE = 20, ROLL_HUND = 21, ROLL_HUNDFRISOR = 22 };
extern const char *const roll_namn[23];

/* sak på bordet (item) */
enum { SAK_INGEN = 0, SAK_CRT = 1, SAK_MIXER = 2, SAK_PAPER = 3 };
extern const char *const sak_namn[4];

typedef struct {
	double x; int k; int face; double lift; int win, post, mal, roll, sak;
	char staff, front, jump, brk, bed, tour; int apt; const char *desc;
} Plats;
typedef struct { int n; const Plats *p; } Platslista;
extern const Platslista platser[V_FLOORS];

#define NAMN_ANTAL 100
extern const char *const namnlista[NAMN_ANTAL];

/* ett utseende (Look i people.js) */
typedef struct { unsigned long skin, shirt, pants, hairC, tieC; int hair, acc; char tie, stripe; } Utseende;

/* husets personal (CREW): arrive -1 = på posten när dygnet börjar, -2 = kommer med en händelse */
typedef struct { double at, sek; int mal; const char *varfor; } Rast;
typedef struct {
	const char *id, *namn, *titel; int roll, post; double from, until, arrive, kg, fit, speed; int space; char polite, urgent, guide;
	int cover, sub; int nrast; Rast rast[6]; Utseende look;
} Personal;
#define PERSONAL 10
extern const Personal personal[PERSONAL];

/* personens sort (kind) */
enum { SORT_INGEN = 0, SORT_EMP = 1, SORT_VIS = 2, SORT_STAFF = 3, SORT_RES = 4 };
extern const char *const sort_namn[5];

/* stamgästens egenhet (quirk) */
enum { EGEN_INGEN = 0, EGEN_GNALL = 1, EGEN_DORR = 2, EGEN_KAFFE = 3, EGEN_TRAPPA = 4, EGEN_PRATIG = 5, EGEN_BUS = 6, EGEN_PIZZA = 7 };
extern const char *const egen_namn[8];

/* stamgästerna (CAST): home = våning (-1 = ingen), at/leaveAt/lunchAt -1 = saknas, resident = boendetyp eller "" */
typedef struct {
	const char *id, *namn, *titel; int quirk, kind, home; double at, leaveAt, lunchAt, speed; const char *resident; Utseende look;
} Stamgast;
#define STAMGASTER 7
extern const Stamgast stamgaster[STAMGASTER];

/* stamgästernas repliker (lines) */
enum { REPLIK_INGEN = 0, REPLIK_TRAPPED = 1, REPLIK_AFTER_FIRE = 2, REPLIK_AFTER_POWER = 3, REPLIK_ROPE = 4, REPLIK_AFTER_PANO = 5, REPLIK_WAIT = 6, REPLIK_BOARD = 7, REPLIK_HOLD = 8, REPLIK_COFFEE = 9, REPLIK_STAIRS = 10, REPLIK_AFTER_STORM = 11, REPLIK_CHAT = 12, REPLIK_AFTER_CABLE = 13, REPLIK_BUTTONS = 14, REPLIK_RIDE = 15, REPLIK_ARRIVE = 16 };
extern const char *const replik_namn[17];

typedef struct { int stamgast, nyckel, n; const char *const *rad; } Repliker;
#define REPLIKLISTOR 29
extern const Repliker repliker[REPLIKLISTOR];

/* flyttdagens bohag (BOHAG): storlek 0-3 = S, M, L, XL */
typedef struct { const char *id, *namn; int storlek; double kg0, kg1; const char *sprite; char lang; } Bohag;
#define BOHAG_ANTAL 11
extern const Bohag bohag[BOHAG_ANTAL];
/* möblerna per boendetyp (BOHAG_BY_TYPE): index i bohag, -1 sist */
#define BOENDETYPER 6
typedef struct { const char *typ; int mobler[6]; } Boendetyp;
extern const Boendetyp boendetyper[BOENDETYPER];

/* personalens repliker (CREW lines): [personal][0 = på posten, 1 = på rasten], 0 sist */
#define PERSONAL_RADER 8
extern const char *const personal_rader[PERSONAL][2][PERSONAL_RADER];

#define TEMA_ANTAL 18
#define ROLL_ANTAL 23
/* småpratet från rummen (GAGS i pixfolk.js): per tema (TEMA_*), kontorets vanliga, per roll (ROLL_*), vaktmästaren på
 * uppdrag (DUTY_*: 0 = inget, 1 läckan, 2 rulltrappan, 3 hunden, 4 gondolen) och fönsterputsaren som sitter fast; 0 sist */
#define GAG_RADER 8
extern const char *const gag_tema[TEMA_ANTAL][GAG_RADER];
extern const char *const gag_vanlig[GAG_RADER];
extern const char *const gag_roll[ROLL_ANTAL][GAG_RADER];
extern const char *const gag_uppdrag[5][GAG_RADER];
extern const char *const gag_fast[GAG_RADER];
extern const char gag_roll_har[ROLL_ANTAL];   /* rollen har en lista (även tom) – annars kontorets */

#endif
