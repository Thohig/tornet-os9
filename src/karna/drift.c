/*
 * Driften (service.js) och vädret (weather.js) en lugn dag: slitage, energi, motorvärme, nivåfel och
 * snubbel, och dygnets temperatur. Hissfel, tekniker, nattservice, linbrott och stormen kommer i steg 4.
 */
#include <math.h>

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

double windMul(Hiss *e) { (void)e; return 1; /* stormens svajläge: STEG 4 */ }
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

int maybeBreak(Hiss *e)
{
	if (e->mode != M_NORMAL || e->hold) return 0;
	if (!e->breakNext)
	{
		if (S.incLevel == 0 || !S.power) return 0;   /* (slumpen av) */
		/* STEG 4: slitagefelen när slumpen är på */
		return 0;
	}
	/* STEG 4: breakDown */
	return 0;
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
	else if (e->hot && e->heat < COOL_AT) e->hot = 0;   /* (incidentOver: informationsrutan – steg 5) */
	if (e->fan && !e->hot && e->heat < 0.25) e->fan = 0;
}

/* ---------- teknikern ---------- */
static int onDuty(Person *p) { return p->role == ROLL_HISSTEKNIKER && !p->dead && !p->offDuty; /* (instängd själv: STEG 4) */ }
static int jobFloor(Hiss *e) { return e->home; /* (trasig eller linbrott: STEG 4) */ }

void startFan(Hiss *e) { if (!e || e->fan) return; e->fan = 1; }
void orderService(Hiss *e) { if (!e || e->serviceAsap || e->mode != M_NORMAL) return; e->serviceAsap = 1; }

/* nästa jobb för teknikern p (0 = vem som helst): beställd service, eller (med nattservice) den mest slitna */
static Hiss *chooseJob(Person *p)
{
	int k;
	/* (linbrott och trasiga hissar först: STEG 4) */
	if (p && p->extra) return 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->serviceAsap && e->mode == M_NORMAL && (e->techId == SAKNAS || (p && e->techId == p->id)) && !inFireZone(jobFloor(e)))
			return S.power ? e : 0;
	}
	/* (nattservice: S.maint = natt – av en lugn dag) */
	return 0;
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
		if (e->mode == M_BROKEN || e->mode == M_SNAPPED || e->hold) { n->ok = 1; n->f = jobFloor(e); n->why = p->task; n->leaving = 0; return; }
		p->job = SAKNAS;
	}
	e = chooseJob(p);
	if (!e) { n->ok = 1; n->f = p->exitFloor; n->why = 0; n->leaving = -1; return; }
	p->job = e->id; e->techId = p->id; p->workT = 0;
	e->hold = 1;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *twin = &S.elevators[k];
		if (twin != e && twin->group == e->group && twin->sleep) { twin->sleep = 0; twin->sleepT = 0; break; }
	}
	p->task = "Service";
	rerouteStranded();
	n->ok = 1; n->f = jobFloor(e); n->why = p->task; n->leaving = 0;
}

static void workTick(Person *t, double dt)
{
	Hiss *e;
	if (t->job == SAKNAS) return;
	e = &S.elevators[t->job];
	if (t->state == P_OFFICE && t->floor != jobFloor(e) && 1 < t->timer) t->timer = 1;
	if (t->state != P_OFFICE || t->floor != jobFloor(e)) return;
	if (e->mode == M_NORMAL && e->hold)
	{
		if (e->homeT < 0.5 || e->npass || e->reserved) return;
		setMode(e, M_SERVICE); e->sleep = 0; e->floor = e->home; e->state = H_DOORS; e->doorPhase = D_OPEN; e->dir = 0;
		e->serviceNeed = s_rand(DR_, 0.3, 0.5) * 3600 / time_scale(hour());
		return;
	}
	if (e->mode != M_BROKEN && e->mode != M_SERVICE) return;
	t->workT += dt;
	if (t->workT < e->serviceNeed) return;   /* (lagning av fel: STEG 4) */
	S.stats.serviced++; if (e->serviceAsap) S.stats.serviceOrdered++;
	e->wear = 0.05; e->serviceAsap = 0;
	e->hold = 0; e->techId = SAKNAS;
	restoreElevator(e);
	t->job = SAKNAS; t->workT = 0; t->timer = s_rand(DR_, 1, 3);
}

static void techTick(double dt)
{
	Person *crew[16];
	int nc = 0, i, k;
	/* (arbetsledaren, instängda tekniker, linbrott: STEG 4) */
	for (i = 0; i < S.npeople; i++) if (onDuty(S.people[i]) && nc < 16) crew[nc++] = S.people[i];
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
	if (!nc && !DEF(S.techCallAt))
	{
		int asap = 0;
		for (k = 0; k < HISSAR; k++) if (S.elevators[k].serviceAsap) asap = 1;
		if (asap && chooseJob(0)) callTech();
		else if (chooseJob(0)) callTech();
	}
	if (!nc && DEF(S.techCallAt) && S.t >= S.techCallAt) { S.techCallAt = UNDEF; if (chooseJob(0)) spawnStaff(ROLL_HISSTEKNIKER, 0); }
	for (i = 0; i < S.npeople; i++) if (onDuty(S.people[i])) workTick(S.people[i], dt);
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
		/* STEG 4: linbrott och trasiga hissar */
		if ((e->mode == M_BROKEN || e->mode == M_SERVICE) && e->door < 1) e->door = e->door + dt / K_DOOR_T < 1 ? e->door + dt / K_DOOR_T : 1;
		if (e->hold && e->mode == M_NORMAL && e->state == H_IDLE && !e->npass && !e->ncarCalls && jsround(e->pos) != e->home) e->parkTarget = e->home;
		e->homeT = e->hold && e->mode == M_NORMAL && e->state == H_IDLE && fabs(e->pos - e->home) < 1e-6 ? e->homeT + dt : 0;
	}
	techTick(dt);
}

/* ---------- vädret ---------- */
void weatherReset(void)
{
	double temp = (double)jsround(s_rand(VA_, -18, 24)), c = (2 - temp) / 18;
	S.weatherTemp = temp;
	S.weatherCold = c < 0 ? 0 : c > 1 ? 1 : c;
}
void stormTick(double dt) { (void)dt; /* stormen: STEG 4 */ }
