/*
 * Driften (service.js) och vädret (weather.js): slitage, energi, motorvärme, nivåfel och snubbel, hissfel,
 * teknikerna och hissjouren, nattservice, linbrott, nedvevning vid brandlarm, dygnets temperatur och stormen.
 */
#include <math.h>
#include <string.h>

#include "drift.h"

void techNextPublic(Person *p, Nasta *n);
double liftLoadKg(void);
static void techTick(double dt);

static Strom *DR_, *VA_;                  /* stream('drift'), stream('väder') */

void drift_init(void)
{
	if (!DR_) DR_ = strom("drift");
	if (!VA_) VA_ = strom("v\344der");
}

#define MOVE_KW 3.0
#define MOTOR_EFF 0.8
#define REGEN 0.45
#define STANDBY_KW 0.25
#define SLEEP_KW 0.05
#define WEAR_STOP 0.0022
#define WEAR_FLOOR 0.00055
#define HEAT_STOP 0.05
#define HEAT_TAU 55.0
#define FAN_TAU 15.0
#define FAN_KW 1.2
#define WARM_AT 0.8
#define COOL_AT 0.5
#define STRETCH 0.05
#define LEVEL_TOL 0.025

/* hur utsatt hissen är för vinden: panoramahissen på fasaden mest, sedan de höga schakten */
static double exposure(Hiss *e) { return e->facade ? 1 : e->maxF >= V_SKY ? 0.65 : 0; }
static double klamp(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
/* vinden 0–1 just nu (byarna räknas ur simuleringstiden, inte ur slumpen) */
double windAt(void)
{
	double gust = 0.06 * sin(S.t * 1.7) * sin(S.t * 0.53), u, s;
	if (!S.storm.finns) return 0.12 + gust;
	u = klamp((S.t - S.storm.t0) / S.storm.len, 0, 1);
	s = sin(3.141592653589793 * u) * 1.5;
	return klamp(0.12 + (S.storm.peak - 0.12) * (s < 1 ? s : 1) + gust * 2, 0, 1);
}
double windMs(void) { return (double)jsround(windAt() * 32); }
/* svajläget sänker farten i de höga schakten när det blåser */
double windMul(Hiss *e)
{
	if (!S.storm.finns || S.storm.mode != SM_SWAY || windAt() < 0.45) return 1;
	return 1 - 0.45 * exposure(e);
}
double heatMul(Hiss *e) { return e->heat >= WARM_AT ? 0.8 : 1; }

double cabinKg(Hiss *e)
{
	double kg = 0;
	int i;
	for (i = 0; i < e->npass; i++) kg += personKg(e->passengers[i]);
	/* (panoramahissen i lastläge: flyttlasset väger också) */
	if (e->mode == M_LIFT) kg += liftLoadKg();
	return kg;
}

void heatOnStop(Hiss *e) { e->heat += HEAT_STOP * (0.5 + cabinKg(e) / e->ratedKg); }
void levelStart(Hiss *e) { e->lvKg = cabinKg(e); e->level = 0; }

static void levelTick(Hiss *e)
{
	double kg = cabinKg(e);
	e->level = -(kg - e->lvKg) / e->ratedKg * STRETCH * (1 + 2 * e->wear);
	if (fabs(e->level) > LEVEL_TOL) { e->lvKg = kg; e->level = 0; e->dwellNeed += 0.25; S.stats.relevels++; }
}

void maybeStumble(Hiss *e, Person *p)
{
	if (fabs(e->level) < LEVEL_TOL * 0.45 || e->wear < 0.4 || s_rng(DR_) >= 0.06 * e->wear) return;
	S.stats.stumbles++;
	if (p->mood < 1) p->mood = 1;
	if (!(S.t - (DEF(e->stumbleNoted) ? e->stumbleNoted : -99) < 40)) e->stumbleNoted = S.t;
}

/* hissfelen: texterna i FAULTS och hur lång tid de tar att laga (FAULT_KIND) */
enum { FEL_DORR, FEL_MOTOR, FEL_KORT, FEL_NIVA, FEL_BROMS, FEL_VAJER, FEL_VAJER_STORM, FEL_LINBROTT };
static const double FEL_NEED[7][2] = { { 10, 16 }, { 18, 26 }, { 6, 10 }, { 12, 18 }, { 16, 24 }, { 14, 20 }, { 14, 20 } };
#define FAULT_K 0.034
#define TRAP_CHANCE 0.45

void breakDown(Hiss *e, int what)
{
	e->breakNext = 0; e->trapNext = 0;
	setMode(e, M_BROKEN); e->hold = 0; e->parkTarget = SAKNAS; e->dir = 0; e->v = 0;
	e->floor = (int)jsround(e->pos);
	memset(&e->fault, 0, sizeof(e->fault));
	e->hasFault = 1; e->fault.what = what; e->fault.kind = what == FEL_VAJER_STORM ? FEL_VAJER : what; e->fault.t0 = S.t;
	e->fault.need = s_rand(DR_, FEL_NEED[what][0], FEL_NEED[what][1]);
	e->state = H_DOORS; e->doorPhase = D_OPEN;
	bounceBoarders(e);
	if (e->npass) exitAll(e, e->floor);
	e->ncarCalls = 0;
	S.stats.faults++;
	rerouteStranded();
	rebuildPicks();
}

int maybeBreak(Hiss *e)
{
	static const double MUL[4] = { 1, 0.5, 1, 2 };   /* (slumpen av, lugn, normal, kaos; av ger aldrig fel) */
	if (e->mode != M_NORMAL || e->hold) return 0;
	if (!e->breakNext)
	{
		if (S.incLevel == 0 || !S.power || S.fire.finns) return 0;
		if (s_rng(DR_) >= FAULT_K * MUL[S.incLevel] * tempo_slitage() * e->wear * e->wear) return 0;
	}
	breakDown(e, e->stormFault ? FEL_VAJER_STORM : (int)s_pick(DR_, 6));
	e->stormFault = 0;
	return 1;
}

static int midFloor(Hiss *e) { double fr = e->pos - floor(e->pos); return fr > 0.35 && fr < 0.75 && e->pos > e->minF + 0.6; }

/* spelaren eller slumpen: en hiss som kör eller står öppen går sönder vid nästa stopp (target: den här hissen) */
int triggerFault(Hiss *target)
{
	Hiss *ok[HISSAR], *busy[HISSAR], *e;
	int n = 0, nb = 0, k, inOk = 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *x = &S.elevators[k];
		if (x->mode == M_NORMAL && !x->hold && !x->breakNext) { ok[n++] = x; if (x == target) inOk = 1; }
	}
	if (!n) return 0;
	for (k = 0; k < n; k++) if (ok[k]->npass || ok[k]->ncarCalls) busy[nb++] = ok[k];
	e = target && inOk ? target : nb ? busy[s_pick(DR_, nb)] : ok[s_pick(DR_, n)];
	if (target && e->npass && s_rng(DR_) < TRAP_CHANCE) { e->trapNext = 1; return 1; }
	if (e->state == H_DOORS && e->door >= 1 && ((e->stops >> e->floor) & 1)) breakDown(e, (int)s_pick(DR_, 6));
	else e->breakNext = 1;
	return 1;
}

/* slumpen: kylfläkten hakar upp sig och motorn i en hiss som kör mycket blir het */
int triggerHeat(Hiss *target)
{
	Hiss *ok[HISSAR], *busy[HISSAR], *e;
	int n = 0, nb = 0, k, inOk = 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *x = &S.elevators[k];
		if (x->mode == M_NORMAL && !x->hot && !x->hold) { ok[n++] = x; if (x == target) inOk = 1; }
	}
	if (!n) return 0;
	for (k = 0; k < n; k++) if (ok[k]->npass || ok[k]->ncarCalls) busy[nb++] = ok[k];
	e = target && inOk ? target : nb ? busy[s_pick(DR_, nb)] : ok[s_pick(DR_, n)];
	if (e->heat < 1.05) e->heat = 1.05;
	return 1;
}

/* ---------- linbrott ---------- */
#define FALL_G 3.2
#define CLIMB_T 4.0
#define CLIMB_FLOOR 1.5
static const double CABLE_H[2] = { 3, 5 };
void foremanFor(Hiss *e, double at);
int cableCandidate(Hiss *e) { return e->mode == M_NORMAL && !e->hold && !e->indep && !e->facade && !e->snapNext; }
int snapDue(Hiss *e) { return e->snapNext && e->mode == M_NORMAL && e->state == H_MOVING && midFloor(e); }

/* linorna går av: korgen börjar falla (snapStep tar över tills fångapparaten griper) */
void snapCable(Hiss *e)
{
	double stopAt;
	e->snapNext = 0; e->breakNext = 0; e->stormFault = 0;
	bounceBoarders(e);
	setMode(e, M_SNAPPED);
	e->hold = 0; e->parkTarget = SAKNAS; e->target = SAKNAS; e->targetKind = T_INGEN; e->ncarCalls = 0;
	e->state = H_MOVING; e->dir = -1; e->v = 0; e->door = 0; e->doorPhase = D_INGEN;
	stopAt = floor(e->pos) - 1 + s_rand(DR_, 0.4, 0.6);
	if (stopAt < e->minF + 0.3) stopAt = floor(e->pos) + s_rand(DR_, 0.12, 0.25);
	memset(&e->snap, 0, sizeof(e->snap));
	e->snap.finns = 1; e->snap.ph = SN_FALL; e->snap.t0 = S.t; e->snap.stopAt = stopAt; e->snap.n = e->npass;
	S.stats.cables++;
	rerouteStranded();
	rebuildPicks();
	incidentStarted();
	foremanFor(e, S.t + 25);
}

/* spelaren eller slumpen: linorna i en hiss går av – i den här hissen på nästa åktur (target), annars i en som kör nu */
int triggerCable(Hiss *target)
{
	Hiss *ok[HISSAR], *now[HISSAR], *busy[HISSAR], *e;
	int n = 0, nn = 0, nb = 0, k;
	if (target) { if (!cableCandidate(target)) return 0; target->snapNext = 1; return 1; }
	for (k = 0; k < HISSAR; k++) if (cableCandidate(&S.elevators[k])) ok[n++] = &S.elevators[k];
	if (!n) return 0;
	for (k = 0; k < n; k++) if (ok[k]->state == H_MOVING && midFloor(ok[k])) { now[nn++] = ok[k]; if (ok[k]->npass) busy[nb++] = ok[k]; }
	if (nn) { snapCable(nb ? busy[s_pick(DR_, nb)] : now[s_pick(DR_, nn)]); return 1; }
	e = ok[s_pick(DR_, n)]; e->snapNext = 1;
	return 1;
}

static double carRoof(Hiss *e) { return e->pos + (e->deck2 ? 1 : 0) + K_CAR_H / K_FLOOR_H; }

static void caught(Hiss *e)
{
	double roof;
	int f, i, best = SAKNAS, mx = SAKNAS;
	e->pos = e->snap.stopAt; e->v = 0; e->dir = 0; e->state = H_IDLE; e->floor = (int)floor(e->pos + 1e-6);
	e->snap.ph = SN_TRAPPED; e->snap.caughtT = S.t;
	roof = carRoof(e);
	for (f = 0; f < V_FLOORS; f++)
	{
		if (!((e->serves >> f) & 1)) continue;
		if (mx == SAKNAS || f > mx) mx = f;
		if (f >= roof - 0.05 && (best == SAKNAS || f < best)) best = f;
	}
	e->snap.exitF = best != SAKNAS ? best : mx;
	e->snap.climb = CLIMB_T + CLIMB_FLOOR * (e->snap.exitF - roof - 1 > 0 ? e->snap.exitF - roof - 1 : 0);
	for (i = 0; i < e->npass; i++) { e->passengers[i]->mood = 2; e->passengers[i]->trapNoted = 1; }
}

/* fritt fall tills fångapparaten griper; sedan står korgen helt still tills linorna är bytta */
void snapStep(Hiss *e, double dt)
{
	if (!e->snap.finns || e->snap.ph != SN_FALL) { e->v = 0; return; }
	e->v = e->v + FALL_G * dt < K_VMAX ? e->v + FALL_G * dt : K_VMAX;
	e->pos = e->pos - e->v * dt > e->snap.stopAt ? e->pos - e->v * dt : e->snap.stopAt;
	if (e->pos <= e->snap.stopAt + 1e-9) caught(e);
}

/* alla är ute (eller korgen var tom): hissen står avstängd medan linorna byts */
static void cableDown(Hiss *e, Person *t)
{
	int exitF = e->snap.exitF;
	double t0 = e->snap.t0;
	setMode(e, M_BROKEN);
	memset(&e->fault, 0, sizeof(e->fault));
	e->hasFault = 1; e->fault.what = FEL_LINBROTT; e->fault.kind = FEL_LINBROTT; e->fault.t0 = t0;
	e->fault.need = s_rand(DR_, CABLE_H[0], CABLE_H[1]); e->fault.cable = 1; e->fault.exitF = exitF;
	e->snap.finns = 0; e->state = H_IDLE; e->dir = 0; e->v = 0;
	e->ncarCalls = 0; e->parkTarget = SAKNAS;
	S.stats.faults++;
	if (t) { t->workT = 0; t->task = "Byter brlinor"; }
	rebuildPicks();
}

static void trappedTick(Hiss *e, double dt)
{
	int i;
	if (!e->npass && e->snap.ph == SN_TRAPPED && S.t > e->snap.caughtT) { cableDown(e, 0); return; }
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		p->trapT = (DEF(p->trapT) && p->trapT ? p->trapT : 0) + dt; S.stats.trappedSec += dt;
	}
}

/* vem som tas ut härnäst: förtur, sedan den som har suttit fast längst, sedan lägst id */
static Person *nextOut(Hiss *e);
Person *nextOutPublic(Hiss *e) { return nextOut(e); }
static Person *nextOut(Hiss *e)
{
	Person *b = 0;
	int i;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		double tp, tb;
		if (!b) { b = p; continue; }
		tp = DEF(p->trapT) ? p->trapT : 0; tb = DEF(b->trapT) ? b->trapT : 0;
		if (prio(p) != prio(b)) { if (prio(p) > prio(b)) b = p; continue; }
		if (tp != tb) { if (tp > tb) b = p; continue; }
		if (p->id < b->id) b = p;
	}
	return b;
}

/* teknikern är på plats ovanför korgen: öppnar takluckan och tar ut en i taget */
static void evacStep(Hiss *e, Person *t)
{
	Person *p;
	if (e->snap.ph == SN_FALL) return;
	if (e->snap.ph == SN_TRAPPED) { e->snap.ph = SN_EVAC; e->snap.nextOut = S.t + e->snap.climb; return; }
	if (S.t < e->snap.nextOut) return;
	p = nextOut(e);
	if (p)
	{
		if (p->role == ROLL_HISSTEKNIKER) { p->offDuty = 1; p->job = SAKNAS; p->goal = p->exitFloor; p->leaving = 1; }
		exitOne(e, p, e->snap.exitF);
		e->snap.out++; e->snap.nextOut = S.t + e->snap.climb;
	}
	if (!e->npass) cableDown(e, t);
}
int trapDue(Hiss *e) { return e->trapNext && e->mode == M_NORMAL && e->state == H_MOVING && midFloor(e) && e->npass > 0; }

/* korgen tvärstannar mellan två våningar: passagerarna sitter kvar tills teknikern har lagat hissen */
void trapBreak(Hiss *e)
{
	static const int TRAP_FAULTS[3] = { FEL_KORT, FEL_BROMS, FEL_DORR };
	int what = TRAP_FAULTS[s_pick(DR_, 3)];
	e->trapNext = 0; e->breakNext = 0;
	bounceBoarders(e);
	setMode(e, M_BROKEN); e->hold = 0; e->parkTarget = SAKNAS; e->target = SAKNAS; e->targetKind = T_INGEN; e->v = 0; e->dir = 0; e->state = H_IDLE;
	e->floor = (int)jsround(e->pos); e->ncarCalls = 0;
	memset(&e->fault, 0, sizeof(e->fault));
	e->hasFault = 1; e->fault.what = what; e->fault.kind = what; e->fault.t0 = S.t;
	e->fault.need = s_rand(DR_, FEL_NEED[what][0], FEL_NEED[what][1]);
	e->fault.trapped = 1; e->fault.n = e->npass; e->fault.nextTalk = S.t + s_rand(DR_, 2, 4);
	S.stats.faults++;
	rerouteStranded();
	rebuildPicks();
}

void trappedTalk(Hiss *e);
static void stuckTick(Hiss *e, double dt)
{
	int i;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		p->trapT = (DEF(p->trapT) ? p->trapT : 0) + dt; S.stats.trappedSec += dt;
		p->mood = p->trapT > 25 ? 2 : p->trapT > 8 ? 1 : 0;
	}
	if (S.t >= e->fault.nextTalk) { e->fault.nextTalk = S.t + s_rand(DR_, 6, 10); trappedTalk(e); }
}

static double powerKw(double kg, double rated, double v, int dir)
{
	double lift;
	if (!v || !dir) return 0;
	lift = (kg - K_BALANCE * rated) * sgn(dir) * 9.81 * v * K_FLOOR_M / 1000;
	return MOVE_KW + (lift > 0 ? lift / MOTOR_EFF : lift * REGEN);
}

static void energyTick(Hiss *e, double dt)
{
	double kg = cabinKg(e), standby, run, fan;
	e->kw = e->state == H_MOVING && e->mode != M_SNAPPED ? powerKw(kg, e->ratedKg, e->v, e->dir) : 0;
	standby = (e->sleep || e->mode == M_DEAD || !S.power ? SLEEP_KW : STANDBY_KW) * dt * time_scale(hour()) / 3600;
	run = e->kw * dt / 3600;
	fan = e->fan ? FAN_KW * dt / 3600 : 0;
	e->kwh += standby + run + fan;
	S.stats.energy += standby + run + fan; S.stats.energyRun += run;
	if (run < 0) S.stats.regen -= run;
}

static void wearTick(Hiss *e)
{
	double stops = e->trips - e->wearTrips, dist = e->distance - e->wearDist;
	if (!stops && !dist) return;
	e->wear += (stops * WEAR_STOP + dist * WEAR_FLOOR * (1 + cabinKg(e) / e->ratedKg)) * tempo_slitage();
	e->wearTrips = e->trips; e->wearDist = e->distance;
}

static void heatTick(Hiss *e, double dt)
{
	double t = S.weatherTemp - 15;
	e->heat += (e->kw > 0 ? e->kw : 0) * dt * 0.0004;
	e->heat -= e->heat * dt / (e->fan ? FAN_TAU : HEAT_TAU * (1 + (t > 0 ? t : 0) * 0.03));
	if (!e->hot && e->heat >= 1 && e->mode == M_NORMAL) { e->hot = 1; e->hotT0 = S.t; S.stats.heatStops++; }
	else if (e->hot && e->heat < COOL_AT) { e->hot = 0; incidentOver(INC_HEAT); }
	if (e->fan && !e->hot && e->heat < 0.25) e->fan = 0;
}

/* ---------- teknikern ---------- */
#define SERVICE_AT 0.2
#define EXTRA_QUEUE 2
#define CALL_T 6.0

static void crankTick(Hiss *e, double dt);
static int trappedIn(Person *p)
{
	return p->state == P_RIDE && p->car && (p->car->mode == M_SNAPPED || (p->car->mode == M_BROKEN && p->car->hasFault && p->car->fault.trapped));
}
static int techOnDuty(Person *p) { return p->role == ROLL_HISSTEKNIKER && !p->dead && !p->offDuty && !trappedIn(p); }
static int hasJob(Person *p) { return p->job != SAKNAS; }
/* våningen teknikern ska till: där korgen står (panoramahissen: hemvåningen; linbrott: ovanför korgtaket) */
static int jobFloor(Hiss *e)
{
	if (e->mode == M_SNAPPED) return e->snap.exitF;
	if (e->mode == M_BROKEN) return e->fault.cable ? e->fault.exitF : e->fault.pano ? e->home : e->floor;
	return e->home;
}
static int trapping(Hiss *e)
{
	return e->npass > 0 && !(e->hasFault && e->fault.pano)
		&& ((e->mode == M_SNAPPED && e->snap.ph != SN_FALL) || (e->mode == M_BROKEN && e->hasFault && e->fault.trapped));
}

void startFan(Hiss *e) { if (!e || e->fan) return; e->fan = 1; }
void orderService(Hiss *e) { if (!e || e->serviceAsap || e->mode != M_NORMAL) return; e->serviceAsap = 1; }

static int nightWindow(double h) { return h >= 21 && h < 27; }

/* nästa jobb för teknikern p (0 = vem som helst): instängda först, sedan övriga fel (äldst först), beställd service,
 * och på natten (med nattservice) den mest slitna */
static Hiss *chooseJob(Person *p)
{
	int k, i;
	Hiss *best = 0;
	/* linbrott med folk instängda går före allt annat (först fångat, först räddat) */
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->mode != M_SNAPPED || e->snap.ph == SN_FALL || !((e->techId == SAKNAS || (p && e->techId == p->id)) && !inFireZone(jobFloor(e)))) continue;
		if (!best || e->snap.t0 < best->snap.t0) best = e;
	}
	if (best) return best;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->mode != M_BROKEN || !((e->techId == SAKNAS || (p && e->techId == p->id)) && !inFireZone(jobFloor(e)))) continue;
		if (!best || (trapping(e) && !trapping(best)) || (trapping(e) == trapping(best) && e->fault.t0 < best->fault.t0)) best = e;
	}
	if (best) return best;
	if (p && p->extra) return 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->serviceAsap && e->mode == M_NORMAL && (e->techId == SAKNAS || (p && e->techId == p->id)) && !inFireZone(jobFloor(e)))
			return S.power && !S.fire.finns ? e : 0;
	}
	if (S.maint != 1 || !nightWindow(hour()) || S.fire.finns || !S.power) return 0;
	{
		int heavy = 0;
		for (i = 0; i < S.npeople; i++)
		{
			Person *q = S.people[i];
			if (q->cargo.kind && q->cargo.kg >= 22 && q->state != P_AWAY) heavy = 1;
		}
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			if (e->mode != M_NORMAL || e->wear < SERVICE_AT || (e->freight && heavy) || !(e->techId == SAKNAS || (p && e->techId == p->id))) continue;
			if (!best || e->wear > best->wear) best = e;
		}
	}
	return best;
}

static void callTech(void) { S.techCallAt = S.t + s_rand(DR_, 8, 15); }

void techNextPublic(Person *p, Nasta *n)
{
	Hiss *e;
	int k;
	if (p->offDuty) { n->ok = 1; n->f = p->exitFloor; n->why = 0; n->leaving = -1; return; }
	if (p->job != SAKNAS)
	{
		e = &S.elevators[p->job];
		/* (jobbet ligger i brandzonen: det får vänta tills branden är släckt – arbetet sparas) */
		if (inFireZone(jobFloor(e)))
		{
			if (e->hasFault) { e->fault.done = p->workT; e->fault.harDone = 1; }
			e->techId = SAKNAS; p->job = SAKNAS; p->workT = 0;
		}
		else if (e->mode == M_BROKEN || e->mode == M_SNAPPED || e->hold) { n->ok = 1; n->f = jobFloor(e); n->why = p->task; n->leaving = 0; return; }
		p->job = SAKNAS;
	}
	e = chooseJob(p);
	if (!e) { n->ok = 1; n->f = p->exitFloor; n->why = 0; n->leaving = -1; return; }
	p->job = e->id; e->techId = p->id; p->workT = e->hasFault && e->fault.harDone && e->fault.done ? e->fault.done : 0;
	if (e->mode == M_SNAPPED) p->task = "Rddar instängda";
	else if (e->mode == M_BROKEN) p->task = e->fault.cable ? "Byter brlinor" : "Lagar";
	else
	{
		e->hold = 1;
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *twin = &S.elevators[k];
			if (twin != e && twin->group == e->group && twin->sleep) { twin->sleep = 0; twin->sleepT = 0; break; }
		}
		p->task = "Service";
		rerouteStranded();
	}
	n->ok = 1; n->f = jobFloor(e); n->why = p->task; n->leaving = 0;
}

/* arbetsledaren från hissjouren: kommer andra gången samma dag som en extra tekniker rings in (och vid linbrott) */
static const Utseende STIG = { 0xffdbb8, 0xffd23f, 0x2b2f45, 0xe8e8e8, 0xffe14d, 2, 3, 0, 1 };
void foremanFor(Hiss *e, double at)
{
	int i;
	if (S.foreman.finns) return;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->role == ROLL_ARBETSLEDARE && !S.people[i]->dead) return;
	S.foreman.finns = 1; S.foreman.car = e->id; S.foreman.at = at;
}
void foremanNextPublic(Person *p, Nasta *n)
{
	Hiss *e = &S.elevators[(int)p->watch];
	if (e->mode != M_SNAPPED && e->mode != M_BROKEN) { n->ok = 1; n->f = p->exitFloor; n->why = 0; n->leaving = -1; return; }
	n->ok = 1; n->f = jobFloor(e); n->why = 0; n->leaving = 0;
}
static void foremanTick(void)
{
	Hiss *e;
	if (!S.foreman.finns || S.t < S.foreman.at || S.fire.finns) return;
	S.foreman.finns = 0;
	e = &S.elevators[S.foreman.car];
	if (e->mode != M_SNAPPED && e->mode != M_BROKEN) return;
	spawnStaffOpt(ROLL_ARBETSLEDARE, 0, e->id, &STIG, "Stig");
}

static int queuedFaults(Hiss **ut)
{
	int k, n = 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if ((e->mode == M_BROKEN || (e->mode == M_SNAPPED && e->snap.ph != SN_FALL)) && e->techId == SAKNAS) ut[n++] = e;
	}
	return n;
}

static void callExtra(Person *t, Hiss **queued, int n)
{
	S.techCall.finns = 1; S.techCall.by = t->id; S.techCall.t0 = S.t; S.techCall.until = S.t + CALL_T; S.techCall.n = n;
	S.extraAt = S.t + CALL_T + s_rand(DR_, 12, 20);
	S.stats.extraTechs++;
	if (S.stats.extraTechs == 2) foremanFor(queued[0], S.extraAt + 6);
}

static void workTick(Person *t, double dt)
{
	Hiss *e;
	if (!hasJob(t)) return;
	e = &S.elevators[t->job];
	if (t->state == P_OFFICE && t->floor != jobFloor(e) && 1 < t->timer) t->timer = 1;
	if (t->state != P_OFFICE || t->floor != jobFloor(e)) return;
	if (e->hasFault && e->fault.crank.finns) return;   /* (vevar ner korgen för hand – lagningen får vänta) */
	if (e->hasFault && e->fault.pano && e->fault.trapped) return;   /* (panoramahissen: räddningstjänsten först) */
	if (e->mode == M_NORMAL && e->hold)
	{
		if (e->homeT < 0.5 || e->npass || e->reserved) return;
		setMode(e, M_SERVICE); e->sleep = 0; e->floor = e->home; e->state = H_DOORS; e->doorPhase = D_OPEN; e->dir = 0;
		e->serviceNeed = s_rand(DR_, 0.3, 0.5) * 3600 / time_scale(hour());
		return;
	}
	if (e->mode == M_SNAPPED) { evacStep(e, t); return; }
	if (e->mode != M_BROKEN && e->mode != M_SERVICE) return;
	t->workT += e->hasFault && e->fault.cable ? dt * time_scale(hour()) / 3600 : dt;
	if (t->workT < (e->mode == M_BROKEN ? e->fault.need : e->serviceNeed)) return;
	if (e->mode == M_BROKEN && e->fault.cable)
	{
		S.stats.repairs++; S.stats.downSec += S.t - e->fault.t0;
		e->wear = 0.05;   /* nya linor och en genomgång av hela hissen */
		incidentOver(INC_CABLE);
		e->hasFault = 0; e->dir = -1;   /* korgen står mellan två våningar: kör ner till närmaste stopp */
	}
	else if (e->mode == M_BROKEN)
	{
		int i;
		if (e->fault.trapped) { for (i = 0; i < e->npass; i++) e->passengers[i]->trapT = 0; incidentOver(INC_FAULT); }
		S.stats.repairs++; S.stats.downSec += S.t - e->fault.t0;
		e->wear = e->wear * 0.8 > 0.1 ? e->wear * 0.8 : 0.1;
		e->hasFault = 0;
	}
	else
	{
		S.stats.serviced++; if (e->serviceAsap) S.stats.serviceOrdered++;
		e->wear = 0.05; e->serviceAsap = 0;
	}
	e->hold = 0; e->techId = SAKNAS;
	restoreElevator(e);
	t->job = SAKNAS; t->workT = 0; t->timer = s_rand(DR_, 1, 3);
}

static void techTick(double dt)
{
	Person *crew[16];
	Hiss *queued[HISSAR], *waiting = 0;
	int nc = 0, i, k, ledig = 0;
	foremanTick();
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role != ROLL_HISSTEKNIKER || !trappedIn(p) || p->offDuty) continue;
		p->offDuty = 1;
		if (!hasJob(p)) continue;
		{
			Hiss *cur = &S.elevators[p->job];
			if (cur->hasFault) { cur->fault.done = p->workT; cur->fault.harDone = 1; }
		}
		p->job = SAKNAS; p->workT = 0;
	}
	for (i = 0; i < S.npeople; i++) if (techOnDuty(S.people[i]) && nc < 16) crew[nc++] = S.people[i];
	for (k = 0; k < HISSAR; k++) if (trapping(&S.elevators[k]) && S.elevators[k].techId == SAKNAS) { waiting = &S.elevators[k]; break; }
	for (i = 0; i < nc; i++) if (!hasJob(crew[i])) ledig = 1;
	if (waiting && !ledig)
		for (i = 0; i < nc; i++)
		{
			Person *t = crew[i];
			Hiss *cur = &S.elevators[t->job];
			if (trapping(cur)) continue;
			if (cur->hasFault) { cur->fault.done = t->workT; cur->fault.harDone = 1; }
			t->job = SAKNAS; t->workT = 0;
			if (t->state == P_OFFICE && 0.5 < t->timer) t->timer = 0.5;
			break;
		}
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		Person *owner = 0;
		if (e->techId == SAKNAS) continue;
		for (i = 0; i < nc; i++) if (crew[i]->id == e->techId) { owner = crew[i]; break; }
		if (!owner || owner->job != e->id)
		{
			e->techId = SAKNAS;
			if (e->hold && e->mode == M_NORMAL) e->hold = 0;
			else if (e->mode == M_SERVICE) { e->hold = 0; restoreElevator(e); }
		}
	}
	/* brand: hissjouren kommer bara för dem som sitter fast utanför brandzonen */
	if (!nc && !DEF(S.techCallAt) && S.fire.finns)
		for (k = 0; k < HISSAR; k++) if (trapping(&S.elevators[k]) && !inFireZone(jobFloor(&S.elevators[k]))) { callTech(); break; }
	if (!nc && !DEF(S.techCallAt) && !S.fire.finns)
	{
		int broken = 0, asap = 0, snapped = 0;
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			if (e->mode == M_SNAPPED && e->snap.ph != SN_FALL) snapped = 1;
			if (e->mode == M_BROKEN) broken = 1;
			if (e->serviceAsap) asap = 1;
		}
		if (snapped) callTech();
		else if (broken) callTech();
		else if (asap && chooseJob(0)) callTech();
		else if (chooseJob(0)) callTech();
	}
	if (!nc && DEF(S.techCallAt) && S.t >= S.techCallAt) { S.techCallAt = UNDEF; if (chooseJob(0)) spawnStaff(ROLL_HISSTEKNIKER, 0); }
	if (S.techCall.finns && S.t >= S.techCall.until) S.techCall.finns = 0;
	if (nc == 1 && !S.techCall.finns && !DEF(S.extraAt) && !S.fire.finns && hasJob(crew[0]) && !crew[0]->extra)
	{
		int nq = queuedFaults(queued), trap = 0;
		for (i = 0; i < nq; i++) if (trapping(queued[i])) trap = 1;
		if (nq >= EXTRA_QUEUE || trap) callExtra(crew[0], queued, nq);
	}
	if (DEF(S.extraAt) && S.t >= S.extraAt)
	{
		S.extraAt = UNDEF;
		if (!S.fire.finns && queuedFaults(queued)) spawnStaff(ROLL_HISSTEKNIKER, 1);
	}
	for (i = 0; i < S.npeople; i++) if (techOnDuty(S.people[i])) workTick(S.people[i], dt);
}

void serviceTick(double dt)
{
	int k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		wearTick(e);
		energyTick(e, dt);
		heatTick(e, dt);
		if (e->state == H_DOORS && e->doorPhase == D_OPEN) levelTick(e); else if (e->state != H_DOORS) e->level = 0;
		if (e->mode == M_SNAPPED && e->snap.ph != SN_FALL) trappedTick(e, dt);
		if ((e->mode == M_BROKEN || e->mode == M_SERVICE) && !(e->hasFault && (e->fault.cable || e->fault.trapped || e->fault.pano)) && e->door < 1)
			e->door = e->door + dt / K_DOOR_T < 1 ? e->door + dt / K_DOOR_T : 1;
		if (e->mode == M_BROKEN && e->hasFault && e->fault.trapped) stuckTick(e, dt);
		if (e->mode == M_BROKEN && e->hasFault && e->fault.crank.finns) crankTick(e, dt);
		if (e->hold && e->mode == M_NORMAL && e->state == H_IDLE && !e->npass && !e->ncarCalls && jsround(e->pos) != e->home) e->parkTarget = e->home;
		e->homeT = e->hold && e->mode == M_NORMAL && e->state == H_IDLE && fabs(e->pos - e->home) < 1e-6 ? e->homeT + dt : 0;
	}
	techTick(dt);
}

/* ---------- brandlarm medan folk sitter fast: teknikern vevar ner korgen för hand ---------- */
/* teknikern t vevar ner korgen hen står vid till närmaste våning nedanför och släpper ut de instängda (1 = pågår) */
int crankDown(Person *t, int fire)
{
	Hiss *e;
	if (!hasJob(t)) return 0;
	e = &S.elevators[t->job];
	if (e->mode != M_BROKEN || !e->hasFault || !e->fault.trapped || e->fault.pano || !e->npass || t->state != P_OFFICE || t->floor != jobFloor(e)) return 0;
	if (!e->fault.crank.finns)
	{
		int f, below = SAKNAS, near = SAKNAS;
		for (f = 0; f < V_FLOORS; f++)
		{
			if (!((e->stops >> f) & 1)) continue;
			if (f <= e->pos + 1e-6 && (below == SAKNAS || f > below)) below = f;
			if (near == SAKNAS || fabs(f - e->pos) < fabs(near - e->pos)) near = f;
		}
		e->fault.crank.finns = 1; e->fault.crank.to = below != SAKNAS ? below : near; e->fault.crank.by = t->id;
		e->fault.crank.open = 0; e->fault.crank.fire = (char)fire;
	}
	return 1;
}
int fireCrank(Person *t) { return crankDown(t, 1); }

static void crankTick(Hiss *e, double dt)
{
	Person *t = 0;
	int i;
	if (!e->fault.crank.open)
	{
		if (moveTo(e, e->fault.crank.to, 0.3, dt)) { e->fault.crank.open = 1; e->floor = e->fault.crank.to; e->dir = 0; e->state = H_DOORS; e->doorPhase = D_OPENING; }
		return;
	}
	e->door = e->door + dt / K_DOOR_T < 1 ? e->door + dt / K_DOOR_T : 1;
	if (e->door < 1) return;
	e->doorPhase = D_OPEN;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->id == e->fault.crank.by && !S.people[i]->dead) { t = S.people[i]; break; }
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		if (inFireZone(e->floor) || inFireZone(p->goal)) { p->evac = 1; p->evacFrom = p->goal; p->goal = evacFloor(p); p->leaving = 1; }
	}
	exitAll(e, e->floor);
	e->fault.trapped = 0;
	if (e->fault.crank.fire) incidentOver(INC_FAULT);
	e->fault.crank.finns = 0;
	if (t && t->state == P_OFFICE && t->timer > 0.3) t->timer = 0.3;
	rerouteStranded();
}

/* ---------- vädret ---------- */
void weatherReset(void)
{
	double temp = (double)jsround(s_rand(VA_, -18, 24)), c = (2 - temp) / 18;
	S.weatherTemp = temp;
	S.weatherCold = c < 0 ? 0 : c > 1 ? 1 : c;
	S.storm.finns = 0;
}

/* ---------- stormen ---------- */
#define STORM_FAULT_K 0.3
int startStorm(void)
{
	double len, peak, strikeAt = UNDEF;
	if (S.storm.finns) return 0;
	len = s_rand(VA_, 50, 75);
	/* ibland slår blixten ner i ställverket mitt i stormen och strömmen går */
	peak = s_rand(VA_, 0.85, 1);
	if (s_rng(VA_) < 0.35) strikeAt = S.t + len * s_rand(VA_, 0.35, 0.6);
	S.storm.finns = 1; S.storm.t0 = S.t; S.storm.len = len; S.storm.peak = peak; S.storm.mode = SM_NONE; S.storm.faults = 0;
	S.storm.strikeAt = strikeAt; S.storm.struck = UNDEF;
	return 1;
}
void setStormMode(int m) { if (S.storm.finns && S.storm.mode != m) S.storm.mode = m; }

void stormTick(double dt)
{
	double w;
	int k;
	if (!S.storm.finns) return;
	w = windAt();
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		int lock = e->facade && S.storm.mode == SM_SWAY && w > 0.45;
		double x;
		if (lock != !!e->windLock)
		{
			e->windLock = (char)lock;
			if (lock && !e->npass && !e->ncarCalls) e->parkTarget = e->home;
		}
		if (e->windLock && e->mode == M_NORMAL && e->state == H_IDLE && !e->npass && !e->ncarCalls && jsround(e->pos) != e->home) e->parkTarget = e->home;
		x = exposure(e);
		if (S.storm.mode == SM_NONE && x > 0 && w > 0.55 && e->state == H_MOVING && e->mode == M_NORMAL && !e->breakNext && S.power)
			if (s_rng(VA_) < STORM_FAULT_K * x * (w - 0.4) * dt)
			{
				e->breakNext = 1; e->stormFault = 1; S.storm.faults++; S.stats.stormFaults++;
			}
	}
	if (DEF(S.storm.strikeAt) && !(DEF(S.storm.struck) && S.storm.struck) && S.t >= S.storm.strikeAt)
	{
		S.storm.struck = S.t;
		if (S.power) startOutage();   /* (orsaken: blixten – bara för efterspelets text) */
	}
	if (S.t - S.storm.t0 >= S.storm.len)
	{
		incidentOver(INC_STORM);
		for (k = 0; k < HISSAR; k++) S.elevators[k].windLock = 0;
		S.storm.finns = 0;
	}
}
