/*
 * Kärnan: simuleringens tillstånd, personer och hissar (state.js, people.js, elevators.js).
 *
 * Fälten heter som i JS (p.waitStart = p->waitStart), så att koden går att jämföra rad för rad.
 * JS-fält som kan saknas (undefined) är NaN här när de är tal (NaN och undefined beter sig lika i < > och ===),
 * och SAKNAS (-9999) när de är våningar eller index. Sanningsvärden som saknas är 0, som undefined är falskt.
 * Text som bara visas (pev, log, why) skrivs inte än; den kommer i steg 5. Där JS drar slumptal i en text
 * (pick ur en lista) dras de här också, så att slumpströmmarna håller takten.
 */
#ifndef KARNA_H
#define KARNA_H

#include "data.h"
#include "slump.h"
#include "tid.h"

#define SAKNAS (-9999)
#define UNDEF (__builtin_nan(""))
#define DEF(x) ((x) == (x))          /* inte NaN */
#define INF 1e300

#define MAXFOLK 600                   /* personer som någonsin finns samtidigt (S.people) */
#define MAXRUTT 24

/* ---------- personens tillstånd (p.state) ---------- */
enum {
	P_TOQUEUE, P_WAIT, P_BOARDING, P_RIDE, P_EXITING, P_STAIRS, P_INSTAIRS, P_OFFICE, P_AWAY, P_INCAR, P_PLATFORM, P_ASSEMBLY,
	P_ROPE,   /* firas ner längs fasaden eller klättrar ner för stegbilens stege (pano.js) */
	P_GONE,   /* (tog tåget: död och borttagen samma steg) */
	P_ANTAL
};
extern const char *const p_lagen[P_ANTAL];

/* ---------- hissens tillstånd ---------- */
enum { H_IDLE, H_MOVING, H_DOORS };
enum { D_INGEN, D_OPENING, D_OPEN, D_CLOSING };          /* doorPhase (null = D_INGEN) */
enum { M_NORMAL, M_RECALL, M_LOCKED, M_RESCUE, M_DEAD, M_LIFT, M_BROKEN, M_SERVICE, M_SNAPPED };
enum { T_INGEN, T_STOP, T_HALT, T_PARK, T_RECALL, T_RESCUE };   /* targetKind */
enum { RS_INGEN, RS_CLOSE, RS_MOVE, RS_OPEN };
enum { SN_FALL, SN_TRAPPED, SN_EVAC };                          /* e.snap.ph */                  /* e.rs: återkallningens och nödsänkningens steg */
extern const char *const h_lagen[3];

/* last som personen bär (Cargo) */
enum { LAST_INGEN, LAST_PORTFOLJ, LAST_RYGGSACK, LAST_RESVASKA, LAST_STADVAGN, LAST_VERKTYGSLADA, LAST_PIZZA,
	LAST_SERVICEVASKA, LAST_PUDEL, LAST_RAGGIG, LAST_BALLONGER, LAST_TARTA, LAST_MOBEL, LAST_FILTAR, LAST_PAKET,
	LAST_VASKA, LAST_BAR, LAST_BARP, LAST_GULD };
typedef struct { int kind; double kg; const char *figur; int namnKind; char namn[32]; } Last;   /* figur: flyttlassets figur (BOHAG.sprite); namn: cargo.name när det inte är sortens vanliga (gäller bara så länge kind == namnKind) */

/* en plats som inte står i SPOTS (temp i JS: står i hallen, väntar på en ledig plats …); descBuf: platsens text
 * (desc) när den byggs för stunden, med namn (T_in), så att den finns kvar så länge personen står där */
typedef struct { Plats p; char aktiv; char descBuf[128]; } Egenplats;

/* en rast i personalens schema (CrewBreak) */
typedef struct { double at, len; int where; const char *why; char done; } Personalrast;

/* en händelse i en boendes dygnsrutin (RoutineEv) */
typedef struct { double at; int go; const char *why; char done; } Rutinsteg;

struct Hiss;

typedef struct Person {
	long id; const char *name; char namn[24]; int kind;
	int floor; double x, tx; int dest, goal; int dir; int state; double timer; char dead;
	double waitStart, waited; int mood; int face; double walkPhase, speedMul, depth;
	Utseende look;
	struct Hiss *car; int assigned; char leaving; double rideStart;
	const Plats *spot; Egenplats egen;
	const char *why; char whyBuf[80]; int trips; double totalWait, totalRide;   /* (why pekar på whyBuf: setTrip kopierar texten) */
	double patience, kg; Last cargo; int exitFloor; double fit; int space; char polite;
	/* valfria (undefined i JS) */
	int role; const char *title, *task; char taskBuf[112]; char vip, child;   /* (taskBuf: uppdraget när det byggs med namn, folk_task) */ int quirk; int cast; int crewId;
	char onBreak; double breakUntil; const char *breakWhy; int breakWhere; int breakF;
	int nbreaks; Personalrast breaks[8];
	char offDuty, shiftEnd, overtime; int homeSpot; double watch;
	int home, apt; const char *rtype; double wake, sleepAt; char sleeping; int nsched; Rutinsteg sched[16];
	double returnAt; char hasCar; int autoId; char movedOut;
	double leaveAt, lunchAt; char lunched; double backAt; int cups;
	int bank; double fixAt; int avoid; long kickedE, kickedTrip; long crowdSkipE, crowdSkipTrip; char keepWait;
	double etaAt, lastWait, retypeAt; long seenBy[16]; /* seenBy[e] = trips + 1 (0 = aldrig) */
	int offCar, offAt; int deck; char fromUpper, escalator; double escT; char hurry, moving;
	char stairsByChoice, viaStairs; double nearX;
	char toTrain, fromTrain; double boardAt;
	char evac; int evacFrom; char evacBack, smoked, ff, ffStairs;
	double trapT; char trapNoted; double darkNoted; char noLiftNoted, angryNoted, collapsed;
	int job; double workT; char extra; int route[MAXRUTT], nroute; int ri;
	char medic, mover, loader; int item; char rescue; int ropeF;
	char guide, tour, guest, touring; int keys; char robber, caught, hostage, hero;
	const char *sayLater, *sayText; char sayV[64]; double sayUntil; int gripes; double talkedInc;   /* sayText: repliken (mall) */
	char party, cake, harPartyBag; Last partyBag;
	int dutyKind; int dutyF, dutyDesc; double dutyX; /* duty (crew.js): DUTY_INGEN = ingen; dutyX NaN = standard */
	char jour, gondola, dog, chase;
	/* bara grafiken (landPos i render.js): var personen syntes förra bildrutan; har = 0 är en ny person */
	struct { char har, vis, fromDoor, win; int state, floor; double vx, x0, vx0; } syn;
} Person;
void last_namn(Person *p, const char *namn);   /* sätt lastens namn (cargo.name) för den last personen bär nu */
const Plats *folk_desc(Person *p, const char *desc);
const char *folk_task(Person *p, const char *task);   /* sätt p->task till en kopia (texter med namn, T_in), ger den */   /* sätt den egna platsens text (kopieras), ger platsen */

/* en hämtning: personer på våningen f (korgens läge) som ska åt hållet d (e.pick['3u']) */
typedef struct { int f, d, n; } Hamtning;

typedef struct Hiss {
	int id; const Hissdata *def; const char *name;
	double pos, v; int dir;
	Hamtning pick[64]; int npick;                 /* i insättningsordning, som nycklarna i ett JS-objekt */
	unsigned long serves, stops, upper;           /* bitmasker över våningarna */
	int minF, maxF, home, group; double ratedKg; char deck2, freight, express, facade; int terraceF;
	char liftWant; int state, doorPhase; double door, dwell, dwellNeed; int floor;
	Person *passengers[64]; int npass; int reserved;
	int carCalls[24], ncarCalls;                  /* i insättningsordning, som ett Set */
	int parkTarget; double idleTime;              /* parkTarget SAKNAS = null */
	double distance; long trips; int lastOff, lastOn; int target, targetKind; double fullFlash;
	int mode; char off, hijack; int rs; int rescueTarget;
	char snapNext; double wear, wearTrips, wearDist; char hasFault;
	/* felet som väntar på tekniker (e.fault): vilket (FEL_*), när, hur länge det tar och hur långt teknikern kommit */
	struct { int what, kind; double t0, need, nextTalk, done; char trapped, cable, pano, harDone; int n, exitF;
		struct { char finns, open, fire; int to; long by; } crank; } fault;   /* crank: vevas ner för hand (brand, panik) */
	/* linbrottet (e.snap): fritt fall, instängda, utrymning genom takluckan */
	struct { char finns; int ph; double t0, stopAt, caughtT; int exitF, n, out; double nextOut, climb; } snap;
	char hold; double homeT; long techId; char breakNext; double serviceNeed, kw, kwh; int cap;
	double heat; char hot, fan; double level, lvKg; char windLock, wetLock, serviceAsap, indep, medicHold;
	int outWas; char vipLock, sleep, zoneLock, creak; double restartAt; char ffCar; double hotT0; char trapNext;
	double overloadFlash, resKg, pickKg; char panoNext; double bounce; char stormFault;
	double sleepT, fightAt; char fought; int deckN[2]; char deckFull[2]; double stumbleNoted; char stuck;
	long heldTrip, politeTrip, skipTrip, closeTrip; char carCallStop;
} Hiss;

/* dygnets siffror (newStats), de som simuleringen räknar en lugn dag */
typedef struct {
	long served; double waitSum; long waitN; double waitMax, rideSum; long rideN; long angry;
	long stairs, transfers, overloads, carsIn, deliveries, vips, wrongPress, ghostStops, faults, repairs, extraTechs; double trappedSec;
	long crowdSkips, closePresses, stumbles, doorFights, upperDeck, escalator, stairsChoice, learnedParks;
	long trains, trainIn, trainOut, moves, moveLoads, relevels, heatStops, gripes, cups, holds, chats, serviced;
	long incidents, smoked, evacuated, cables, stormFaults, panoStuck, kidPresses, nuisance;
	double energy, energyRun, regen, downSec, medicSec; long medical, moveBroken, serviceOrdered;
	double etaErr, etaAbs; long etaN;
} Siffror;

/* ett schemalagt tillfälle (S.sched): kvällspersonalen, stamgästerna, husets personal */
enum { SK_STADARE, SK_VAKTMASTARE, SK_NATTDJ, SK_VAKTARE, SK_NATTEKNIKER, SK_PIZZA, SK_SERVERLARM, SK_STAMGAST, SK_PERSONAL };
typedef struct { double at; int vad, arg; char done; } Schemapost;

typedef struct {
	double t, clock; long day; unsigned long seed; long nextId;
	int strategy; int incLevel; int mistakes; int maint; char chiefOn, chiefStrat;
	Person *people[MAXFOLK]; int npeople;
	Hiss elevators[HISSAR];
	Schemapost sched[64]; int nsched;
	double wakeAt, reoptT; char summaryShown;
	char power; int peakMode;
	Siffror stats;
	double learnToday[24][V_FLOORS], learnMem[24][V_FLOORS]; char hasLearnToday, hasLearnMem;
	int occ[V_FLOORS][32];                        /* S.occ: personens id per plats (0 = ledig) */
	double weatherTemp, weatherCold;
	double techCallAt;                            /* NaN = null */
	struct { char finns; long by; double t0, until; int n, trapped; } techCall;   /* samtalet till hissjouren (extra tekniker); trapped = hissen där folk sitter fast (-1), bara texten */
	double extraAt;                               /* NaN = null */
	struct { char finns; int car; double at; } foreman;
	/* incidenterna (incidents.js, weather.js): dygnets tidtabell, förvarningen, brand, brandkår, strömavbrott, storm */
	struct { double at; char night; } incPlan[16]; int nincPlan;
	struct { char finns; int type, floor, car; double t0, until; } warn;          /* floor/car SAKNAS = saknas */
	struct { char finns; int floor; double t0; int mode; double brigadeAt; char brigade; double outAt, attackBy;
		int smoked, evac, assembled; long stairs0; } fire;                         /* outAt NaN = null */
	struct { char finns; double t0; int car, floor; } brigade;                      /* car SAKNAS = ingen brandhiss */
	struct { char finns; double t0, backAt, genAt; char gen, autoR; int busy, rescued; double nextTalk;
		int ntrap; double maxTrap; long stairs0; char blixt; } outage;   /* genAt NaN, busy SAKNAS; ntrap … blixt: bara för texterna */
	double powerBack;                                                               /* NaN = null */
	struct { char finns; double t0, len, peak; int mode, faults; double strikeAt, struck; } storm;   /* NaN = null */
	struct { char finns; long id; int type; double t; } lastInc;
	long incId; int heistDay, partyDay;
	/* rulltrappan som stannat (S.rulltrappa): ph stopp → klar; mode: RT_WALK eller RT_CLOSE */
	struct { char finns; int ph, mode, walked; long jan; double t0, fixT, fixLen; int cause, stumbled, peak; } rulltrappa;   /* cause … peak: bara texterna */
	/* vattenläckan (S.leak): de blöta våningarna, hissarna i blöta schakt, de som kortslöts */
	struct { char finns, shut; int ph, mode, src, wet[V_FLOORS], nwet, shorts[HISSAR], nshorts, cars[HISSAR], ncars; long jan;
		double t0, nextAt, shutAt, valveT; int slips; char who[24]; } leak;   /* slips, who: bara texterna */
	/* Hiss-O-Matic har kraschat (S.crash) */
	struct { char finns; int ph, mode, boots, failed, line, stops; double t0, until, bootEnd, nextLine; } crash;
	/* panik i hissen (S.panic): wait → on → ride; pressed = våningarna som trycktes */
	struct { char finns; int car, ph, mode, alarms, n, pressed[V_FLOORS], npressed; long who; double t0, level, nextAlarm, onT; } panic;
	/* firmafesten (S.party): gästerna, budet med tårtan, stoppen där ballongerna redan fastnat (seen[hiss] = e.trips) */
	struct { char finns, caked; int f, ph, mode, nguests; long guests[16], cake, seen[HISSAR]; double t0, endAt, homeAt; int stuck, popped; } party;
	/* tåget står i tunneln (S.tunnel); give = när var och en på perrongen tröttnar */
	struct { char finns; int ph, mode, ngive; double t0, until; struct { long id; double at; } give[128]; int peak, gaveUp, bussed; } tunnel;
	/* hunden som är lös (S.dog): f = våningen den är på; outTrip = hissresan som räknats */
	struct { char finns, lock, kennel, tired; int ph, f, stops, rides, namn; long dog, owner, jan, outTrip; double t0, catchT;
		unsigned long floors; } dog;   /* floors: våningarna den varit på (bara texten) */
	/* fönsterputsaren som sitter fast i gondolen (S.gondola); ropeY NaN = inte i repet */
	struct { char finns, crew, rigged, noted; int ph, how, f, hatchF; long jan; double t0, t1, y0, crewAt, t, ropeY; } gondola;   /* noted: bara texten */
	/* kuppen på 5:an (S.heist): in → hold → flee → done; gänget, hjälten, borren, polisen och flyktvägen */
	struct { char finns, police, signal, caught, tied, trainStop; char heroWho[24]; int steps; int ph, van, plan, heroStep, hostages, gold, route, fleeF, talkN, ngang;
		long gang[8], hero, idFrom; double t0, vanX, heroT, holdT, policeAt, drill, drillOff, fleeT, stormAt, talkT; } heist;
	/* Stadsturen (S.tour): bussen, rutten (stops, si), gruppen (members, guide) och avgången; ph: TB_* */
	struct { char finns, honked, hurried; int ph, stops[3], nstops, si, nmem, n0, nlost, nmissed, aboard; long members[16], guide;
		double x, stay, waitT, graceT, departH, honkT, t0, arriveH, backH; } tour;
	/* panoramahissen som fastnat på fasaden (S.pano): stuck → rig → lower → done; how/setup: PH_ROPE eller PH_LADDER */
	struct { char finns, crew; int car, ph, how, by, setup, n, out, toF, noted; double t0, crewAt, t, next, t1;
		struct { char finns; long id; double t0, dur, y0, y1; int how; } rider; } pano;
} Tillstand;

/* incidenttyperna i registrets ordning (systems.js) */
enum { INC_FIRE, INC_POWER, INC_FAULT, INC_STORM, INC_HEAT, INC_CABLE, INC_PANO, INC_HEIST, INC_GONDOLA, INC_DOG, INC_LEAK,
	INC_CRASH, INC_TUNNEL, INC_PANIC, INC_PARTY, INC_RULLTRAPPA, INC_ANTAL };
enum { FM_NONE, FM_RECALL, FM_ZONE };                    /* brandläget (S.fire.mode) */
enum { SM_NONE, SM_SWAY };                               /* stormens läge (S.storm.mode) */
enum { DUTY_INGEN, DUTY_LEAK, DUTY_RULLTRAPPA, DUTY_DOG, DUTY_GONDOLA };   /* vaktmästarens uppdrag (p.duty.kind) */
enum { PA_STUCK, PA_RIG, PA_LOWER, PA_DONE };
enum { RT_STOPP, RT_KLAR };
enum { LK_LEAK, LK_DONE };
enum { KR_NOD, KR_BOOT };                                /* S.crash.ph */
enum { KR_INGEN, KR_NODMODE, KR_BOOTMODE };              /* S.crash.mode */
enum { PN_WAIT, PN_ON, PN_RIDE };
enum { PN_INGEN, PN_TALK, PN_CRANK };
enum { PF_ON, PF_HOME };
enum { PF_INGEN, PF_VARU, PF_ALLA };
enum { TU_STUCK, TU_COMING };
enum { TU_INGEN, TU_WAIT, TU_BUS };
enum { DG_LOOSE, DG_DONE };
enum { GO_STUCK, GO_DONE };
enum { GO_INGEN, GO_HATCH, GO_CRANK, GO_ROPE };
enum { KU_IN, KU_HOLD, KU_FLEE, KU_DONE };
enum { KV_IN, KV_PARK, KV_OUT, KV_GONE };
enum { KP_GARAGE, KP_TAK };
enum { KH_CUT, KH_WAIT, KH_GARAGE, KH_TAK, KH_STOP, KH_GO, KH_STORM };   /* polisens val (heistChoice) */
enum { LK_INGEN, LK_STOP, LK_RUN };
enum { RT_INGEN, RT_WALK, RT_CLOSE };            /* S.pano.ph */
enum { PH_INGEN, PH_ROPE, PH_LADDER };
enum { TB_IN, TB_GO, TB_AT, TB_BACK, TB_OUT };           /* S.tour.ph */                   /* S.pano.how */

extern Tillstand S;

enum { STRAT_SMART, STRAT_PEAK, STRAT_ECO, STRAT_NEAREST, STRAT_RANDOM, STRAT_BUTTONS };
enum { RUSH_INGEN, RUSH_UPP, RUSH_NED, RUSH_LUNCH };

double hour(void);
void newSim(unsigned long seed);   /* ett lugnt dygn: Smart, slumpen av, inga felknappar, ingen nattservice */
/* inställningarna som i newSim(seed, opts) i JS: slumpen 0-3 = av, lugn, normal, kaos; felknappar 0-2 = av, lite, mycket;
 * nattservice 0 = av (bara vid fel), 1 = natt; chiefStrat = driftchefen får byta till Rusning */
void newSimOpt(unsigned long seed, int incLevel, int mistakes, int maint, int chiefStrat);
enum { LAGE_LUGN, LAGE_NORMAL, LAGE_KAOS };
void newSimLage(unsigned long seed, int lage);
void step(double dt);
void changeStrategy(int k);
extern int sim_strategi;
extern int sim_mjuk;                    /* mjukt dygnsskifte (S.roll === 'mjuk'): huset rullar vidare kl 06 */
extern void (*sim_dygnsslut)(void);     /* anropas just före skiftet (hooks.dayEnd) */
extern long sim_igarDag;
extern Siffror sim_igar;
int trainHere(void);
int trainIsDone(void);
void rollDay(void);
/* spelarens extra händelser (EXTRA_TRIGGERS i actions.js) */
int vipNow(void);
int moveNow(void);
int medicalNow(void);
int ambulans_syns(void);            /* ambulanspersonalen är i huset (grafiken) */
int ambulans_larm(double *t0, int *f, const char **namn);   /* ambulansen är larmad (tidslinjen) */
int heli_syns(void);                /* VIP-helikoptern är i luften eller på taket (tidslinjen) */
int strikeNow(void);
int setWeather(int kall);
/* stadstur.c (tour.js) */
#define TOUR_N 14
#define BUS_STOP_X (1198 + 22.0)   /* BX1 + 22 */
#define BUS_LEN 132.0
int spawnBus(void);
double busFrom(double h);
void tourTick(double dt);
void tourReset(void);
int tourSpotX(Person *p, int f, double *x, int *face, const char **desc);
void stadstur_init(void);
int moveReady(void);
int startChaos(void);
int chaosReady(void);
void chaosTick(double dt);
void chaosReset(void);
void kaos_init(void);
int delayTrainPublic(void);
enum { TRIG_BLIXT = 100, TRIG_AMBULANS, TRIG_FLYTT, TRIG_VIP, TRIG_TAG, TRIG_KYLA, TRIG_VARME, TRIG_KAOS, TRIG_BUSS, TRIG_VISNING };
/* knappar.c (buttons.js): styrlogiken KNAPPAR */
int buttonsMode(void);
void knappar_init(void);
void knappar_tom(void);
void pressHallButton(Person *p);
void buttonWaitTick(Person *p, double dt);
void carButtonMistakes(Person *p, struct Hiss *e);
void dispatchCalls(int reopt);
void answerCalls(struct Hiss *e, int f);
void callPicks(void (*lagg)(struct Hiss *e, int f, int d));
int releaseCarCalls(struct Hiss *e);
void callsDrop(void);
int hallLit(int g, int f, int d);
void clearCall(int g, int f, int d);
int knappar_anrop(int i, int *g, int *f, int *d, int *car);   /* styrlogiken som ett nytt dygn börjar med (opts.strategy i newSim) */

/* nästa mål (decideNext, roleNext, crewNext …): ok = 0 är null i JS; leaving -1 = standardvärdet i setTrip */
typedef struct { int ok, f, leaving; const char *why; } Nasta;
#define NASTA_INGEN(n) ((n)->ok = 0)

/* ---------- people.c ---------- */
Person *makePerson(int kind, int floor, double x, Strom *G);
Person *makePersonBlank(int kind, int floor, double x);   /* blankPerson: drar inga slumptal */
void setTrip(Person *p, int goal, const char *why, int leaving);
void setTripDefault(Person *p, int goal, const char *why);   /* leaving = goal === p.exitFloor */
void updatePerson(Person *p, double dt);
void arriveOnFloor(Person *p);
void toStairs(Person *p, const char *why);
const char *dutyWhyPublic(int kind, int f);
int legDest(int from, int goal, Person *p);
int liftsAvailable(void);
int elevatorAllows(const Hissdata *d, Person *p);
double queueSpot(int f);
void gotoSpot(Person *p, int f);
void releaseSpot(Person *p);
Person *spawnEmployee(double trainX);    /* NaN = genom entrén */
Person *spawnVisitor(int floor, double x, int dest, const char *why);
Person *spawnStaff(int role, int extra);
Person *spawnStaffOpt(int role, int extra, int watch, const Utseende *look, const char *name);
void spawnPizza(void);
void spawnDogOwner(void);
void rerouteStranded(void);
void withCargo(Person *p, int kind);
void capTimer(Person *p);
double personKg(Person *p);
int keyed(Person *p);
int prio(Person *p);

void folk_init(void);
void folk_tom(void);
void folk_frigor(Person *p);
void exitDone(Person *p);
int platsIndex(const Plats *s, int *f, int *i);   /* platsens våning och index i SPOTS, 0 om den är tillfällig */
long occOf(const Plats *s);                        /* personens id på platsen, 0 = ledig */
void setOcc(const Plats *s, long id);
int floorOpen(int f, double h);
int officeFloors(int *ut);                         /* OFFICE_FLOORS */
int openFloors(double h, int *ut);

/* ---------- liv.c (life.js) ---------- */
int arriveByCar(Person *p, int parked);
void leaveBuilding(Person *p);
void backFromAssembly(Person *p);
int fireReturn(Person *p, const char *why);
void resNext(Person *p, double h, Nasta *n);
const Plats *homeSpot(Person *p);
int autoPlats(int autoId, int *floor, double *x);  /* bilens våning och x, 0 om den är borta */
int hoistWorking(void);                             /* hissbalken jobbar (takskena.c) */
int moveOn(void);                                   /* flyttdagen pågår (S.move.state === 'on') */
void lifeReset(void);
void lifeTick(double dt);

/* ---------- personal.c (crew.js) ---------- */
#define CREW_LOOK 3
const Plats *crewSpot(Person *p, int f);
void crewNext(Person *p, double h, Nasta *n);
const Plats *dutySpot(Person *p, int f);
void dutyNext(Person *p, Nasta *n);
void crewStart(void);
void crewArrivals(void);                           /* lägger personalens ankomster i S.sched */
Person *spawnCrew(int i, int atStart, int from);

/* ---------- besok.c (visits.js), tag.c (train.js), takskena.c (hoist.js), chef.c (chief.js) ---------- */
double moverTimer(Person *p);
int moveBoard(Hiss *e, Person *p);
void moverLeaves(Person *p);
void moveWindChief(void);
int movingResNext(Person *p, Nasta *n);
int sysRole(Person *p, double h, Nasta *n);        /* 1 = rollen sköts av ett delsystem (tekniker, flyttgubbe …) */
void visitsReset(void);
void visitsTick(double dt);
void trainReset(void);
void trainTick(double dt);
double trainShare(void);
void hoistReset(void);
void hoistTick(double dt);
void chiefReset(void);
void chiefTick(double dt);

/* ---------- hissar.c ---------- */
void makeElevator(Hiss *e, int i);
void updateElevator(Hiss *e, double dt);
int posOf(Hiss *e, int f);

const char *last_text(Person *p);   /* lastens namn (bara texterna) */
int deckOf(Hiss *e, int f);
int carCallsHas(Hiss *e, int f);
void carCallsAdd(Hiss *e, int f);
void carCallsDelete(Hiss *e, int f);
void kickOff(Hiss *e, Person *p);
void unloadPublic(Hiss *e, int f);
int canBrakeToPublic(Hiss *e, int f);
int deckFloorPublic(Hiss *e, Person *p, int f);
void setMode(Hiss *e, int m);
void restoreElevator(Hiss *e);
int moveTo(Hiss *e, int target, double vmax, double dt);
double vmaxOfPublic(Hiss *e);
void liftStep(Hiss *e, double dt);
void bounceBoarders(Hiss *e);
void exitOne(Hiss *e, Person *p, int pf, const char *why);
void exitAll(Hiss *e, int f, const char *why);
double shaftCX(int i);

/* ---------- styrning.c ---------- */
void rebuildPicks(void);
int assignedTo(Hiss *e, int f, int d);
int pickTotal(Hiss *e);
int stopFloors(Hiss *e, int *ut);
int aheadOf(Hiss *e, int f, int d);
double loadKg(Hiss *e);
int slotsFull(Hiss *e);
int isFull(Hiss *e);
int canTake(Hiss *e, Person *p);
int allowedPos(Hiss *e, int g);
int allowedDest(Hiss *e, Person *p);
int benched(Hiss *e);
int outReason(Hiss *e);
const char *outText(int r);                         /* orsaken i text ("gick sönder" …) */
const char *outTextMode(int m);
void releaseCallsWhy(Hiss *e, const char *why);
int operational(Hiss *e);
double personCostPublic(Hiss *e, Person *p);
int servesNow(Hiss *e, Person *p);
int outLong(Hiss *e);
int costBased(void);
int allowed(int f);
int inFireZone(int f);
void requestRide(Person *p);
void dispatchPerson(Person *p);
void reoptimize(void);
void maybePark(Hiss *e);
double eta(Hiss *e, int f, int d);
double peakHold(Hiss *e, int f);
void etaOutcome(Person *p);
void learnBlend(void);
void emptyLearn(void);
int trafficMode(double h);

/* ---------- hjälp ---------- */
int sgn(double x);
long jsround(double x);
void log_(void);   /* (loggen kommer i steg 5) */

#include "incidenter.h"
#include "text.h"
/* ljudeffekterna i bilden (S.fx): fx.c lägger till, grafiken räknar ner; texten är en mall (översätts när den ritas) */
#define FX_MAX 48
typedef struct { double x, y, life; Text t; unsigned long color; int size, band; } Fx;
extern Fx fx_lista[FX_MAX];
extern int fx_n;
void fx(double x, double y, const char *text, unsigned long color, double life, int size);
void fx_text(double x, double y, Text t, unsigned long color, double life, int size);
void fx_tom(void);
/* panelens informationsrutor (hud.js): 0 = ingen ruta; rad får plats med fyra rader */
int flytt_ruta(Text *rubrik, Text *rad, int *nrad, int *vaning, int *hiss);
/* flyttkortets val (MOVE_ROUTES, setMoveRoute, setMoveBlankets, setMoveWind i visits.js) */
enum { MR_AUTO, MR_VARU, MR_BALK };
enum { WIND_VARU = 1, WIND_WAIT = 2 };
typedef struct { int finns, planerad, pagar, route, hoist, blankets, windy, wind; } FlyttVal;
void flytt_val(FlyttVal *v);
int moveExists(void);
void setMoveRoute(int r);
void setMoveBlankets(int on);
void setMoveWind(int c);
int ambulans_ruta(Text *rad, int *nrad, int *vaning, long *person);
/* visning.c (visning.js) */
int orderVisning(int now);
void nextVisning(void);
void endVisning(void);
void visningTick(double dt);
void visningReset(void);
int visningDone(void);
int visningOn(void);
int touringNow(void);
int onTour(Person *p);
int visningSpotX(Person *p, int f, double *x, int *face, const char **desc);
int guestNext(Person *p, Nasta *n);
int keyNext(Person *p, Nasta *n);
int unlockedFloor(void);
long visning_lineN(void);
const Text *visning_line(void);
long visning_host(void);
long visning_guest(void);
void visning_tell(long hero, Text t);   /* guiden är hjälten i kuppen: repliken byts (tell i heist.js) */
int visning_stop(void);
int visning_prick(int i);
int visning_nstopp(void);
int visning_ringer(long id);
enum { VF_FOLJ = 1, VF_STYR = 2, VF_FRAMKALLA = 4, VF_LANKAR = 8, VF_HANDELSER = 16, VF_SKYLT = 32 };
int visning_fokus(void);
int visning_fas(void);
const char *visning_stopTitle(void);
const char *guideName(void);
double visning_t0(void);
int visning_kanGaVidare(void);
const char *visning_bestalld(const char **vem);
enum { VP_ORDER, VP_CALL, VP_SWAP, VP_GO, VP_AT, VP_DONE };
int crewAlarm(void);

#endif
