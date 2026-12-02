/*
 * Simuleringssteget (sim.js): klockan, ankomsterna, schemat, nattläget, VIP-låset, omfördelningen och
 * dygnets början. Ordningen i step() är exakt som i JS, eftersom den avgör vem som får vilken hiss.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

Tillstand S;

static Strom *EMP_, *VIS_, *DOG_, *TOUR_, *GYM_, *WEAR_;

void hissar_init(void);
void styrning_init(void);
void liv_init(void);
void besok_init(void);
void tag_init(void);
void takskena_init(void);

const char *const p_lagen[P_ANTAL] = { "toQueue", "wait", "boarding", "ride", "exiting", "stairs", "instairs", "office",
	"away", "incar", "platform", "assembly", "rope", "gone" };
const char *const h_lagen[3] = { "idle", "moving", "doors" };

double hour(void) { return timme(S.clock); }
int sgn(double x) { return x > 0 ? 1 : x < 0 ? -1 : 0; }
long jsround(double x) { return (long)floor(x + 0.5); }

static int floorWithTag(unsigned long tag)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & tag) return f;
	return -1;
}

/* ---------- ankomsterna ---------- */
#define ARRIVAL_MUL 1.6
#define EMP_K 0.3
static double baseRate(double h)
{
	if (h < 6.5) return 0.02;
	if (h < 7) return 0.08;
	if (h < 7.3) return 0.21;
	if (h < 9.3) return 0.56;
	if (h < 10.2) return 0.18;
	if (h < 15) return 0.03;
	return 0;
}
double arrivalRate(double h) { return ARRIVAL_MUL * baseRate(h) * pow(pace(h), EMP_K); }

static void sched(double at, int vad, int arg)
{
	Schemapost *e = &S.sched[S.nsched++];
	e->at = at; e->vad = vad; e->arg = arg; e->done = 0;
}

static void makeSchedule(void)
{
	S.nsched = 0;
	sched(17.5, SK_STADARE, 0);
	sched(20.5, SK_VAKTMASTARE, 0);
	sched(21.5, SK_NATTDJ, 0);
	sched(22, SK_VAKTARE, 0);
	sched(22.2, SK_NATTEKNIKER, 0);
	sched(24.5, SK_PIZZA, 0);
	sched(26.8, SK_SERVERLARM, 0);
	castSchedule();
	crewArrivals();
}

static void runSched(Schemapost *ev)
{
	int i;
	switch (ev->vad)
	{
	case SK_STADARE: for (i = 0; i < 3; i++) spawnStaff(ROLL_STADARE, 0); break;
	case SK_VAKTMASTARE: spawnStaff(ROLL_VAKTMASTARE, 0); break;
	case SK_NATTDJ: spawnStaff(ROLL_NATTDJ, 0); break;
	case SK_VAKTARE: spawnStaff(ROLL_VAKTARE, 0); break;
	case SK_NATTEKNIKER: spawnStaff(ROLL_NATTEKNIKER, 0); break;
	case SK_PIZZA: spawnPizza(); break;
	case SK_SERVERLARM: spawnVisitor(V_LOBBY, -30, floorWithTag(TAG_SERVER), "Akut serverlarm \320 ringde in fr\214n jouren"); break;
	case SK_STAMGAST: spawnCast(ev->arg); break;
	case SK_PERSONAL: spawnCrew(ev->arg, 0, V_LOBBY); break;
	}
}

static void spawnTick(double dt)
{
	double h = hour(), v, pc;
	int i, lunch, spa = floorWithTag(TAG_SPA);
	if (S.fire.finns) return;   /* vid brand släpps ingen in */
	for (i = 0; i < S.nsched; i++) if (!S.sched[i].done && h >= S.sched[i].at) { S.sched[i].done = 1; runSched(&S.sched[i]); }
	if (S.npeople >= K_MAXP) return;
	if (s_rng(EMP_) < arrivalRate(h) * (V_STATION >= 0 ? 1 - trainShare() : 1) * dt) spawnEmployee(UNDEF);
	lunch = h >= 11.2 && h < 12.8;
	v = h >= 9 && h < 17 ? 0.045 : 0;
	if (lunch) v += 0.07;
	pc = pace(h);
	v *= ARRIVAL_MUL * pc;
	if (s_rng(VIS_) < v * dt) spawnVisitor(V_LOBBY, -30, lunch && s_rng(VIS_) < 0.7 ? V_CAFE : SAKNAS, 0);
	if (spa >= 0 && floorOpen(spa, h) && floorOpen(spa, h + 1.2) && s_rng(DOG_) < 0.02 * pc * dt) spawnDogOwner();
	if (V_ROOF >= 0 && h >= 9.5 && h < 19 && s_rng(TOUR_) < 0.02 * pc * dt) spawnVisitor(V_LOBBY, -30, V_ROOF, "Utsikt fr\214n takterrassen");
	if (h >= 17 && h < 20.5 && s_rng(GYM_) < 0.03 * pc * dt) spawnVisitor(V_LOBBY, -30, floorWithTag(TAG_AEROBIC), "Kv\212llspass p\214 Svettis");
}

/* ---------- nattläget ---------- */
static int usable(Hiss *e) { return !outReason(e) && !e->indep; }
static Hiss *keeper(int g)
{
	int k;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].group == g && usable(&S.elevators[k])) return &S.elevators[k];
	return 0;
}

static void nightModeTick(double dt)
{
	double h = hour();
	int eco = S.strategy == STRAT_ECO, night = costBased() && S.power && (eco || (h >= 22.5 && h < 29.5)), i, k, nw = 0;
	Person *waiting[MAXFOLK];
	if (!night)
	{
		for (k = 0; k < HISSAR; k++) if (S.elevators[k].sleep) { S.elevators[k].sleep = 0; logg(LOGG_PARK, k, -1, "{0} vaknar ur nattl\212get", S.elevators[k].name); }
		return;
	}
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) waiting[nw++] = S.people[i];
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (keeper(e->group) == e && e->sleep) { e->sleep = 0; e->sleepT = 0; logg(LOGG_PARK, e->id, -1, "{0} vaknar \320 den ska h\214lla vakt i gruppen", e->name); }
	}
	{
		int lang = 0;
		for (i = 0; i < nw; i++) if (S.t - waiting[i]->waitStart > 8) lang = 1;
		if ((nw > 3 || lang) && S.t >= S.wakeAt)
		{
			Person *q[MAXFOLK];
			int j;
			memcpy(q, waiting, nw * sizeof(Person *));
			for (i = 1; i < nw; i++)   /* stabil sortering på waitStart */
			{
				Person *x = q[i];
				for (j = i; j > 0 && q[j - 1]->waitStart > x->waitStart; j--) q[j] = q[j - 1];
				q[j] = x;
			}
			for (i = 0; i < nw; i++)
				for (k = 0; k < HISSAR; k++)
				{
					Hiss *z = &S.elevators[k];
					if (z->sleep && usable(z) && canTake(z, q[i])) { z->sleep = 0; z->sleepT = 0; S.wakeAt = S.t + 3; logg(LOGG_PARK, z->id, -1, "{0} v\212cks ur nattl\212get \320 det bildas k\232", z->name); return; }
				}
		}
	}
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		int s[64], f = (int)jsround(e->pos), idle, kan = 0;
		idle = usable(e) && !e->medicHold && e->state == H_IDLE && (eco ? ((e->stops >> f) & 1) : f == e->home)
			&& !e->npass && !stopFloors(e, s);
		e->sleepT = idle ? e->sleepT + dt : 0;
		for (i = 0; i < nw; i++) if (canTake(e, waiting[i])) { kan = 1; break; }
		if (e != keeper(e->group) && !e->sleep && e->sleepT > 8 && !kan) { e->sleep = 1; logg(LOGG_PARK, e->id, -1, "{0} g\214r i vilol\212ge p\214 {1} \320 sparar energi", e->name, vaning_et((int)jsround(e->pos))); }
	}
}

/* ---------- VIP-låset ---------- */
static int keepPrio(Person *p) { return prio(p); }
void releaseCallsKeepPublic(Hiss *e, const char *why, int (*keep)(Person *));
void medicClear(Hiss *e);

static void vipLockTick(void)
{
	Person *vips[MAXFOLK];
	int nv = 0, i, k;
	for (i = 0; i < S.npeople; i++) if (prio(S.people[i])) vips[nv++] = S.people[i];
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		int holders = 0, lock, medic = 0;
		if (!nv) { e->vipLock = 0; continue; }
		for (i = 0; i < nv; i++)
		{
			Person *p = vips[i];
			if ((p->state == P_WAIT && p->assigned == e->id) || ((p->state == P_BOARDING || p->state == P_RIDE) && p->car == e))
			{ holders++; if (p->medic) medic = 1; }
		}
		lock = holders > 0 || e->medicHold;
		if (lock && !e->vipLock)
		{
			int rescue = 0;
			medic = e->medicHold || medic;
			for (i = 0; i < nv && !medic; i++)
			{
				Person *p = vips[i];
				if (p->rescue && ((p->state == P_WAIT && p->assigned == e->id) || ((p->state == P_BOARDING || p->state == P_RIDE) && p->car == e))) rescue = 1;
			}
			if (medic) logg(LOGG_ALERT, e->id, -1, "F\232rtur: {0} reserveras f\232r ambulansen", e->name);
			else if (rescue) logg(LOGG_ALERT, e->id, -1, "F\232rtur: {0} reserveras f\232r r\212ddningstj\212nsten", e->name);
			else logg(LOGG_ALERT, e->id, -1, "VIP-l\212ge: {0} reserveras f\232r VIP-gruppen", e->name);
			e->vipLock = 1;
			releaseCallsKeepPublic(e, medic ? "reserveras f\232r ambulansen" : rescue ? "reserveras f\232r r\212ddningstj\212nsten" : "reserveras f\232r VIP-gruppen", keepPrio);
			if (medic) medicClear(e);
			rebuildPicks();
			rerouteStranded();
			for (i = 0; i < S.npeople; i++)
			{
				Person *p = S.people[i];
				if (p->state == P_WAIT && p->assigned == SAKNAS && !prio(p) && !(buttonsMode() && !keyed(p))) dispatchPerson(p);
			}
		}
		e->vipLock = (char)lock;
	}
}

/* ---------- ett steg ---------- */
void step(double dt)
{
	int i, k;
	S.t += dt;
	S.clock += dt * time_scale(hour());
	spawnTick(dt);
	/* delsystemen i registrets ordning (systems.js); de som bara är incidenter tickar inte en lugn dag */
	lifeTick(dt);
	trainTick(dt);
	visitsTick(dt);
	tourTick(dt);
	visningTick(dt);
	heistTick(dt);
	hoistTick(dt);
	gondolaTick(dt);
	dogTick(dt);
	leakTick(dt);
	crashTick(dt);
	tunnelTick(dt);
	panicTick(dt);
	partyTick(dt);
	rulltrappaTick(dt);
	stormTick(dt);
	nightModeTick(dt);
	for (i = 0; i < S.npeople; i++) updatePerson(S.people[i], dt);
	for (i = 0, k = 0; i < S.npeople; i++) if (!S.people[i]->dead) S.people[k++] = S.people[i]; else folk_frigor(S.people[i]);
	S.npeople = k;
	incidentTick(dt);
	chaosTick(dt);
	panoTick();
	chiefTick(dt);
	rebuildPicks();
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state != P_WAIT) continue;
		if (buttonsMode() && !keyed(p)) { buttonWaitTick(p, dt); continue; }
		if (p->assigned != SAKNAS && !canTake(&S.elevators[p->assigned], p)) p->assigned = SAKNAS;
		if (p->assigned == SAKNAS && !(p->retypeAt > S.t)) dispatchPerson(p);
	}
	if (buttonsMode() && !crashed()) dispatchCalls(0);
	vipLockTick();
	for (k = 0; k < HISSAR; k++) updateElevator(&S.elevators[k], dt);
	serviceTick(dt);
	if (S.strategy == STRAT_PEAK)
	{
		int m = trafficMode(hour());
		if (m != S.peakMode)
		{
			/* (loggen när läget byts, som i sim.js; påverkar inte simuleringen) */
			S.peakMode = m;
			logg(LOGG_PARK, -1, -1, m == RUSH_UPP ? "Rusningsl\212ge UPP: lediga hissar k\232r direkt till entr\216n och v\212ntar p\214 fler"
				: m == RUSH_NED ? "Rusningsl\212ge NED: lediga hissar v\212ntar h\232gst upp i sina zoner"
				: m == RUSH_LUNCH ? "Rusningsl\212ge LUNCH: hissarna sprids ut \232ver huset" : "Rusningsl\212get av \320 j\212mn trafik");
		}
	}
	else S.peakMode = RUSH_INGEN;
	if ((costBased() || buttonsMode()) && S.power && !crashed())
	{
		S.reoptT -= dt;
		if (S.reoptT <= 0) { S.reoptT = 1.5; if (buttonsMode()) dispatchCalls(1); else reoptimize(); }
	}
	if (hour() >= K_END_H)
	{
		if (sim_mjuk) rollDay();   /* (mjukt dygnsskifte: huset rullar vidare) */
		else if (!S.summaryShown) S.summaryShown = 1;
	}
}

/* ---------- dygnet ---------- */
static unsigned long daySeed(void) { return (S.seed * 1000003UL + (unsigned long)S.day) & 0xFFFFFFFFUL; }

static void init(void)
{
	static int klar;
	if (klar) return;
	klar = 1;
	/* (strömmarna skapas en gång, som stream() överst i varje modul) */
	EMP_ = strom("anst\344llda"); VIS_ = strom("bes\366kare"); DOG_ = strom("hund\344gare"); TOUR_ = strom("turister");
	GYM_ = strom("kv\344llspass"); WEAR_ = strom("slitage");
	hissar_init(); styrning_init(); drift_init(); stamgaster_init(); folk_init(); liv_init(); besok_init(); tag_init(); takskena_init(); incidenter_init(); fasad_init(); rulltrappa_init(); lacka_init(); krasch_init(); panik_init(); fest_init(); hund_init(); gondol_init(); kupp_init(); knappar_init(); kaos_init(); stadstur_init();
}

static void resetDay(void)
{
	int k;
	slump_seed(daySeed());
	learnBlend(); emptyLearn();
	S.t = 0; S.clock = 0; makeSchedule(); S.summaryShown = 0; S.nextId = 1; S.reoptT = 0;
	S.npeople = 0; folk_tom(); knappar_tom(); chaosReset(); tourReset(); visningReset(); memset(&S.stats, 0, sizeof(S.stats)); logg_tom(); notis_tom(); handelse_tom(); dagbok_tom(); fx_tom();
	S.fire.finns = 0; S.power = 1; S.outage.finns = 0; S.foreman.finns = 0; S.pano.finns = 0; S.brigade.finns = 0; S.powerBack = UNDEF;
	S.peakMode = RUSH_INGEN; S.wakeAt = 0; S.techCallAt = UNDEF; S.extraAt = UNDEF; S.techCall.finns = 0;
	memset(S.occ, 0, sizeof(S.occ));
	for (k = 0; k < HISSAR; k++) makeElevator(&S.elevators[k], k);
	for (k = 0; k < HISSAR; k++) S.elevators[k].wear = s_rand(WEAR_, 0.1, 0.5);
	/* delsystemen i registrets ordning */
	lifeReset();
	trainReset();
	visitsReset();
	heistReset();
	hoistReset();
	gondolaReset();
	dogReset();
	leakReset();
	crashReset();
	tunnelReset();
	panicReset();
	partyReset();
	rulltrappaReset();
	weatherReset();
	planIncidents(6);   /* (sist: tidtabellen slumpas när allt annat är på plats) */
	S.lastInc.finns = 0;
	chiefReset();
	crewStart();
}

int sim_strategi = STRAT_SMART;

/* ---------- mjukt dygnsskifte (rollDay i sim.js) ----------
 * Kl 06 börjar klockan om och dygnets planer (ankomster, incidenter, besök, väder, tåg) görs om med dygnets frö,
 * men huset fortsätter: S.t, hissarna, folket, fel och pågående incidenter. */
int sim_mjuk;
void (*sim_dygnsslut)(void);
Siffror sim_igar;
long sim_igarDag;
void chiefRoll(void);
void crewRoll(void);
void lifeRoll(void);
void visitsRoll(void);
void rollDay(void)
{
	int i, k, harW = S.warn.finns;
	double avg;
	if (sim_dygnsslut) sim_dygnsslut();   /* (gränssnittet sparar gårdagens sammanfattning) */
	sim_igar = S.stats; sim_igarDag = S.day;
	S.day++;
	slump_seed(daySeed());
	learnBlend(); emptyLearn();
	S.clock = 0; makeSchedule(); S.summaryShown = 0;
	memset(&S.stats, 0, sizeof(S.stats));
	handelse_tom();
	for (k = 0; k < HISSAR; k++) S.elevators[k].kwh = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->kind == SORT_EMP) { p->leaveAt = 0; p->lunched = 1; }
		if (p->role == ROLL_VAKTARE || p->role == ROLL_NATTDJ || p->role == ROLL_NATTEKNIKER) p->shiftEnd = 1;
	}
	/* delsystemen med roll, i registrets ordning (de andra fortsätter som de är) */
	lifeRoll();
	if (!trainHere()) trainReset();
	visitsRoll();
	{
		char st[sizeof(S.storm)];
		memcpy(st, &S.storm, sizeof(S.storm));
		weatherReset();
		memcpy(&S.storm, st, sizeof(S.storm));
	}
	{
		/* en förvarning som pågår bryter ut som planerat */
		char w[sizeof(S.warn)];
		memcpy(w, &S.warn, sizeof(S.warn));
		planIncidents(6);
		if (harW) memcpy(&S.warn, w, sizeof(S.warn));
	}
	chiefRoll();
	crewRoll();
	avg = sim_igar.waitN ? sim_igar.waitSum / sim_igar.waitN : 0;
	{
		char a[16];
		sprintf(a, "%.1f", avg);
		if (sim_igar.incidents == 1)
			notis(NOTIS_DAG, Tx("Dag {0} b\232rjar", taltext(S.day)), Tx("I g\214r: {0} resor, snittv\212ntan {1} s, en incident. Huset rullar vidare \320 det som p\214gick forts\212tter.", taltext(sim_igar.served), a), -1, -1);
		else
			notis(NOTIS_DAG, Tx("Dag {0} b\232rjar", taltext(S.day)), Tx("I g\214r: {0} resor, snittv\212ntan {1} s, {2} incidenter. Huset rullar vidare \320 det som p\214gick forts\212tter.", taltext(sim_igar.served), a, taltext(sim_igar.incidents)), -1, -1);
		notis_knapp(NA_GARDAGEN, 0);
	}
	logg(LOGG_SYS, -1, -1, "Dag {0} b\232rjar \320 huset rullar vidare", taltext(S.day));
}
void newSimOpt(unsigned long seed, int incLevel, int mistakes, int maint, int chiefStrat)
{
	init();
	memset(&S, 0, sizeof(S));
	S.seed = seed & 0xFFFFFFFFUL; S.day = 1;
	S.strategy = sim_strategi; S.incLevel = incLevel; S.mistakes = mistakes; S.maint = maint; S.chiefOn = 1; S.chiefStrat = (char)chiefStrat;
	satt_tempo(TEMPO_LANG);
	resetDay();
}
/* byt styrlogik (changeStrategy i actions.js): alla väntande fördelas om */
void changeStrategy(int k)
{
	int i;
	if (S.strategy == k) return;
	S.strategy = k;
	knappar_tom();
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state == P_WAIT) { p->assigned = SAKNAS; p->bank = SAKNAS; p->fixAt = 0; pev(p, "Styrlogiken byttes \320 f\214r en ny hiss"); }
	}
	for (i = 0; i < HISSAR; i++) { S.elevators[i].parkTarget = SAKNAS; S.elevators[i].sleep = 0; }
	S.peakMode = RUSH_INGEN;
	rebuildPicks();
	{
		static const char *const STRAT[6] = { "SMART", "RUSNING", "ENERGISN\201L", "N\200RMAST", "KAOS", "KNAPPAR" };
		logg(LOGG_SYS, -1, -1, "Styrlogik bytt till {0} \320 alla v\212ntande f\232rdelas om", STRAT[k >= 0 && k < 6 ? k : 0]);
	}
}
void newSim(unsigned long seed) { newSimOpt(seed, 0, 0, 0, 0); }
void newSimLage(unsigned long seed, int lage)
{
	if (lage == LAGE_NORMAL) newSimOpt(seed, 2, 1, 1, 1);
	else if (lage == LAGE_KAOS) newSimOpt(seed, 3, 1, 1, 1);
	else newSim(seed);
}
