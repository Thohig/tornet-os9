/*
 * Hissarna (elevators.js): rörelse, dörrar, av- och påstigning, trängsel och överlast.
 *
 * Det som körs en lugn dag är porterat rad för rad. Incidenternas lägen (brandåterkallning, nödsänkning,
 * linbrott, flyttlass, nödläget när Hiss-O-Matic kraschat) kommer i steg 4 och är markerade STEG 4.
 */
#include <math.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

int trapDue(Hiss *e);
void trapBreak(Hiss *e);

static Strom *H_;                         /* stream('hissar') */
#define HISS_RNG() s_rng(H_)
#define HISS_RAND(a, b) s_rand(H_, a, b)

void hissar_init(void) { if (!H_) H_ = strom("hissar"); }

double shaftCX(int i) { return hissdata[i].shaftX + 52; /* shaftX + SHAFT_W / 2 */ }

/* ---------- carCalls: ett Set i insättningsordning ---------- */
int carCallsHas(Hiss *e, int f)
{
	int i;
	for (i = 0; i < e->ncarCalls; i++) if (e->carCalls[i] == f) return 1;
	return 0;
}
void carCallsAdd(Hiss *e, int f) { if (!carCallsHas(e, f)) e->carCalls[e->ncarCalls++] = f; }
void carCallsDelete(Hiss *e, int f)
{
	int i;
	for (i = 0; i < e->ncarCalls; i++)
		if (e->carCalls[i] == f)
		{
			memmove(&e->carCalls[i], &e->carCalls[i + 1], (e->ncarCalls - i - 1) * sizeof(int));
			e->ncarCalls--;
			return;
		}
}

static int har(unsigned long mask, int f) { return f >= 0 && f < 32 && ((mask >> f) & 1); }

int posOf(Hiss *e, int f) { return e->deck2 && har(e->upper, f) ? f - 1 : f; }
int deckOf(Hiss *e, int f) { return e->deck2 && har(e->upper, f) ? 1 : 0; }
static int deckFloor(Hiss *e, Person *p, int f) { return e->deck2 && p->deck == 1 ? f + 1 : f; }

void makeElevator(Hiss *e, int i)
{
	const Hissdata *d = &hissdata[i];
	int k;
	memset(e, 0, sizeof(*e));
	e->id = i; e->def = d; e->name = d->namn;
	e->pos = d->startF; e->v = 0; e->dir = 0;
	for (k = 0; k < d->nserves; k++) e->serves |= 1UL << d->serves[k];
	for (k = 0; k < d->nstops; k++) e->stops |= 1UL << d->stops[k];
	for (k = 0; k < d->nupper; k++) e->upper |= 1UL << d->upper[k];
	e->deck2 = (char)d->deck2; e->minF = d->minF; e->maxF = d->maxF; e->home = d->home; e->group = d->grupp; e->ratedKg = d->ratedKg;
	e->freight = (char)d->freight; e->express = (char)d->express; e->facade = (char)d->facade; e->terraceF = d->terraceF;
	e->state = H_IDLE; e->doorPhase = D_INGEN; e->dwellNeed = K_DWELL; e->floor = (int)e->pos;
	e->parkTarget = SAKNAS; e->target = SAKNAS; e->targetKind = T_INGEN;
	e->mode = M_NORMAL; e->techId = SAKNAS;
	e->cap = d->deck2 ? (int)K_CAP * 2 : (int)K_CAP;
	e->stumbleNoted = UNDEF;
	/* (valfria fält som är undefined i JS: jämförs med e.trips och ska då aldrig vara lika) */
	e->heldTrip = e->politeTrip = e->skipTrip = e->closeTrip = -1;
}

/* Hinner hissen stanna på våning f? */
static int canBrakeTo(Hiss *e, int f)
{
	double ahead;
	if (e->state != H_MOVING || !e->dir) return 1;
	ahead = (f - e->pos) * e->dir;
	return ahead <= 0 || ahead >= (e->v * e->v) / (2 * K_ACC) + e->v * (1.0 / 30) * 2 + 0.01;
}

/* toppfarten just nu: svajläget i storm (STEG 4) och en varm motor sänker den */
static double vmaxOf(Hiss *e) { return K_VMAX * windMul(e) * heatMul(e); }
static void recallStep(Hiss *e, double dt);
static void rescueStep(Hiss *e, double dt);

static int shouldStop(Hiss *e, int g, int d)
{
	if (!har(e->stops, g)) return 0;
	if (!allowedPos(e, g) && !(e->zoneLock && g == e->minF)) return 0;
	if (crashRun(e)) return sweepStop(e, g) && (carCallsHas(e, g) || !isFull(e));   /* nödläget stannar på varje våning */
	if (carCallsHas(e, g)) return 1;
	if (isFull(e)) return 0;
	if (assignedTo(e, g, d)) return 1;
	if (assignedTo(e, g, -d))
	{
		int s[64], n = stopFloors(e, s), i;
		for (i = 0; i < n; i++) if ((s[i] - g) * d > 0) return 0;
		return 1;
	}
	return 0;
}

/* Hissen kan inte hämta fler: de den skulle hämta får en ny hiss (keep = behålls) */
static void releaseCallsKeep(Hiss *e, const char *why, int (*keep)(Person *))
{
	int i, n = 0, calls;
	if (!why) why = "";
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state == P_WAIT && p->assigned == e->id && !(keep && keep(p)))
		{
			p->assigned = SAKNAS; n++;
			pev(p, "Hiss {0} {1} \320 systemet letar en ny hiss \214t mig", e->name, why);
		}
	}
	calls = releaseCarCalls(e);   /* (hallanropen i KNAPPAR går tillbaka till gruppen) */
	if (n > 1) logg(LOGG_MOVE, e->id, -1, "{0} {1} \320 sl\212pper {2} h\212mtningar", e->name, why, taltext(n));
	else if (n) logg(LOGG_MOVE, e->id, -1, "{0} {1} \320 sl\212pper en h\212mtning", e->name, why);
	if (n || calls) rebuildPicks();
}
void releaseCallsWhy(Hiss *e, const char *why) { releaseCallsKeep(e, why, 0); }

/* ---------- framme på en våning ---------- */
static void arrive(Hiss *e, int f)
{
	int d = e->dir, up, dn;
	e->carCallStop = (char)carCallsHas(e, f);
	e->pos = f; e->v = 0; e->floor = f; carCallsDelete(e, f);
	up = assignedTo(e, f, 1); dn = assignedTo(e, f, -1);
	if (d == 0) d = up ? 1 : dn ? -1 : 0;
	else if (!assignedTo(e, f, d) && !aheadOf(e, f, d)) d = (assignedTo(e, f, -d) || aheadOf(e, f, -d)) ? -d : 0;
	if (crashRun(e)) { d = sweepDir(e, f); crashStop(); }
	e->dir = d;
	if (buttonsMode()) answerCalls(e, f);
	e->state = H_DOORS; e->doorPhase = D_OPENING; e->dwell = 0; e->dwellNeed = K_DWELL;
	e->lastOff = 0; e->lastOn = 0; e->trips++; e->target = SAKNAS;
	heatOnStop(e); levelStart(e);
	{
		int i;
		for (i = 0; i < e->npass; i++)
		{
			Person *p = e->passengers[i];
			if (posOf(e, p->dest) != f) pev(p, "Hiss {0} stannar p\214 {1} (inte mitt m\214l)", e->name, vaning_et(deckFloor(e, p, f)));
		}
	}
}

/* brandzon: passagerare som klev på efter spärren och ska in i zonen släpps av vid hissens säkra våning */
static int zoneReroute(Hiss *e, int f)
{
	int sf = safeFloor(e), drop = sf != SAKNAS ? sf : e->minF, here = 0, i;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		int pd = deckFloor(e, p, drop);
		if (allowedDest(e, p) || p->dest == pd) continue;
		carCallsDelete(e, posOf(e, p->dest)); p->viaStairs = 1; p->dest = pd; carCallsAdd(e, drop);
		if (drop == f) here = 1;
	}
	return here;
}

static void idleEval(Hiss *e, double dt)
{
	int f = (int)jsround(e->pos), full, up, dn, s[64], n, i, near;
	e->pos = f; e->v = 0; e->target = SAKNAS;
	if (S.fire.finns && S.fire.mode == FM_ZONE && zoneReroute(e, f)) { arrive(e, f); return; }
	if (crashRun(e)) { e->idleTime = 0; e->parkTarget = SAKNAS; e->dir = sweepDir(e, f); if (e->dir) e->state = H_MOVING; return; }
	full = isFull(e);
	up = !full && assignedTo(e, f, 1);
	dn = !full && assignedTo(e, f, -1);
	if ((up || dn) && (e->dir == 0 || assignedTo(e, f, e->dir) || !aheadOf(e, f, e->dir))) { arrive(e, f); return; }
	n = stopFloors(e, s);
	if (n == 0)
	{
		if (S.fire.finns && S.fire.mode == FM_ZONE && !allowedPos(e, f))
		{
			int sf = safeFloor(e), drop = sf != SAKNAS ? sf : e->minF;
			if (f != drop) e->parkTarget = drop;
		}
		if (e->parkTarget == f) e->parkTarget = SAKNAS;
		if (e->parkTarget == SAKNAS) { e->dir = 0; e->idleTime += dt; maybePark(e); }
		if (e->parkTarget != SAKNAS && e->parkTarget != f) { e->dir = sgn(e->parkTarget - f); e->state = H_MOVING; }
		return;
	}
	e->idleTime = 0;
	if (e->dir != 0 && aheadOf(e, f, e->dir)) { e->state = H_MOVING; return; }
	if (e->dir != 0 && aheadOf(e, f, -e->dir))
	{
		logg(LOGG_MOVE, e->id, -1, "{0} v\212nder {1} \320 inga fler m\214l {2}", e->name, -e->dir > 0 ? "^" : "v", e->dir > 0 ? "^" : "v");
		e->dir = -e->dir; e->state = H_MOVING; return;
	}
	near = s[0];
	for (i = 1; i < n; i++) if (fabs((double)(s[i] - f)) < fabs((double)(near - f))) near = s[i];
	e->dir = sgn(near - f) ? sgn(near - f) : 1;
	e->state = H_MOVING;
}

static void moveStep(Hiss *e, double dt)
{
	int d = e->dir, startF, noStops, committed, g, target = SAKNAS, kind = T_HALT, s[64];
	double brake, slack, dist, vAllow, step, vm;
	if (d == 0) { e->state = H_IDLE; return; }
	brake = (e->v * e->v) / (2 * K_ACC);
	slack = e->v * dt * 2 + 0.01;
	startF = d > 0 ? (int)ceil(e->pos - 1e-6) : (int)floor(e->pos + 1e-6);
	noStops = stopFloors(e, s) == 0;
	committed = e->targetKind == T_STOP && e->target != SAKNAS
		&& (e->target - e->pos) * d > -1e-6 && shouldStop(e, e->target, d);
	for (g = startF; g >= e->minF && g <= e->maxF; g += d)
	{
		if (committed && (g - e->target) * d >= 0) { target = e->target; kind = T_STOP; break; }
		if ((g - e->pos) * d < brake - slack) continue;
		if (shouldStop(e, g, d)) { target = g; kind = T_STOP; break; }
		if (noStops && e->parkTarget == g) { target = g; kind = T_PARK; break; }
	}
	if (target == SAKNAS)
	{
		for (g = startF; g >= e->minF && g <= e->maxF; g += d)
			if ((g - e->pos) * d >= brake - slack) { target = g; break; }
		if (target == SAKNAS) target = d > 0 ? e->maxF : e->minF;
	}
	e->target = target; e->targetKind = kind;
	dist = (target - e->pos) * d;
	if (dist < 0) dist = 0;
	vAllow = sqrt(2 * K_ACC * dist);
	vm = vmaxOf(e);
	e->v = e->v + K_ACC * dt;
	if (vm < e->v) e->v = vm;
	if (vAllow < e->v) e->v = vAllow;
	step = e->v * dt;
	if (step >= dist || dist < 0.002)
	{
		e->pos = target; e->v = 0; e->distance += dist;
		if (kind == T_STOP) arrive(e, target);
		else
		{
			if (kind == T_PARK) e->parkTarget = SAKNAS;
			e->state = H_IDLE;
		}
	}
	else { e->pos += step * d; e->distance += step; }
}

/* ---------- av och på ---------- */
static double exitPassenger(Hiss *e, Person *p, int f)
{
	double ride = S.t - p->rideStart;
	p->floor = f; p->car = 0; p->assigned = SAKNAS; p->mood = 0; p->angryNoted = 0; p->trapT = 0; p->trapNoted = 0;
	p->x = shaftCX(e->id) + HISS_RAND(-8, 8); p->face = -1;
	p->totalRide += ride;
	return ride;
}

/* lastens namn i texterna (cargo.name) */
void last_namn(Person *p, const char *namn)
{
	p->cargo.namnKind = p->cargo.kind;
	strncpy(p->cargo.namn, namn, sizeof(p->cargo.namn) - 1); p->cargo.namn[sizeof(p->cargo.namn) - 1] = 0;
}
static const char *lastNamn(Person *p)
{
	if (p->cargo.kind && p->cargo.namnKind == p->cargo.kind && p->cargo.namn[0]) return p->cargo.namn;
	switch (p->cargo.kind)
	{
	case LAST_PORTFOLJ: return "portf\232lj";
	case LAST_RYGGSACK: return "ryggs\212ck";
	case LAST_RESVASKA: return "resv\212ska";
	case LAST_STADVAGN: return "st\212dvagn";
	case LAST_VERKTYGSLADA: return "verktygsl\214da";
	case LAST_SERVICEVASKA: return "servicev\212ska";
	case LAST_PUDEL: return "nyklippt pudel";
	case LAST_RAGGIG: return "raggig pudel";
	case LAST_PIZZA: return "pizzakartonger";
	case LAST_BALLONGER: return "ballonger";
	case LAST_TARTA: return "t\214rta";
	case LAST_MOBEL: return p->cargo.figur;
	case LAST_FILTAR: return "flyttfiltar";
	case LAST_PAKET: return "paketk\212rra";
	case LAST_VASKA: return "akutv\212ska";
	case LAST_BAR: case LAST_BARP: return "b\214r";
	case LAST_GULD: return "guldtackor";
	}
	return 0;
}
const char *last_text(Person *p) { return lastNamn(p); }
static const char *pil(int d) { return d > 0 ? "upp\214t" : d < 0 ? "ned\214t" : ""; }

static void unload(Hiss *e, int f)
{
	Person *ut[64];
	int nut = 0, i, k = 0;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		if (posOf(e, p->dest) == f) ut[nut++] = p; else e->passengers[k++] = p;
	}
	e->npass = k;
	for (i = 0; i < nut; i++)
	{
		Person *p = ut[i];
		double ride = exitPassenger(e, p, p->dest);
		p->trips++; p->offCar = e->id; p->offAt = p->floor;
		S.stats.rideSum += ride; S.stats.rideN++; S.stats.served++;
		if (e->deck2 && p->deck == 1) { S.stats.upperDeck++; p->fromUpper = 1; }
		pev(p, "Kliver av hiss {0} p\214 {1}{2} \341 \214kte {3}s", e->name, vaning_et(p->floor), e->deck2 ? (p->deck ? " (\232vre d\212cket)" : " (nedre d\212cket)") : "", taltext(jsround(ride)));
		logg(LOGG_PERSON, -1, p->id, "{0} kliver av {1} p\214 {2}", pnamn(p), e->name, vaning_et(p->floor));
		maybeStumble(e, p);
		if (p->viaStairs) { Text t = Tx("Forts\212tter till {0} via trapporna", vaning_et(p->goal)); p->viaStairs = 0; toStairs(p, T_str(&t)); continue; }
		arriveOnFloor(p);
	}
	e->lastOff = nut;
	e->dwellNeed = K_DWELL + nut * 0.18;
}

/* hissteknikern på väg till ett jobb (går före kön) */
static int onCall(Person *p) { return p->role == ROLL_HISSTEKNIKER && p->job != SAKNAS; }

static int deckFull(Hiss *e, Person *p)
{
	int i, n = 0, deck;
	if (!e->deck2) return 0;
	deck = har(e->upper, p->floor) ? 1 : 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *q = S.people[i];
		if (q->car == e && (q->state == P_RIDE || q->state == P_BOARDING) && q->deck == deck) n++;
	}
	return n >= K_CAP;
}

/* stabil sortering av de väntande: teknikern på väg till ett jobb först, sedan den som väntat längst */
static int fore(Person *a, Person *b)
{
	int ca = onCall(a), cb = onCall(b);
	if (ca != cb) return ca > cb;
	return a->waitStart < b->waitStart;
}

static void load(Hiss *e, int f)
{
	Person *waiting[MAXFOLK];
	int nw = 0, i, j, boarded = 0, sweep = crashRun(e), buttons = buttonsMode(), any = buttons || sweep;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state == P_WAIT && (p->floor == f || (e->deck2 && p->floor == f + 1 && har(e->upper, p->floor)))) waiting[nw++] = p;
	}
	/* insättningssortering är stabil, som Array.prototype.sort i V8 */
	for (i = 1; i < nw; i++)
	{
		Person *x = waiting[i];
		for (j = i; j > 0 && fore(x, waiting[j - 1]); j--) waiting[j] = waiting[j - 1];
		waiting[j] = x;
	}
	for (i = 0; i < nw; i++)
	{
		Person *p = waiting[i];
		double n, w;
		int room;
		/* KNAPPAR: man kliver på vilken hiss som helst i sin grupp som öppnar åt rätt håll; i nödläget på vilken hiss
		 * som helst som går hela vägen och öppnar åt rätt håll */
		{
			int mine = sweep && !keyed(p) ? legsCoverPublic(e, p->floor, p->dest) && allowedDest(e, p) && elevatorAllows(e->def, p)
				: buttons && !keyed(p) ? p->bank == e->group && legsCoverPublic(e, p->floor, p->dest) && allowedDest(e, p) && !e->vipLock && !e->indep
				: p->assigned == e->id;
			if (mine && any && dogBlocks(p)) continue;
			if (!mine)
			{
				if (any && !keyed(p)) continue;
				if (p->assigned != SAKNAS && p->seenBy[e->id] != e->trips + 1) { p->seenBy[e->id] = e->trips + 1; pev(p, "Hiss {0} \232ppnar \320 men jag ska ta {1}", e->name, S.elevators[p->assigned].name); }
				continue;
			}
		}
		if (e->dir != 0 && p->dir != e->dir)
		{
			if (p->seenBy[e->id] != e->trips + 1) { p->seenBy[e->id] = e->trips + 1; pev(p, "Min hiss {0} \232ppnade men ska {1} f\232rst \320 v\212ntar kvar", e->name, pil(e->dir)); }
			continue;
		}
		if (p->kickedE == e->id && p->kickedTrip == e->trips) continue;
		if (p->crowdSkipE == e->id && p->crowdSkipTrip == e->trips) continue;
		n = (double)(e->npass + e->reserved) * K_CAP / e->cap;
		room = p->space + (S.strategy == STRAT_PEAK && S.peakMode ? 2 : 0);
		if (!keyed(p) && !onCall(p) && n >= room && S.t - p->waitStart < 20 && !slotsFull(e))
		{
			p->crowdSkipE = e->id; p->crowdSkipTrip = e->trips; S.stats.crowdSkips++; e->skipTrip = e->trips;
			pev(p, "Hiss {0} ser tr\214ng ut ({1} personer) \320 v\212ntar hellre p\214 n\212sta", e->name, taltext(e->npass + e->reserved));
			if (!buttons) { p->assigned = SAKNAS; p->avoid = e->id; rebuildPicks(); }
			continue;
		}
		if (slotsFull(e) || loadKg(e) >= e->ratedKg || deckFull(e, p)) { e->fullFlash = 1.2; continue; }
		if (e->dir == 0) e->dir = p->dir;
		p->state = P_BOARDING; p->car = e; p->tx = shaftCX(e->id) + HISS_RAND(-6, 6);
		p->deck = e->deck2 && har(e->upper, p->floor) ? 1 : 0;
		e->reserved++; e->resKg += personKg(p); e->lastOn++; boarded = 1;
		w = S.t - p->waitStart;
		p->lastWait = w; p->totalWait += w;
		S.stats.waitSum += w; S.stats.waitN++; if (w > S.stats.waitMax) S.stats.waitMax = w;
		etaOutcome(p);
		if (p->mood >= 2) S.stats.angry++;
		p->rideStart = S.t;
		pev(p, "Kliver p\214 hiss {0} efter {1}s v\212ntan", e->name, taltext(jsround(w)));
		logg(LOGG_PERSON, -1, p->id, "{0} kliver p\214 {1} (v\212ntat {2}s)", pnamn(p), e->name, taltext(jsround(w)));
	}
	/* KNAPPAR: hissen som står här åt det hållet släcker knappen i hallen */
	if (boarded && buttons && e->dir) { clearCall(e->group, f, e->dir); if (e->deck2) clearCall(e->group, f + 1, e->dir); }
	if (boarded) rebuildPicks();
}

/* STÄNG-knappen: en otålig passagerare trycker (i destinationssystemen är den inte ens kopplad) */
static void closePress(Hiss *e)
{
	int i;
	Person *p = 0;
	if (e->closeTrip == e->trips) return;
	for (i = 0; i < e->npass; i++)
		if (e->passengers[i]->mood >= 1 || e->passengers[i]->quirk == EGEN_GNALL) { p = e->passengers[i]; break; }
	if (!p) return;
	e->closeTrip = e->trips;
	if (HISS_RNG() > 0.35) return;
	S.stats.closePresses++;
	fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 22, "ST\200NG! ST\200NG!", 0xffe14d, 1, 14);
	if (buttonsMode())
	{
		e->dwellNeed = e->dwell + 0.1 > e->dwellNeed - 0.6 ? e->dwell + 0.1 : e->dwellNeed - 0.6;
		pev(p, "Trycker p\214 ST\200NG fem g\214nger \320 d\232rren g\214r igen lite tidigare");
	}
	else pev(p, "Trycker p\214 ST\200NG fem g\214nger \320 knappen \212r inte ens kopplad i det h\212r systemet");
}

static void updateDoors(Hiss *e, double dt)
{
	int f = e->floor;
	if (e->doorPhase == D_OPENING)
	{
		e->door += dt / K_DOOR_T;
		if (e->door > 1) e->door = 1;
		if (e->door >= 1)
		{
			double ph;
			e->doorPhase = D_OPEN; e->dwell = 0; unload(e, f);
			if (maybeBreak(e)) return;
			ph = peakHold(e, f);
			if (ph > e->dwellNeed) e->dwellNeed = ph;
		}
		return;
	}
	if (e->doorPhase == D_OPEN)
	{
		e->dwell += dt;
		if (e->dwell > 0.3) { double a = doorHold(e, f); e->dwellNeed += a + politeHold(e, f); }
		if (e->dwell > 0.6) closePress(e);
		if (e->dwell > 0.25 && !benched(e) && !e->hold) load(e, f);
		if (e->dwell >= e->dwellNeed && e->reserved == 0)
		{
			double cold = f == V_LOBBY ? S.weatherCold : 0;
			e->doorPhase = D_CLOSING;
			e->bounce = 0;
			if (cold > 0 && HISS_RNG() < 0.4 * cold) { e->fightAt = 0.35 + 0.3 * cold; e->fought = 0; } else e->fightAt = -1;
			if (!e->lastOff && !e->lastOn && e->skipTrip != e->trips)
			{
				S.stats.ghostStops++;
				logg(LOGG_MOVE, e->id, -1, "{0} stannade p\214 {1} \320 ingen klev av eller p\214", e->name, vaning_et(f));
			}
		}
		return;
	}
	{
		double slow = f == V_LOBBY ? 1 + 1.5 * S.weatherCold : 1;
		if (e->bounce > 0)
		{
			double k = e->bounce < dt / K_DOOR_T ? e->bounce : dt / K_DOOR_T;
			e->door += k; if (e->door > 1) e->door = 1;
			e->bounce -= k;
			return;
		}
		e->door -= dt / (K_DOOR_T * slow);
		if (e->door < 0) e->door = 0;
		if (e->fightAt > 0 && !e->fought && e->door <= e->fightAt) { e->fought = 1; e->bounce = 0.3; S.stats.doorFights++; logg(LOGG_MOVE, e->id, -1, "{0}: d\232rren tar emot i entr\216n \320 kalldraget trycker (skorstenseffekten)", e->name); fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 26, "FSSSS!", 0xbfeaff, 1.2, 14); }
		if (e->door <= 0) { e->state = H_IDLE; e->doorPhase = D_INGEN; e->idleTime = 0; }
	}
}

void updateElevator(Hiss *e, double dt)
{
	int out;
	e->fullFlash = e->fullFlash - dt > 0 ? e->fullFlash - dt : 0;
	e->overloadFlash = e->overloadFlash - dt > 0 ? e->overloadFlash - dt : 0;
	if (e->mode == M_SNAPPED) { snapStep(e, dt); return; }   /* linbrott: fångapparaten bryr sig inte om strömmen */
	if (!S.power && e->mode != M_RESCUE) { if (e->state == H_MOVING) e->v = 0; return; }   /* strömlös */
	if (e->mode == M_RECALL) { recallStep(e, dt); return; }
	if (e->mode == M_RESCUE) { rescueStep(e, dt); return; }
	if (e->mode == M_LIFT) { liftStep(e, dt); return; }   /* flyttlass från terrassen (takskena.c) */
	if (e->mode != M_NORMAL) return;
	out = outReason(e);
	if (out && out != e->outWas) releaseCallsWhy(e, outText(out));
	e->outWas = out;
	if (e->restartAt && S.t < e->restartAt) { if (e->state == H_MOVING) e->v = 0; return; }
	if (e->state == H_DOORS) { updateDoors(e, dt); return; }
	if (e->state == H_IDLE) { idleEval(e, dt); if (e->state != H_MOVING) return; }
	if (trapDue(e)) { trapBreak(e); return; }
	if (panoDue(e)) { panoStick(e); return; }   /* (panoramahissen fastnar på fasaden – fasad.c) */
	moveStep(e, dt);
	if (snapDue(e)) snapCable(e);
}

/* Överlast: vågen piper och den som klev på sist får kliva av och vänta på nästa hiss */
void kickOff(Hiss *e, Person *p)
{
	int i, k = 0, kvar = 0;
	for (i = 0; i < e->npass; i++) if (e->passengers[i] != p) e->passengers[k++] = e->passengers[i];
	e->npass = k;
	for (i = 0; i < e->npass; i++) if (posOf(e, e->passengers[i]->dest) == posOf(e, p->dest)) kvar = 1;
	if (!kvar) carCallsDelete(e, posOf(e, p->dest));
	S.stats.waitSum -= DEF(p->lastWait) ? p->lastWait : 0; S.stats.waitN--; p->totalWait -= DEF(p->lastWait) ? p->lastWait : 0;
	if (p->mood >= 2) S.stats.angry--;
	S.stats.overloads++;
	p->kickedE = e->id; p->kickedTrip = e->trips; p->avoid = e->id;
	p->car = 0; p->assigned = SAKNAS; p->keepWait = 1;
	p->state = P_TOQUEUE; p->tx = queueSpot(p->floor); p->face = -1;
	e->overloadFlash = 2;
	if (e->dwellNeed - 1 < e->dwell) e->dwell = e->dwellNeed - 1;
	{
		const char *kg = taltext(jsround(loadKg(e) + personKg(p))), *ln = p->cargo.kind ? lastNamn(p) : 0;
		const char *what = ln ? T_in(Tx(" (med {0})", ln)) : "";
		pev(p, "PIIIP! Hiss {0} \212r \232verlastad ({1}/{2} kg) \320 jag f\214r kliva av{3} och v\212nta p\214 n\212sta", e->name, kg, taltext(jsround(e->ratedKg)), what);
		logg(LOGG_ALERT, e->id, p->id, "{0} \232verlastad {1}/{2} kg \320 {3}{4} kliver av", e->name, kg, taltext(jsround(e->ratedKg)), pnamn(p), what);
		fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 30, "BZZT!", 0xff5d52, 1.4, 0);
	}
	rebuildPicks();
}


void releaseCallsKeepPublic(Hiss *e, const char *why, int (*keep)(Person *)) { releaseCallsKeep(e, why, keep); }

void unloadPublic(Hiss *e, int f) { unload(e, f); }
int canBrakeToPublic(Hiss *e, int f) { return canBrakeTo(e, f); }
int deckFloorPublic(Hiss *e, Person *p, int f) { return deckFloor(e, p, f); }
double vmaxOfPublic(Hiss *e) { return vmaxOf(e); }

/* Byter hissens läge; lämnar den normal drift släpps väntande hämtningar */
void setMode(Hiss *e, int m)
{
	int was = e->mode;
	e->mode = m;
	if (m != M_NORMAL && was == M_NORMAL) releaseCallsWhy(e, outTextMode(m));
}

int moveTo(Hiss *e, int target, double vmax, double dt)
{
	int d = sgn(target - e->pos);
	double dist, st, v;
	if (e->v > 0 && e->dir && e->dir != d)
	{
		double np;
		e->v = e->v - K_ACC * dt > 0 ? e->v - K_ACC * dt : 0;
		st = e->v * dt;
		np = e->pos + e->dir * st;
		if (np > e->maxF) np = e->maxF;
		if (np < e->minF) np = e->minF;
		e->distance += fabs(np - e->pos); e->pos = np;
		return 0;
	}
	if (!d) { e->v = 0; return 1; }
	e->dir = d;
	dist = fabs(target - e->pos);
	v = e->v + K_ACC * dt;
	if (vmax < v) v = vmax;
	if (sqrt(2 * K_ACC * dist) < v) v = sqrt(2 * K_ACC * dist);
	e->v = v;
	st = e->v * dt;
	if (st >= dist || dist < 0.002) { e->distance += dist; e->pos = target; e->v = 0; return 1; }
	e->pos += d * st; e->distance += st;
	return 0;
}

void restoreElevator(Hiss *e)
{
	int d = e->dir, i;
	setMode(e, M_NORMAL); e->rs = 0; e->target = SAKNAS; e->targetKind = T_INGEN; e->dir = 0;
	for (i = 0; i < e->npass; i++) carCallsAdd(e, posOf(e, e->passengers[i]->dest));
	if (e->door > 0) { e->state = H_DOORS; e->doorPhase = D_CLOSING; }
	else if (fabs(e->pos - jsround(e->pos)) > 1e-6)
	{
		int i;
		e->dir = d ? d : -1; e->state = H_MOVING;
		for (i = 0; i < e->npass; i++)
			if (!canBrakeTo(e, posOf(e, e->passengers[i]->dest))) pev(e->passengers[i], "Hiss {0} hinner inte bromsa till {1} \320 v\212nder p\214 n\212sta v\214ning", e->name, vaning_et(e->passengers[i]->dest));
	}
	else e->state = H_IDLE;
	/* en hiss som kommer tillbaka mitt under en brandåterkallning återkallas också (utom brandhissen) */
	if (S.fire.finns && S.fire.mode == FM_RECALL && !e->ffCar) recallCar(e);
}

/* brandåterkallning av en hiss: stäng dörrarna och kör hem utan stopp (recallStep tar över) */
void recallCar(Hiss *e)
{
	bounceBoarders(e);
	setMode(e, M_RECALL); e->rs = e->door > 0 ? RS_CLOSE : RS_MOVE; e->parkTarget = SAKNAS;
}

/* ---------- hisslägen vid incidenter ---------- */
static void recallStep(Hiss *e, double dt)
{
	if (e->rs == RS_CLOSE)
	{
		e->state = H_DOORS; e->doorPhase = D_CLOSING;
		e->door = e->door - dt / K_DOOR_T > 0 ? e->door - dt / K_DOOR_T : 0;
		if (e->door <= 0) { e->rs = RS_MOVE; e->state = H_MOVING; }
		return;
	}
	if (e->rs == RS_MOVE)
	{
		e->state = H_MOVING; e->target = e->home; e->targetKind = T_RECALL;
		if (moveTo(e, e->home, vmaxOf(e), dt)) { e->rs = RS_OPEN; e->state = H_DOORS; e->doorPhase = D_OPENING; e->floor = e->home; }
		return;
	}
	if (e->rs == RS_OPEN)
	{
		e->door = e->door + dt / K_DOOR_T < 1 ? e->door + dt / K_DOOR_T : 1;
		if (e->door >= 1)
		{
			e->doorPhase = D_OPEN;
			if (e->npass) { Text t = Tx("Brand\214terkallning \320 alla ut p\214 {0}", vaning_et(e->home)); exitAll(e, e->home, T_str(&t)); }
			setMode(e, M_LOCKED); e->rs = RS_INGEN;
			logg(LOGG_ALERT, e->id, -1, "{0} st\214r avst\212ngd i {1} med \232ppna d\232rrar", e->name, vaning_et(e->home));
		}
	}
}

/* nödsänkning på reservkraft: krypkör till närmaste våning nedanför, öppna, släpp ut alla */
static void rescueStep(Hiss *e, double dt)
{
	if (e->rs == RS_MOVE)
	{
		e->state = H_MOVING; e->target = e->rescueTarget; e->targetKind = T_RESCUE;
		if (moveTo(e, e->rescueTarget, 0.55, dt)) { e->rs = RS_OPEN; e->state = H_DOORS; e->doorPhase = D_OPENING; e->floor = e->rescueTarget; }
		return;
	}
	if (e->rs == RS_OPEN)
	{
		e->door = e->door + dt / K_DOOR_T < 1 ? e->door + dt / K_DOOR_T : 1;
		if (e->door >= 1)
		{
			int n = e->npass;
			e->doorPhase = D_OPEN;
			exitAll(e, e->floor, "R\212ddad ur hissen med reservkraft");
			setMode(e, M_DEAD); e->rs = RS_INGEN;
			if (S.outage.finns) S.outage.busy = SAKNAS;
			logg(LOGG_ALERT, e->id, -1, "{0} n\232ds\212nkt till {1} \320 {2} personer ute", e->name, vaning_et(e->floor), taltext(n));
		}
	}
}

/* folk som är på väg in i en hiss som just stängts av får vänta igen */
void bounceBoarders(Hiss *e)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state == P_BOARDING && p->car == e) { p->state = P_WAIT; p->car = 0; p->assigned = SAKNAS; p->waitStart = S.t; }
	}
	e->reserved = 0; e->resKg = 0;
}

/* en passagerare måste ut på våningen pf innan hen är framme – och går vidare därifrån */
void exitOne(Hiss *e, Person *p, int pf, const char *why)
{
	int i, k = 0;
	for (i = 0; i < e->npass; i++) if (e->passengers[i] != p) e->passengers[k++] = e->passengers[i];
	e->npass = k;
	exitPassenger(e, p, pf);
	if (!why) why = "";
	if (p->goal == pf) { pev(p, "Kliver av hiss {0} p\214 {1}", e->name, vaning_et(pf)); arriveOnFloor(p); return; }
	p->dir = sgn(p->goal - pf);
	if (liftsAvailable() && allowed(pf) && allowed(p->goal)) { setTripDefault(p, p->goal, p->why); pev(p, "{0} \320 st\212ller mig i k\232n igen", why); }
	else { Text t = Tx("{0} \320 tar trapporna", why); toStairs(p, T_str(&t)); }
}

/* alla passagerare måste ut här (fel, brand, ström) */
void exitAll(Hiss *e, int f, const char *why)
{
	Person *ps[64];
	int n = e->npass, i;
	char w[96];
	strncpy(w, why ? why : "", sizeof(w) - 1); w[sizeof(w) - 1] = 0;   /* (why kan ligga i en roterande buffert) */
	memcpy(ps, e->passengers, n * sizeof(Person *));
	e->npass = 0;
	for (i = 0; i < n; i++) exitOne(e, ps[i], deckFloor(e, ps[i], f), w);
	e->ncarCalls = 0;
}
