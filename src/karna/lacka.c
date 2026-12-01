/*
 * Vattenläckan (leak.js): ett vattenrör spricker, vattnet rinner nedåt en våning i taget och in i schakten som går
 * förbi, tills vaktmästaren har stängt huvudkranen i pannrummet på P1. Driftchefen väljer om hissarna i de blöta
 * schakten står still (stop: e.wetLock) eller kör vidare (run: de kan kortslutas). Folk halkar på blöta golv.
 */
#include <string.h>

#include "karna.h"
#include "drift.h"

static Strom *LK_;                        /* stream('vattenläcka') */
void lacka_init(void) { if (!LK_) LK_ = strom("vattenl\344cka"); }

#define SPREAD_S 24.0
#define VALVE_T 5.0
#define DRY_S 45.0
#define SHORT_K 0.006
#define SLIP_K 0.05

void orderService(Hiss *e);

/* våningar där ett rör kan spricka: bostäderna, labbet, Sky Café, kontoren (i den ordningen, utan dubbletter) */
static int sources(int *ut)
{
	int cand[V_FLOORS * 2], nc = 0, off[V_FLOORS], no = officeFloors(off), f, i, j, n = 0;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & TAG_HOME) cand[nc++] = f;
	cand[nc++] = -1;   /* (LAB = floorWith('lab') är -1: labbvåningen har taggen office, inte lab) */
	cand[nc++] = V_CAFE;
	for (i = 0; i < no; i++) if (off[i] > V_LOBBY + 2) cand[nc++] = off[i];
	for (i = 0; i < nc; i++)
	{
		int dup = 0;
		for (j = 0; j < n; j++) if (ut[j] == cand[i]) dup = 1;
		if (!dup && cand[i] >= 0) ut[n++] = cand[i];
	}
	return n;
}

int leakPossible(void) { int s[V_FLOORS * 2]; return !S.leak.finns && sources(s) > 0 && V_DOCK >= 0; }
static int wetHas(int f) { int i; for (i = 0; i < S.leak.nwet; i++) if (S.leak.wet[i] == f) return 1; return 0; }
int wetFloor(int f) { return S.leak.finns && S.leak.ph != LK_DONE && wetHas(f); }
/* hur många blöta våningar hissens schakt går förbi (panoramahissen: inga) */
int wetIn(Hiss *e)
{
	int i, n = 0;
	if (!S.leak.finns || S.leak.ph == LK_DONE || e->facade) return 0;
	for (i = 0; i < S.leak.nwet; i++) if (S.leak.wet[i] >= e->minF && S.leak.wet[i] <= e->maxF) n++;
	return n;
}
static int shorted(int id) { int i; for (i = 0; i < S.leak.nshorts; i++) if (S.leak.shorts[i] == id) return 1; return 0; }

static void noteCars(void)
{
	int k;
	if (!S.leak.finns) return;
	S.leak.ncars = 0;
	for (k = 0; k < HISSAR; k++) if (wetIn(&S.elevators[k]) > 0) S.leak.cars[S.leak.ncars++] = k;
}
static void lockCars(void)
{
	int on = S.leak.finns && S.leak.ph == LK_LEAK && S.leak.mode == LK_STOP && !S.leak.shut, k, changed = 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		int lock = on && wetIn(e) > 0;
		if (!!e->wetLock != lock) { e->wetLock = (char)lock; changed = 1; }
	}
	if (changed) rebuildPicks();
}

static Person *callLeak(void) { return callJanitor(DUTY_LEAK, V_DOCK, K_BOILER_STAND, 0); }

int startLeak(void)
{
	int src[V_FLOORS * 2], ok[V_FLOORS * 2], n, no = 0, i;
	if (!leakPossible()) return 0;
	n = sources(src);
	for (i = 0; i < n; i++) if (!inFireZone(src[i])) ok[no++] = src[i];
	if (!no) return 0;
	memset(&S.leak, 0, sizeof(S.leak));
	S.leak.finns = 1; S.leak.t0 = S.t; S.leak.src = ok[s_pick(LK_, no)]; S.leak.wet[0] = S.leak.src; S.leak.nwet = 1;
	S.leak.nextAt = S.t + SPREAD_S; S.leak.mode = LK_INGEN; S.leak.ph = LK_LEAK; S.leak.jan = -1;
	S.leak.jan = callLeak()->id;
	incidentStarted();
	noteCars();
	return 1;
}
int setLeakMode(int mode)
{
	if (!S.leak.finns || S.leak.ph != LK_LEAK) return 0;
	if (S.leak.mode == mode) return 1;
	S.leak.mode = mode;
	lockCars();
	return 1;
}

static void shutValve(Person *jan)
{
	int i;
	S.leak.shut = 1; S.leak.shutAt = S.t;
	dutyDone(jan);
	lockCars();
	for (i = 0; i < S.leak.ncars; i++) if (!shorted(S.leak.cars[i])) orderService(&S.elevators[S.leak.cars[i]]);
}
static void finish(void)
{
	S.leak.ph = LK_DONE;
	lockCars();
	incidentOver(INC_LEAK);
	S.leak.finns = 0;
}

void leakTick(double dt)
{
	int i, k;
	if (!S.leak.finns) return;
	if (!S.leak.shut && S.t >= S.leak.nextAt)
	{
		int low = S.leak.wet[0];
		for (i = 1; i < S.leak.nwet; i++) if (S.leak.wet[i] < low) low = S.leak.wet[i];
		if (low > 0) { S.leak.wet[S.leak.nwet++] = low - 1; noteCars(); }
		S.leak.nextAt = S.t + SPREAD_S;
	}
	lockCars();
	if (!S.leak.shut)
	{
		Person *jan = personById(S.leak.jan);
		if (!jan || jan->dutyKind != DUTY_LEAK) { jan = callLeak(); S.leak.jan = jan->id; }
		if (onDuty(jan, DUTY_LEAK))
		{
			S.leak.valveT += dt;
			if (S.leak.valveT >= VALVE_T) shutValve(jan);
		}
	}
	else if (S.t >= S.leak.shutAt + DRY_S) { finish(); return; }
	/* kör de blöta hissarna vidare kan vattnet kortsluta styrningen */
	if (!S.leak.shut && S.leak.mode != LK_STOP && S.power)
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			int n = wetIn(e);
			if (e->mode != M_NORMAL || e->state != H_MOVING || shorted(e->id) || !n) continue;
			if (s_rng(LK_) < SHORT_K * dt * n) { S.leak.shorts[S.leak.nshorts++] = e->id; triggerFault(e); }
		}
	/* folk som går över de blöta golven halkar ibland */
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead || p->dog || !wetHas(p->floor) || (p->state != P_TOQUEUE && p->state != P_EXITING) || S.leak.shut) continue;
		if (s_rng(LK_) < SLIP_K * dt) { S.stats.stumbles++; if (p->mood < 1) p->mood = 1; }
	}
}
void leakReset(void) { int k; S.leak.finns = 0; for (k = 0; k < HISSAR; k++) S.elevators[k].wetLock = 0; }

/* driftchefen: stoppa de blöta hissarna, eller chansa en stund när bara en våning är blöt och kön är lång */
#define LEAK_BUSY 12
static char decLeak;
void leakChiefTick(int on)
{
	int waiting = 0, i;
	if (!S.leak.finns) { decLeak = 0; beslut_slut("leak"); }
	if (!on || !S.leak.finns || S.leak.ph != LK_LEAK || S.leak.shut) return;
	if (S.t - S.leak.t0 < 2) return;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) waiting++;
	if (!decLeak)
	{
		if (S.leak.nwet <= 1 && waiting >= LEAK_BUSY && setLeakMode(LK_RUN))
		{
			decLeak = 1;
			beslut("leak", INC_LEAK, -1, Tx("Hissarna k\232r vidare tills kranen \212r st\212ngd"), Tx("bara {0} \212r bl\232t och {1} v\212ntar p\214 hiss \320 vi chansar en stund", vaning_et(S.leak.src), taltext(waiting)), Tx("K\232r p\214 \320 Bosse, kranen!"));
		}
		else if (setLeakMode(LK_STOP))
		{
			char cars[40];
			cars[0] = 0;
			for (i = 0; i < S.leak.ncars; i++) { if (i) strcat(cars, ", "); strcat(cars, S.elevators[S.leak.cars[i]].name); }
			decLeak = 1;
			beslut("leak", INC_LEAK, -1, Tx("Hissarna i de bl\232ta schakten st\214r still"), Tx("vatten i schaktet kan kortsluta styrningen ({0}) \320 folk f\214r ta trappan en stund", cars[0] ? cars : "inga"), Tx("Stoppa de bl\232ta hissarna!"));
		}
		return;
	}
	if (S.leak.mode == LK_RUN && (S.leak.nwet >= 3 || S.leak.nshorts) && setLeakMode(LK_STOP))
	{
		Text skal = S.leak.nshorts ? Tx("{0} har redan kortslutits", S.elevators[S.leak.shorts[0]].name) : Tx("vattnet har n\214tt {0} v\214ningar", taltext(S.leak.nwet));
		beslut("leak", INC_LEAK, -1, Tx("Nu stoppas de bl\232ta hissarna"), skal, Tx("Stopp! Det rinner f\232r mycket."));
	}
}
