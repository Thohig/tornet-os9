/*
 * Vattenläckan (leak.js): ett vattenrör spricker, vattnet rinner nedåt en våning i taget och in i schakten som går
 * förbi, tills vaktmästaren har stängt huvudkranen i pannrummet på P1. Driftchefen väljer om hissarna i de blöta
 * schakten står still (stop: e.wetLock) eller kör vidare (run: de kan kortslutas). Folk halkar på blöta golv.
 */
#include <stdio.h>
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

/* kan ett rör spricka på våningen f? (SOURCES i leak.js) */
int leak_kalla(int f)
{
	int src[V_FLOORS * 2], n = sources(src), i;
	for (i = 0; i < n; i++) if (src[i] == f) return 1;
	return 0;
}
int startLeak(void) { return startLeakAt(-1); }
/* f = våningen (-1 = slumpad bland källorna utanför brandzonen) */
int startLeakAt(int f)
{
	int src[V_FLOORS * 2], ok[V_FLOORS * 2], n, no = 0, i, vald;
	if (!leakPossible()) return 0;
	n = sources(src);
	if (f >= 0 && leak_kalla(f) && !inFireZone(f)) vald = f;
	else
	{
		for (i = 0; i < n; i++) if (!inFireZone(src[i])) ok[no++] = src[i];
		if (!no) return 0;
		vald = ok[s_pick(LK_, no)];
	}
	memset(&S.leak, 0, sizeof(S.leak));
	S.leak.finns = 1; S.leak.t0 = S.t; S.leak.src = vald; S.leak.wet[0] = S.leak.src; S.leak.nwet = 1;
	S.leak.nextAt = S.t + SPREAD_S; S.leak.mode = LK_INGEN; S.leak.ph = LK_LEAK; S.leak.jan = -1;
	S.leak.jan = callLeak()->id;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->floor == S.leak.src && p->state == P_OFFICE && !p->role) pev(p, "Ett r\232r har spruckit \320 det forsar ur taket!");
	}
	/* (det gröna vattnet i JS, green: src === LAB, händer aldrig: LAB = floorWith('lab') är -1, se sources. Därför
	 * inga gröna pölar, ingen grön text i loggen, på kortet eller i sammanfattningen) */
	logg(LOGG_ALERT, -1, -1, "Ett vattenr\232r har spruckit p\214 {0}{1} \320 vattnet rinner ned\214t", vaning_et(S.leak.src), "");
	fx(380, 0, "PLASK!", 0x3f7cff, 1.6, 0);
	incidentStarted(S.leak.src);
	noteCars();
	return 1;
}
int setLeakMode(int mode)
{
	if (!S.leak.finns || S.leak.ph != LK_LEAK) return 0;
	if (S.leak.mode == mode) return 1;
	S.leak.mode = mode;
	lockCars();
	logg(LOGG_ALERT, -1, -1, mode == LK_STOP ? "Hissarna i de bl\232ta schakten tas ur drift tills kranen \212r st\212ngd" : "Hissarna i de bl\232ta schakten k\232r vidare");
	return 1;
}

static void shutValve(Person *jan)
{
	int i;
	S.leak.shut = 1; S.leak.shutAt = S.t;
	strncpy(S.leak.who, jan->name, sizeof(S.leak.who) - 1);
	pev(jan, "Huvudkranen \212r st\212ngd \320 nu slutar det rinna");
	logg(LOGG_ALERT, -1, jan->id, "{0} har st\212ngt huvudkranen i pannrummet \320 vattnet slutar rinna ({1} {2} bl\232ta)", pnamn(jan), taltext(S.leak.nwet), S.leak.nwet == 1 ? "v\214ning" : "v\214ningar");
	dutyDone(jan);
	lockCars();
	for (i = 0; i < S.leak.ncars; i++) if (!shorted(S.leak.cars[i])) orderService(&S.elevators[S.leak.cars[i]]);
}
static void finish(void)
{
	const char *how;
	char namn[64];
	int i, k = 0;
	S.leak.ph = LK_DONE;
	lockCars();
	namn[0] = 0;
	for (i = 0; i < S.leak.nshorts; i++) k += snprintf(namn + k, sizeof(namn) - k > 0 ? sizeof(namn) - k : 0, "%s%s", i ? " och " : "", S.elevators[S.leak.shorts[i]].name);
	how = S.leak.mode == LK_STOP ? "Hissarna i de bl\232ta schakten stod still tills kranen var st\212ngd."
		: S.leak.nshorts ? T_in(Tx("Hissarna k\232rde vidare \320 {0} kortsl\232ts.", namn)) : "Hissarna k\232rde vidare utan att n\214got kortsl\232ts.";
	logg(LOGG_ALERT, -1, -1, "Vattenl\212ckan \212r \214tg\212rdad \320 golven har torkat");
	incidentOverT(INC_LEAK, Tx("Vattenl\212ckan \212r \214tg\212rdad"), Tx("{0}{1}{2}",
		T_in(Tx("R\232ret sprack p\214 {0}{1}. Vattnet hann till {2} {3} innan {4} st\212ngde huvudkranen efter {5} s. {6}", vaning_et(S.leak.src), "", taltext(S.leak.nwet),
			S.leak.nwet == 1 ? "v\214ning" : "v\214ningar", S.leak.who[0] ? S.leak.who : "vaktm\212staren", taltext(jsround(S.leak.shutAt - S.leak.t0)), how)),
		S.leak.slips ? T_in(Tx(" {0} halkade p\214 de bl\232ta golven.", taltext(S.leak.slips))) : "",
		S.leak.ncars ? " Teknikern g\214r igenom de bl\232ta schakten." : ""), S.leak.src, -1);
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
		if (low > 0) { S.leak.wet[S.leak.nwet++] = low - 1; logg(LOGG_ALERT, -1, -1, "Vattnet har n\214tt {0}", vaning_et(low - 1)); noteCars(); }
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
			if (s_rng(LK_) < SHORT_K * dt * n)
			{
				S.leak.shorts[S.leak.nshorts++] = e->id;
				logg(LOGG_ALERT, e->id, -1, "Vattnet n\214r styrningen i {0} \320 kortslutning!", e->name);
				triggerFault(e);
			}
		}
	/* folk som går över de blöta golven halkar ibland */
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead || p->dog || !wetHas(p->floor) || (p->state != P_TOQUEUE && p->state != P_EXITING) || S.leak.shut) continue;
		if (s_rng(LK_) < SLIP_K * dt) { S.leak.slips++; S.stats.stumbles++; if (p->mood < 1) p->mood = 1; pev(p, "Halkar p\214 det bl\232ta golvet \320 OJ!"); fx(p->x, 0, "OJ!", 0xffe14d, 1.1, 0); }
	}
}
void leakReset(void) { int k; S.leak.finns = 0; for (k = 0; k < HISSAR; k++) S.elevators[k].wetLock = 0; }

/* driftchefen: stoppa de blöta hissarna, eller chansa en stund när bara en våning är blöt och kön är lång */
#define LEAK_BUSY 12
void leakChiefTick(int on)
{
	int waiting = 0, i;
	if (!S.leak.finns) { beslut_slut("leak"); }
	if (!on || !chef_fri("leak") || !S.leak.finns || S.leak.ph != LK_LEAK || S.leak.shut) return;
	if (S.t - S.leak.t0 < 2) return;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) waiting++;
	if (!har_beslut("leak"))
	{
		if (S.leak.nwet <= 1 && waiting >= LEAK_BUSY && setLeakMode(LK_RUN))
		{
			beslut("leak", INC_LEAK, -1, Tx("Hissarna k\232r vidare tills kranen \212r st\212ngd"), Tx("bara {0} \212r bl\232t och {1} v\212ntar p\214 hiss \320 vi chansar en stund", vaning_et(S.leak.src), taltext(waiting)), Tx("K\232r p\214 \320 Bosse, kranen!"));
		}
		else if (setLeakMode(LK_STOP))
		{
			char cars[40];
			cars[0] = 0;
			for (i = 0; i < S.leak.ncars; i++) { if (i) strcat(cars, ", "); strcat(cars, S.elevators[S.leak.cars[i]].name); }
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
