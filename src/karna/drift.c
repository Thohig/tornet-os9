/*
 * Driften (service.js) och vädret (weather.js): slitage, energi, motorvärme, nivåfel och snubbel, hissfel,
 * teknikerna och hissjouren, nattservice, linbrott, nedvevning vid brandlarm, dygnets temperatur och stormen.
 */
#include <math.h>
#include <stdio.h>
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
	long cm;
	if (fabs(e->level) < LEVEL_TOL * 0.45 || e->wear < 0.4 || s_rng(DR_) >= 0.06 * e->wear) return;
	S.stats.stumbles++;
	if (p->mood < 1) p->mood = 1;
	cm = jsround(fabs(e->level) * 100);
	pev(p, "Snubblar p\214 tr\232skeln \320 hiss {0} stod {1} cm {2}!", e->name, taltext(cm), e->level < 0 ? "f\232r l\214gt" : "f\232r h\232gt");
	if (!(S.t - (DEF(e->stumbleNoted) ? e->stumbleNoted : -99) < 40))
	{
		e->stumbleNoted = S.t;
		logg(LOGG_ALERT, e->id, p->id, "{0} snubblade p\214 tr\232skeln i {1} (niv\214fel {2} cm, slitage {3} %)", pnamn(p), e->name, taltext(cm), taltext(jsround(e->wear * 100)));
		fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 30, "OJ!", 0xffe14d, 1.2, 0);
		notis(NOTIS_INFO, Tx("Snubbel i hiss {0}", e->name), Tx("{0} snubblade p\214 tr\232skeln p\214 {1}: korgen stod {2} cm {3}. Linorna i {4} \212r slitna ({5} %) och t\232jer sig n\212r folk kliver p\214 och av.",
			p->name, vaning_et(e->floor), taltext(cm), e->level < 0 ? "f\232r l\214gt" : "f\232r h\232gt", e->name, taltext(jsround(e->wear * 100))), e->floor, e->id);
		notis_knapp(NA_SERVICE, e->id);
	}
}

/* hissfelen: texterna i FAULTS och hur lång tid de tar att laga (FAULT_KIND) */
enum { FEL_DORR, FEL_MOTOR, FEL_KORT, FEL_NIVA, FEL_BROMS, FEL_VAJER, FEL_VAJER_STORM, FEL_LINBROTT };
static const double FEL_NEED[7][2] = { { 10, 16 }, { 18, 26 }, { 6, 10 }, { 12, 18 }, { 16, 24 }, { 14, 20 }, { 14, 20 } };
const char *const FEL_TEXT[8] = { "d\232rrfel \320 d\232rrarna g\214r inte att st\212nga", "motorn \232verhettad", "styrkortet h\212nger sig",
	"niv\214fel \320 korgen stannar oj\212mnt", "bromsen k\212rvar", "vajerlarm", "vajerlarm \320 linorna slog i schaktet i stormen", "linbrott" };
/* felets text (fault.what i JS): panoramahissens hydraulventil har ingen plats i FEL_TEXT */
static const char *felText(Hiss *e) { return e->fault.what >= 0 ? FEL_TEXT[e->fault.what] : "hydraulventilen har l\214st sig \320 korgen h\212nger fast p\214 fasaden"; }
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
	{
		int n = e->npass;
		if (n) { Text t = Tx("Hiss {0} gick s\232nder ({1})", e->name, FEL_TEXT[what]); exitAll(e, e->floor, T_str(&t)); }
		e->ncarCalls = 0;
		S.stats.faults++;
		logg(LOGG_ALERT, e->id, -1, "{0} gick s\232nder p\214 {1}: {2}{3}", e->name, vaning_et(e->floor), FEL_TEXT[what], n ? T_in(Tx(" \320 {0} passagerare kliver ut", taltext(n))) : "");
		fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 30, "KLONK!", 0xff9f1c, 1.6, 0);
	}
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
	if (target && e->npass && s_rng(DR_) < TRAP_CHANCE) { e->trapNext = 1; logg(LOGG_ALERT, e->id, -1, "{0} hackar och gnisslar\311", e->name); return 1; }
	if (e->state == H_DOORS && e->door >= 1 && ((e->stops >> e->floor) & 1)) breakDown(e, (int)s_pick(DR_, 6));
	else { e->breakNext = 1; logg(LOGG_ALERT, e->id, -1, "{0} l\214ter konstigt\311 den g\214r s\232nder vid n\212sta stopp", e->name); }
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
	logg(LOGG_ALERT, e->id, -1, "Kylningen i {0}s maskinrum hakar upp sig \320 motorn blir het", e->name);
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
	{
		int i;
		for (i = 0; i < e->npass; i++) pev(e->passengers[i], "PANG! N\214got small i taket p\214 hiss {0} \320 vi faller!", e->name);
	}
	logg(LOGG_ALERT, e->id, -1, "LINBROTT i {0}! B\212rlinorna gick av \320 korgen faller{1}", e->name, e->npass ? T_in(Tx(" med {0} ombord", taltext(e->npass))) : "");
	fx(shaftCX(e->id), K_FLOOR_Y(e->pos) - K_CAR_H - 30, "PANG!", 0xff2d55, 1.6, 0);
	rerouteStranded();
	rebuildPicks();
	incidentStarted(-1);
	foremanFor(e, S.t + 25);
}

/* spelaren eller slumpen: linorna i en hiss går av – i den här hissen på nästa åktur (target), annars i en som kör nu */
int triggerCable(Hiss *target)
{
	Hiss *ok[HISSAR], *now[HISSAR], *busy[HISSAR], *e;
	int n = 0, nn = 0, nb = 0, k;
	if (target)
	{
		if (!cableCandidate(target)) return 0;
		target->snapNext = 1;
		logg(LOGG_ALERT, target->id, -1, "Linorna i {0} fransar sig \320 de g\214r av p\214 n\212sta \214ktur!", target->name);
		return 1;
	}
	for (k = 0; k < HISSAR; k++) if (cableCandidate(&S.elevators[k])) ok[n++] = &S.elevators[k];
	if (!n) return 0;
	for (k = 0; k < n; k++) if (ok[k]->state == H_MOVING && midFloor(ok[k])) { now[nn++] = ok[k]; if (ok[k]->npass) busy[nb++] = ok[k]; }
	if (nn) { snapCable(nb ? busy[s_pick(DR_, nb)] : now[s_pick(DR_, nn)]); return 1; }
	e = ok[s_pick(DR_, n)]; e->snapNext = 1;
	logg(LOGG_ALERT, e->id, -1, "Det knarrar orov\212ckande i b\212rlinorna p\214 {0}\311", e->name);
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
	fx(shaftCX(e->id), K_FLOOR_Y(e->pos) - K_CAR_H - 30, "GNIIISSCH!", 0xffd23f, 1.6, 0);
	{
		int between = fabs(e->pos - jsround(e->pos)) > 0.05;
		const char *var = between ? T_in(Tx("mellan {0} och {1}", vaning_et((int)floor(e->pos)), vaning_et((int)ceil(e->pos)))) : T_in(Tx("vid {0}", vaning_et(jsround(e->pos))));
		for (i = 0; i < e->npass; i++)
		{
			e->passengers[i]->mood = 2; e->passengers[i]->trapNoted = 1;
			pev(e->passengers[i], "F\214ngapparaten tog tag \320 hiss {0} h\212nger {1}. Vi trycker p\214 larmknappen!", e->name, var);
		}
		logg(LOGG_ALERT, e->id, -1, "F\214ngapparaten i {0} grep \320 korgen st\214r fast {1}{2}", e->name, between ? "mellan tv\214 v\214ningar" : T_in(Tx("vid {0}", vaning_et(jsround(e->pos)))),
			e->npass ? T_in(Tx(", {0} inst\212ngda", taltext(e->npass))) : "");
	}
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
	if (e->snap.n) logg(LOGG_ALERT, e->id, -1, "Alla {0} ute ur {1} efter {2} s \320 hissen st\212ngs av medan linorna byts", taltext(e->snap.n), e->name, taltext(jsround(S.t - t0)));
	if (t) { t->workT = 0; folk_task(t, T_in(Tx("Byter b\212rlinor i hiss {0}", e->name))); pev(t, "Alla \212r ute \320 nu ska nya linor in i schaktet p\214 {0}", e->name); }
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
	if (e->snap.ph == SN_TRAPPED)
	{
		int i;
		e->snap.ph = SN_EVAC; e->snap.nextOut = S.t + e->snap.climb;
		pev(t, "N\232d\232ppnar schaktd\232rren p\214 {0}, kl\212ttrar ner p\214 korgtaket och \232ppnar takluckan", vaning_et(e->snap.exitF));
		logg(LOGG_ALERT, e->id, t->id, "{0} \232ppnar takluckan p\214 {1} \320 utrymningen b\232rjar", pnamn(t), e->name);
		for (i = 0; i < e->npass; i++) pev(e->passengers[i], "Takluckan \232ppnas \320 hissteknikern \212r h\212r!");
		return;
	}
	if (S.t < e->snap.nextOut) return;
	p = nextOut(e);
	if (p)
	{
		if (p->role == ROLL_HISSTEKNIKER) { p->offDuty = 1; p->job = SAKNAS; p->goal = p->exitFloor; p->leaving = 1; }
		{ Text t = Tx("Ute ur hiss {0} genom takluckan", e->name); exitOne(e, p, e->snap.exitF, T_str(&t)); }
		e->snap.out++; e->snap.nextOut = S.t + e->snap.climb;
		pev(p, "Kl\212ttrade ut genom takluckan och uppf\232r stegen till {0} \320 efter {1} s", vaning_et(e->snap.exitF), taltext(jsround(S.t - e->snap.t0)));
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
	{
		int i;
		for (i = 0; i < e->npass; i++) pev(e->passengers[i], "Hiss {0} tv\212rstannade mellan tv\214 v\214ningar \320 vi sitter fast! ({1})", e->name, FEL_TEXT[what]);
	}
	logg(LOGG_ALERT, e->id, -1, "{0} tv\212rstannade mellan tv\214 v\214ningar: {1} \320 {2} sitter fast", e->name, FEL_TEXT[what], taltext(e->npass));
	fx(shaftCX(e->id), K_FLOOR_Y(e->pos) - K_CAR_H - 30, "KLONK!", 0xff9f1c, 1.6, 0);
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
	if (!e->hot && e->heat >= 1 && e->mode == M_NORMAL)
	{
		e->hot = 1; e->hotT0 = S.t; S.stats.heatStops++;
		logg(LOGG_ALERT, e->id, -1, "{0}: motorn \212r \232verhettad \320 \232verhettningsskyddet l\232ser ut, hissen tar inga nya resen\212rer", e->name);
	}
	else if (e->hot && e->heat < COOL_AT)
	{
		e->hot = 0;
		logg(LOGG_ALERT, e->id, -1, "{0}: motorn har svalnat \320 i trafik igen", e->name);
		incidentOverT(INC_HEAT, Tx("{0} har svalnat", e->name), Tx("Motorn var \232verhettad i {0} s{1}. Hissen g\214r i trafik igen.", taltext(jsround(S.t - e->hotT0)),
			e->fan ? " \320 extrafl\212kten kylde den fortare" : ""), -1, e->id);
	}
	if (e->fan && !e->hot && e->heat < 0.25) { e->fan = 0; logg(LOGG_ALERT, e->id, -1, "{0}: extrafl\212kten st\212ngs av", e->name); }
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

void startFan(Hiss *e)
{
	if (!e || e->fan) return;
	e->fan = 1;
	logg(LOGG_ALERT, e->id, -1, "Extrafl\212kten startas i {0}s maskinrum \320 motorn kyls snabbare (drar {1} kW)", e->name, taltext1(FAN_KW));
}
void orderService(Hiss *e)
{
	if (!e || e->serviceAsap || e->mode != M_NORMAL) return;
	e->serviceAsap = 1;
	logg(LOGG_ALERT, e->id, -1, "Service best\212lld f\232r {0} \320 hissteknikern larmas", e->name);
}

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

static void callTech(const char *why) { S.techCallAt = S.t + s_rand(DR_, 8, 15); logg(LOGG_ALERT, -1, -1, "{0} \320 hissteknikern \212r p\214 v\212g", why); }

void techNextPublic(Person *p, Nasta *n)
{
	Hiss *e;
	int k;
	if (p->offDuty) { n->ok = 1; n->f = p->exitFloor; n->why = "Kollegan tar \232ver \320 g\214r hem och vilar"; n->leaving = -1; return; }
	if (p->job != SAKNAS)
	{
		e = &S.elevators[p->job];
		/* (jobbet ligger i brandzonen: det får vänta tills branden är släckt – arbetet sparas) */
		if (inFireZone(jobFloor(e)))
		{
			if (e->hasFault) { e->fault.done = p->workT; e->fault.harDone = 1; }
			e->techId = SAKNAS; p->job = SAKNAS; p->workT = 0;
			pev(p, "Hiss {0} \212r i brandzonen \320 jobbet f\214r v\212nta tills det \212r sl\212ckt", e->name);
		}
		else if (e->mode == M_BROKEN || e->mode == M_SNAPPED || e->hold) { n->ok = 1; n->f = jobFloor(e); n->why = p->task; n->leaving = 0; return; }
		p->job = SAKNAS;
	}
	e = chooseJob(p);
	if (!e) { n->ok = 1; n->f = p->exitFloor; n->why = p->extra ? "K\232n \212r tom \320 \214ker hem igen" : "Inga fler hissjobb \320 \214ker hem"; n->leaving = -1; return; }
	p->job = e->id; e->techId = p->id; p->workT = e->hasFault && e->fault.harDone && e->fault.done ? e->fault.done : 0;
	if (e->mode == M_SNAPPED) folk_task(p, T_in(Tx("R\212ddar {0} inst\212ngda ur hiss {1} (linbrott)", taltext(e->npass), e->name)));
	else if (e->mode == M_BROKEN)
		folk_task(p, e->fault.cable ? T_in(Tx("Byter b\212rlinor i hiss {0}", e->name)) : T_in(Tx("Lagar hiss {0}: {1}", e->name, felText(e))));
	else
	{
		e->hold = 1;
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *twin = &S.elevators[k];
			if (twin != e && twin->group == e->group && twin->sleep)
			{
				twin->sleep = 0; twin->sleepT = 0;
				logg(LOGG_PARK, twin->id, -1, "{0} vaknar \320 {1} ska p\214 service", twin->name, e->name);
				break;
			}
		}
		folk_task(p, e->serviceAsap ? T_in(Tx("Niv\214justering och service p\214 hiss {0}", e->name))
			: T_in(Tx("Nattservice p\214 hiss {0} (slitage {1} %)", e->name, taltext(jsround(e->wear * 100)))));
		logg(LOGG_ALERT, e->id, -1, "{0} tas ur trafik f\232r {1} \320 k\232r hem till {2}", e->name, e->serviceAsap ? "best\212lld service" : "nattservice", vaning_et(e->home));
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
	if (e->mode != M_SNAPPED && e->mode != M_BROKEN) { n->ok = 1; n->f = p->exitFloor; n->why = T_in(Tx("{0} g\214r igen \320 \214ker tillbaka till jouren", e->name)); n->leaving = -1; return; }
	folk_task(p, e->mode == M_SNAPPED ? T_in(Tx("Inspekterar linbrottet i {0}", e->name)) : T_in(Tx("Ser till att {0} blir lagad", e->name)));
	/* (i JS med gemener: `Hissjouren: ${p.task.toLowerCase()}`) */
	n->ok = 1; n->f = jobFloor(e); n->why = T_in(Tx("Hissjouren: {0}", p->task)); n->leaving = 0;
}
static void foremanTick(void)
{
	Hiss *e;
	if (!S.foreman.finns || S.t < S.foreman.at || S.fire.finns) return;
	S.foreman.finns = 0;
	e = &S.elevators[S.foreman.car];
	if (e->mode != M_SNAPPED && e->mode != M_BROKEN) return;
	{
		Person *p = spawnStaffOpt(ROLL_ARBETSLEDARE, 0, e->id, &STIG, "Stig");
		if (p) logg(LOGG_ALERT, e->id, p->id, "{0} fr\214n hissjouren kommer f\232r att titta p\214 {1}", pnamn(p), e->name);
	}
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
	{
		Hiss *stuck = 0;
		char names[96];
		const char *what;
		int i, k = 0;
		names[0] = 0;
		for (i = 0; i < n; i++)
		{
			if (!stuck && trapping(queued[i])) stuck = queued[i];
			k += snprintf(names + k, sizeof(names) - k, "%s%s", i ? ", " : "", queued[i]->name);
			if (k >= (int)sizeof(names)) k = sizeof(names) - 1;
		}
		S.techCall.trapped = stuck ? stuck->id : -1;
		what = stuck ? T_in(Tx("folk sitter fast i {0}", stuck->name)) : T_in(Tx("{0} trasiga hissar st\214r i k\232 ({1})", taltext(n), names));
		pev(t, "Ringer hissjouren: {0} \320 ber om en extra tekniker", what);
		logg(LOGG_ALERT, -1, t->id, "{0} ringer hissjouren \320 {1}, en extra tekniker skickas", pnamn(t), what);
		notis(NOTIS_INFO, Tx("Teknikern ringer in en kollega"), Tx("{0} lagar {1}, men {2}. Hen ringer hissjouren, som skickar en extra tekniker. Kollegan tar de k\232ade hissarna och \214ker hem n\212r k\232n \212r tom.",
			t->name, S.elevators[t->job].name, stuck ? T_in(Tx("folk sitter fast i {0} och kan inte v\212nta", stuck->name)) : T_in(Tx("{0} trasiga hissar till st\214r i k\232 ({1})", taltext(n), names))), -1, -1);
		notis_knapp(NA_PERSON, t->id);
	}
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
		pev(t, "\205ppnar hiss {0} och b\232rjar serva", e->name);
		logg(LOGG_ALERT, e->id, t->id, "{0} servar {1} p\214 {2}", pnamn(t), e->name, vaning_et(e->home));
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
		logg(LOGG_ALERT, e->id, -1, "{0} har nya b\212rlinor efter {1} timmars arbete i schaktet \320 provk\232r och g\214r i trafik igen", e->name, taltext1(e->fault.need));
		pev(t, "Nya linor i hiss {0} \320 provk\232rt och klart", e->name);
		incidentOverT(INC_CABLE, Tx("Nya b\212rlinor i {0}", e->name), Tx("Linbytet efter linbrottet tog {0} speltimmar. Hissen \212r genomg\214ngen fr\214n topp till botten och g\214r i trafik igen.", taltext1(e->fault.need)), -1, e->id);
		e->hasFault = 0; e->dir = -1;   /* korgen står mellan två våningar: kör ner till närmaste stopp */
	}
	else if (e->mode == M_BROKEN)
	{
		int i;
		double down = S.t - e->fault.t0;
		if (e->fault.trapped)
		{
			for (i = 0; i < e->npass; i++)
			{
				pev(e->passengers[i], "Hissen rullar igen \320 efter {0} s mellan tv\214 v\214ningar", taltext(jsround(DEF(e->passengers[i]->trapT) ? e->passengers[i]->trapT : 0)));
				e->passengers[i]->trapT = 0;
			}
			incidentOverT(INC_FAULT, Tx("De inst\212ngda i {0} \212r fria", e->name), Tx("{0} satt fast mellan tv\214 v\214ningar i {1} s tills {2} fick ig\214ng hissen ({3}).",
				taltext(e->fault.n), taltext(jsround(down)), t->name, FEL_TEXT[e->fault.what]), -1, e->id);
		}
		S.stats.repairs++; S.stats.downSec += S.t - e->fault.t0;
		e->wear = e->wear * 0.8 > 0.1 ? e->wear * 0.8 : 0.1;
		logg(LOGG_ALERT, e->id, -1, "{0} \212r lagad efter {1} s ({2})", e->name, taltext(jsround(down)), FEL_TEXT[e->fault.what]);
		pev(t, "Hiss {0} \212r lagad", e->name);
		e->hasFault = 0;
	}
	else
	{
		S.stats.serviced++; if (e->serviceAsap) S.stats.serviceOrdered++;
		logg(LOGG_ALERT, e->id, -1, "Nattservice klar p\214 {0} \320 slitaget {1} % -> 5 %", e->name, taltext(jsround(e->wear * 100)));
		pev(t, "Servicen p\214 hiss {0} \212r klar", e->name);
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
		pev(p, "Sitter sj\212lv fast i hiss {0} \320 ringer hissjouren efter en kollega", p->car->name);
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
			pev(t, "Larm: folk sitter fast i hiss {0} \320 l\212mnar {1} s\214 l\212nge", waiting->name, cur->name);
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
			else if (e->mode == M_SERVICE) { e->hold = 0; restoreElevator(e); logg(LOGG_ALERT, e->id, -1, "{0}: nattservicen avbr\232ts \320 hissen g\214r i trafik igen", e->name); }
		}
	}
	/* brand: hissjouren kommer bara för dem som sitter fast utanför brandzonen */
	if (!nc && !DEF(S.techCallAt) && S.fire.finns)
		for (k = 0; k < HISSAR; k++) if (trapping(&S.elevators[k]) && !inFireZone(jobFloor(&S.elevators[k]))) { callTech("Folk sitter fast i en hiss trots brandlarmet \320 hissjouren larmas"); break; }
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
		if (snapped) callTech("Linbrott \320 hissjouren larmas");
		else if (broken) callTech("Hissjouren larmas");
		else if (asap && chooseJob(0)) callTech("Best\212lld service");
		else if (chooseJob(0)) callTech("Nattservice av slitna hissar");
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
		if (!S.fire.finns && queuedFaults(queued))
		{
			Person *x = spawnStaff(ROLL_HISSTEKNIKER, 1);
			if (x) logg(LOGG_ALERT, -1, x->id, "Extra tekniker {0} \212r p\214 plats \320 tar {1}", pnamn(x), hasJob(x) ? S.elevators[x->job].name : "k\232n");
		}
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
		{
			int to = e->fault.crank.to, i;
			if (fire) pev(t, "Brandlarm! Vevar ner hiss {0} f\232r hand till {1} och sl\212pper ut de inst\212ngda f\232rst", e->name, vaning_et(to));
			else pev(t, "N\214gon har panik i hiss {0} \320 vevar ner den f\232r hand till {1} och sl\212pper ut dem f\232rst", e->name, vaning_et(to));
			if (fire) logg(LOGG_ALERT, e->id, t->id, "Brandlarm: {0} vevar ner {1} f\232r hand till {2} \320 {3} inst\212ngda sl\212pps ut", pnamn(t), e->name, vaning_et(to), taltext(e->npass));
			else logg(LOGG_ALERT, e->id, t->id, "{0} vevar ner {1} f\232r hand till {2} \320 {3} inst\212ngda sl\212pps ut", pnamn(t), e->name, vaning_et(to), taltext(e->npass));
			for (i = 0; i < e->npass; i++) pev(e->passengers[i], "Teknikern vevar ner hissen f\232r hand \320 vi ska ut!");
		}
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
	{
		int n = e->npass;
		double down = S.t - e->fault.t0;
		exitAll(e, e->floor, "Utsl\212ppt ur hissen f\232r hand");
		e->fault.trapped = 0;
		logg(LOGG_ALERT, e->id, -1, "{0} nedvevad till {1} \320 {2} ute", e->name, vaning_et(e->floor), taltext(n));
		if (e->fault.crank.fire)
			incidentOverT(INC_FAULT, Tx("De inst\212ngda i {0} \212r ute", e->name), Tx("{0} satt fast mellan tv\214 v\214ningar i {1} s. N\212r brandlarmet gick vevade {2} ner korgen f\232r hand till {3} och sl\212ppte ut dem. Hissen lagas n\212r branden \212r sl\212ckt.",
				taltext(n), taltext(jsround(down)), t ? t->name : "teknikern", vaning_et(e->floor)), -1, e->id);
		else logg(LOGG_ALERT, e->id, -1, "{0} ute ur {1} \320 {2} lagar hissen nu", taltext(n), e->name, t ? t->name : "teknikern");
	}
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
	logg(LOGG_ALERT, -1, -1, "STORM! Vinden tar i \320 de h\232ga schakten och panoramahissen b\232rjar svaja");
	return 1;
}
/* spelaren: blixten slår ner – pågår en storm direkt, annars drar ett oväder in och slår ner strax */
int strikeNow(void)
{
	if (!S.storm.finns) { if (!startStorm()) return 0; incidentStarted(-1); S.storm.strikeAt = S.t + 4; }
	else if (!DEF(S.storm.struck)) S.storm.strikeAt = S.t + 0.5;
	else return 0;
	logg(LOGG_ALERT, -1, -1, "\201skan mullrar \320 blixten \212r p\214 v\212g");
	return 1;
}
/* spelaren: en kall dag (skorstenseffekten i entrén) eller en värmebölja (motorerna kyls sämre) */
int setWeather(int kall)
{
	double temp = kall ? (double)jsround(s_rand(VA_, -22, -14)) : (double)jsround(s_rand(VA_, 29, 34)), c = (2 - temp) / 18;
	if (S.weatherTemp == temp) return 0;
	S.weatherTemp = temp; S.weatherCold = c < 0 ? 0 : c > 1 ? 1 : c;
	if (kall)
	{
		notis(NOTIS_INFO, Tx("Kall dag: {0} \241C", taltext((long)temp)), Tx("Skorstenseffekten: varm luft stiger i schakten och suger in kall luft genom entr\216n. Hissd\232rrarna p\214 E st\212nger tr\232gt och tar ibland emot."), V_LOBBY, -1);
		logg(LOGG_ALERT, -1, -1, "K\232lden sl\214r till: {0} \241C", taltext((long)temp));
	}
	else
	{
		notis(NOTIS_INFO, Tx("V\212rmeb\232lja: {0} \241C", taltext((long)temp)), Tx("Maskinrummen kyls s\212mre i v\212rmen \320 motorerna blir l\212ttare \232verhettade, och driftchefen startar extrafl\212ktarna tidigare."), -1, -1);
		logg(LOGG_ALERT, -1, -1, "V\212rmeb\232lja: {0} \241C i skuggan", taltext((long)temp));
	}
	return 1;
}
void setStormMode(int m)
{
	if (!S.storm.finns || S.storm.mode == m) return;
	S.storm.mode = m;
	logg(LOGG_ALERT, -1, -1, m == SM_SWAY ? "Svajl\212ge: de h\232ga hissarna k\232r l\214ngsamt, panoramahissen parkerar i entr\216n" : "Stormen: hissarna k\232r som vanligt i full fart");
}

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
			if (lock) logg(LOGG_ALERT, e->id, -1, "{0} st\212ngs f\232r vinden \320 parkerar p\214 {1}", e->name, vaning_et(e->home));
			else logg(LOGG_ALERT, e->id, -1, "{0} \232ppnar igen \320 vinden har mojnat", e->name);
		}
		if (e->windLock && e->mode == M_NORMAL && e->state == H_IDLE && !e->npass && !e->ncarCalls && jsround(e->pos) != e->home) e->parkTarget = e->home;
		x = exposure(e);
		if (S.storm.mode == SM_NONE && x > 0 && w > 0.55 && e->state == H_MOVING && e->mode == M_NORMAL && !e->breakNext && S.power)
			if (s_rng(VA_) < STORM_FAULT_K * x * (w - 0.4) * dt)
			{
				e->breakNext = 1; e->stormFault = 1; S.storm.faults++; S.stats.stormFaults++;
				logg(LOGG_ALERT, e->id, -1, "Linorna i {0}s schakt sl\214r i stormen \320 vajerlarm, hissen g\214r s\232nder vid n\212sta stopp", e->name);
			}
	}
	if (DEF(S.storm.strikeAt) && !(DEF(S.storm.struck) && S.storm.struck) && S.t >= S.storm.strikeAt)
	{
		S.storm.struck = S.t;
		logg(LOGG_ALERT, -1, -1, "Blixten sl\214r ner i st\212llverket \320 str\232mmen g\214r!");
		if (S.power) { startOutage(); S.outage.blixt = 1; }   /* (orsaken: blixten – bara för efterspelets text) */
	}
	if (S.t - S.storm.t0 >= S.storm.len)
	{
		logg(LOGG_ALERT, -1, -1, "Stormen har bedarrat{0}", S.storm.faults ? T_in(Tx(" \341 {0} vajerlarm", taltext(S.storm.faults))) : "");
		incidentOverT(INC_STORM, Tx("Stormen har bedarrat"), Tx("{0}{1}{2}",
			T_in(Tx("Stormen varade {0} s. {1}", taltext(jsround(S.storm.len)), S.storm.faults ? T_in(Tx("Linorna slog i schaktet och gav {0} vajerlarm.", taltext(S.storm.faults))) : "Inga vajerlarm.")),
			S.storm.mode == SM_SWAY ? " Svajl\212get h\232ll de h\232ga hissarna lugna." : "", DEF(S.storm.struck) ? " Blixten slog ut str\232mmen mitt i ov\212dret." : ""), -1, -1);
		for (k = 0; k < HISSAR; k++) S.elevators[k].windLock = 0;
		S.storm.finns = 0;
	}
}
