/*
 * Destinationsstyrningen (dispatch.js): hämtningarna (e.pick), kostnadsfunktionen, tilldelningen,
 * omfördelningen och parkeringen. Smart är porterad; Rusning och Energisnål har sina grenar här men
 * provas först när de jämförs med JS (steg 4). Summor räknas i samma ordning som i JS, så att flyttalen
 * blir exakt lika.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

static Strom *ST_;                        /* stream('styrning') */

void styrning_init(void) { if (!ST_) ST_ = strom("styrning"); }

#define EST_KG 75.0
#define BOARD_S 0.6
#define ALIGHT_S 0.25

static int har(unsigned long mask, int f) { return f >= 0 && f < 32 && ((mask >> f) & 1); }

int costBased(void) { return S.strategy == STRAT_SMART || S.strategy == STRAT_PEAK || S.strategy == STRAT_ECO; }

/* ---------- hämtningarna ---------- */
static void pickAdd(Hiss *e, int f, int d, int n)
{
	int i;
	d = d > 0 ? 1 : -1;                     /* K(d): 'u' för d > 0, annars 'd' */
	for (i = 0; i < e->npick; i++) if (e->pick[i].f == f && e->pick[i].d == d) { e->pick[i].n += n; return; }
	e->pick[e->npick].f = f; e->pick[e->npick].d = d; e->pick[e->npick].n = n; e->npick++;
}
/* e.pick[k] = 1 (KNAPPAR: ett anrop är en hämtning, hur många som än väntar) */
static void pickSet(Hiss *e, int f, int d)
{
	int i;
	d = d > 0 ? 1 : -1;
	for (i = 0; i < e->npick; i++) if (e->pick[i].f == f && e->pick[i].d == d) { e->pick[i].n = 1; return; }
	pickAdd(e, f, d, 1);
}

void rebuildPicks(void)
{
	int i, k;
	for (k = 0; k < HISSAR; k++) { S.elevators[k].npick = 0; S.elevators[k].pickKg = 0; }
	for (k = 0; k < HISSAR; k++)
		if (S.elevators[k].deck2) { S.elevators[k].deckN[0] = S.elevators[k].deckN[1] = 0; }
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if ((p->state == P_RIDE || p->state == P_BOARDING) && p->car && p->car->deck2) p->car->deckN[p->deck]++;
	}
	for (k = 0; k < HISSAR; k++)
		if (S.elevators[k].deck2)
		{
			S.elevators[k].deckFull[0] = S.elevators[k].deckN[0] >= K_CAP;
			S.elevators[k].deckFull[1] = S.elevators[k].deckN[1] >= K_CAP;
		}
	if (buttonsMode()) callPicks(pickSet);   /* KNAPPAR: hissen vet bara om anropen i hallen */
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		Hiss *e;
		if (p->state != P_WAIT || p->assigned == SAKNAS || (buttonsMode() && !keyed(p))) continue;
		e = &S.elevators[p->assigned];
		if (e->deck2 && e->deckFull[deckOf(e, p->floor)]) continue;
		pickAdd(e, posOf(e, p->floor), p->dir, 1);
		e->pickKg += EST_KG;
	}
}

int assignedTo(Hiss *e, int f, int d)
{
	int i;
	d = d > 0 ? 1 : -1;
	for (i = 0; i < e->npick; i++) if (e->pick[i].f == f && e->pick[i].d == d) return e->pick[i].n > 0;
	return 0;
}

int pickTotal(Hiss *e)
{
	int i, n = 0;
	for (i = 0; i < e->npick; i++) n += e->pick[i].n;
	return n;
}

/* new Set(carCalls) + våningarna i pick, i den ordningen och utan dubbletter */
int stopFloors(Hiss *e, int *ut)
{
	int n = 0, i, k;
	for (i = 0; i < e->ncarCalls; i++) ut[n++] = e->carCalls[i];
	for (i = 0; i < e->npick; i++)
	{
		for (k = 0; k < n && ut[k] != e->pick[i].f; k++) ;
		if (k == n) ut[n++] = e->pick[i].f;
	}
	return n;
}

int aheadOf(Hiss *e, int f, int d)
{
	int s[64], n = stopFloors(e, s), i;
	for (i = 0; i < n; i++) if ((s[i] - f) * d > 0) return 1;
	return 0;
}

double personKg(Person *p) { return p->kg + (p->cargo.kind ? p->cargo.kg : 0); }

double loadKg(Hiss *e)
{
	double kg = e->resKg;
	int i;
	for (i = 0; i < e->npass; i++) kg += personKg(e->passengers[i]);
	return kg;
}

int slotsFull(Hiss *e) { return e->npass + e->reserved >= e->cap; }
int isFull(Hiss *e) { return slotsFull(e) || loadKg(e) >= e->ratedKg * K_FULL_LOAD; }

/* ---------- vem får åka vad ---------- */
static int needsFreight(Person *p) { return p->cargo.kind && p->cargo.kg >= 22; }
static int mayUseFreight(Person *p) { return needsFreight(p) || p->kind == SORT_STAFF || balloonFreight(p); }

int elevatorAllows(const Hissdata *d, Person *p)
{
	if (p->medic || p->mover || (p->robber && !p->caught) || balloonFreight(p)) return d->freight;
	return d->freight ? mayUseFreight(p) && !p->touring : !needsFreight(p);
}

/* går hissen både till personens våning och till målet på samma däck (e.legs)? */
static int legsCover(Hiss *e, int a, int b)
{
	if (har(e->stops, a) && har(e->stops, b)) return 1;
	return e->deck2 && har(e->upper, a) && har(e->upper, b);
}
int legsCoverPublic(Hiss *e, int a, int b) { return legsCover(e, a, b); }

int keyed(Person *p) { return p->vip || p->medic || p->mover || p->ff || p->rescue; }
int prio(Person *p) { return p->vip || p->medic || p->rescue; }

int canTake(Hiss *e, Person *p)
{
	return legsCover(e, p->floor, p->dest) && elevatorAllows(e->def, p) && (!e->indep || p->mover || p->medic || p->ff)
		&& !dogBlocks(p)   /* (sysBlocks: hissarna på den lösa hundens våning) */
		&& (!p->ff || e->ffCar || !ffCarRunning());   /* (brandmännen åker brandhissen när det finns en) */
}
int ffCarRunning(void)
{
	int k;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].ffCar && S.elevators[k].mode == M_NORMAL) return 1;
	return 0;
}

/* ---------- brand: får hissarna köra till våning f? ---------- */
int allowed(int f)
{
	if (!S.fire.finns) return 1;
	if (S.fire.mode == FM_RECALL) return 0;
	if (S.fire.mode == FM_ZONE) return f <= S.fire.floor - 2;
	return 1;
}
/* brandkåren får köra upp till två våningar under branden, även under återkallningen */
int ffAllowed(int f) { return !S.fire.finns || f <= S.fire.floor - 2; }
int allowedFor(Person *p, int f) { return p->ff ? ffAllowed(f) : allowed(f); }
int inFireZone(int f) { return S.fire.finns && f > V_LOBBY && f >= S.fire.floor - 1; }
int allowedPos(Hiss *e, int g) { return (e->ffCar ? ffAllowed(g) : allowed(g)) && (!e->deck2 || allowed(g + 1)); }
/* högsta våning hissen går till som ligger utanför brandzonen (SAKNAS om ingen) */
int safeFloor(Hiss *e)
{
	int f, best = SAKNAS;
	for (f = 0; f < V_FLOORS; f++) if (har(e->stops, f) && allowedPos(e, f) && (best == SAKNAS || f > best)) best = f;
	return best;
}
int allowedDest(Hiss *e, Person *p) { return allowedPos(e, posOf(e, p->dest)); }

/* ---------- tillgänglighet ---------- */
enum { UT_INGEN, UT_MODE, UT_HOT, UT_WIND, UT_OFF, UT_HOLD, UT_LIFTWANT, UT_ZONE, UT_HIJACK, UT_WET };
int outReason(Hiss *e)
{
	if (e->mode != M_NORMAL) return UT_MODE + 100 * e->mode;
	if (e->hot) return UT_HOT;
	if (e->windLock) return UT_WIND;
	if (e->hijack) return UT_HIJACK;   /* (sysOut i registrets ordning: kapad av rånarna, blött schakt) */
	if (e->wetLock) return UT_WET;
	if (e->off) return UT_OFF;
	if (e->hold) return UT_HOLD;
	if (e->liftWant) return UT_LIFTWANT;
	if (e->zoneLock) return UT_ZONE;
	return UT_INGEN;
}
/* hur orsaken skrivs i loggen och i dagböckerna (outText i dispatch.js): "Hiss L1 …" */
const char *outText(int r)
{
	static const char *const MODE[9] = { 0, "kallas ner av brandlarmet", "\212r l\214st (brand)", "n\232ds\212nks", "\212r str\232ml\232s", "k\232r ett flyttlass", "gick s\232nder", "\212r p\214 service", "fick linbrott" };
	if (r >= UT_MODE + 100 && (r - UT_MODE) / 100 < 9) return MODE[(r - UT_MODE) / 100];
	switch (r)
	{
	case UT_HOT: return "har \232verhettad motor";
	case UT_WIND: return "st\212ngs f\232r vinden";
	case UT_OFF: return "\212r ur drift";
	case UT_HOLD: return "ska p\214 service";
	case UT_LIFTWANT: return "ska k\232ra ett flyttlass";
	case UT_ZONE: return "sp\212rras av branden";
	case UT_HIJACK: return "\212r kapad av r\214narna";
	case UT_WET: return "st\214r still \320 det rinner vatten i schaktet";
	}
	return 0;
}
const char *outTextMode(int m) { return m > 0 && m < 9 ? outText(UT_MODE + 100 * m) : 0; }
int benched(Hiss *e) { return e->off || e->windLock || e->hot || e->hijack || e->wetLock; }
static double personCost(Hiss *e, Person *p);
double personCostPublic(Hiss *e, Person *p) { return personCost(e, p); }   /* (panelens kostnadsrad, costLine) */
int operational(Hiss *e) { return S.power && !outReason(e) && !e->sleep; }
int servesNow(Hiss *e, Person *p) { return !outReason(e) && !(e->vipLock && !prio(p)) && canTake(e, p); }
int outLong(Hiss *e) { return e->mode == M_BROKEN || e->mode == M_SNAPPED || e->mode == M_SERVICE || e->hold || benched(e); }

/* ---------- rusningen ---------- */
int trafficMode(double h)
{
	if (h >= 7 && h < 10.3) return RUSH_UPP;
	if (h >= 11.2 && h < 13.4) return RUSH_LUNCH;
	if (h >= 15.8 && h < 18.6) return RUSH_NED;
	return RUSH_INGEN;
}
#define PEAK_HOLD 3.2
int trainNear(void);
int trainAlighting(void);
int trainHere(void);
double trainNextIn(void);
int trainIsDone(void);
/* UPP-läge: en hiss som öppnar i sin hemvåning väntar lite längre så att fler hinner med; vid perrongen väntar
 * den in hela klumpen från tåget */
double peakHold(Hiss *e, int f)
{
	int room;
	if (S.strategy != STRAT_PEAK || S.peakMode != RUSH_UPP || e->dir < 0 || e->freight) return 0;
	room = e->npass + e->reserved < e->cap / 2.0;
	if (f == V_STATION) return room && trainAlighting() ? PEAK_HOLD : 0;
	if (f != e->home) return 0;
	if (har(e->stops, V_STATION) && trainNear()) return 0;
	return room ? PEAK_HOLD : 0;
}
/* UPP-läge: ska den här lediga hissen möta nästa tåg? (en åt gången, och bara när tåget snart är här) */
static int meetTrain(Hiss *e)
{
	int k;
	if (V_STATION < 0 || trainIsDone() || trainHere() || !har(e->stops, V_STATION) || e->freight || e->facade || !(trainNextIn() < 8)) return 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *o = &S.elevators[k];
		if (o != e && (o->parkTarget == V_STATION || (jsround(o->pos) == V_STATION && o->state != H_MOVING))) return 0;
	}
	return 1;
}

/* ---------- lärande parkering ---------- */
static int learnBin(double h) { int b = (int)floor(h - 6); return b < 0 ? 0 : b > 23 ? 23 : b; }
void emptyLearn(void) { memset(S.learnToday, 0, sizeof(S.learnToday)); S.hasLearnToday = 1; }
void learnBlend(void)
{
	int b, f;
	if (!S.hasLearnToday) return;
	for (b = 0; b < 24; b++)
		for (f = 0; f < V_FLOORS; f++)
		{
			double v = S.learnToday[b][f];
			S.learnMem[b][f] = floor((S.hasLearnMem ? (S.learnMem[b][f] + v) / 2 : v) * 10 + 0.5) / 10;
		}
	S.hasLearnMem = 1;
}
static int learnedFloor(Hiss *e, double h)
{
	int b = learnBin(h), b2 = learnBin(h + 1), f, k, best = SAKNAS, s[64];
	double bv = 1.5;
	int covered[V_FLOORS];
	if (!S.hasLearnMem) return SAKNAS;
	memset(covered, 0, sizeof(covered));
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *o = &S.elevators[k];
		if (o == e || o->group != e->group || o->npass || stopFloors(o, s)) continue;
		f = o->parkTarget != SAKNAS ? o->parkTarget : (int)jsround(o->pos);
		if (f >= 0 && f < V_FLOORS) covered[f] = 1;
	}
	for (f = 0; f < V_FLOORS; f++)   /* (e.stops är ett Set i stigande ordning, som stops i BUILDING) */
	{
		double v;
		if (!har(e->stops, f) || covered[f] || !allowedPos(e, f)) continue;
		v = S.learnMem[b][f] + 0.5 * S.learnMem[b2][f];
		if (v > bv) { bv = v; best = f; }
	}
	return best;
}
static double demand(int f, double h)
{
	return S.hasLearnMem ? S.learnMem[learnBin(h)][f] + 0.5 * S.learnMem[learnBin(h + 1)][f] : 0;
}

/* ---------- ETA och kostnad ---------- */
double ecoCost(Hiss *e, Person *p);
static double travelV(double dist, double v) { return dist <= 0.001 ? 0 : dist / v + (v / K_ACC) * 0.5; }
static double etaV(Hiss *e) { return costBased() ? K_VMAX * windMul(e) * heatMul(e) : K_VMAX; }

double eta(Hiss *e, int f, int d)
{
	int s[64], n, i, dir, ahead;
	double load[V_FLOORS + 2], pos, v, t = 0, sum, ext;
	f = posOf(e, f);
	n = stopFloors(e, s);
	for (i = 0; i < V_FLOORS + 2; i++) load[i] = 0;
	for (i = 0; i < e->npick; i++) load[e->pick[i].f] = load[e->pick[i].f] + e->pick[i].n * BOARD_S;
	for (i = 0; i < e->npass; i++) { int g = posOf(e, e->passengers[i]->dest); load[g] = load[g] + ALIGHT_S; }
	pos = e->pos; v = etaV(e);
	if (e->state == H_DOORS)
	{
		double r;
		if (e->floor == f && e->doorPhase != D_CLOSING && (e->dir == d || e->dir == 0)) return 0;
		if (e->doorPhase == D_CLOSING) t += e->door * K_DOOR_T;
		else
		{
			r = (e->doorPhase == D_OPENING ? (1 - e->door) * K_DOOR_T : 0);
			r = r + (e->dwellNeed - e->dwell > 0 ? e->dwellNeed - e->dwell : 0);
			r = r + e->reserved * BOARD_S;
			r = r + K_DOOR_T;
			t += r;
		}
	}
	dir = e->dir;
	if (dir == 0 || n == 0) return t + travelV(fabs(f - pos), v);
	ahead = (f - pos) * dir > 0.01 || (fabs(f - pos) <= 0.01 && e->state != H_MOVING);
	if (ahead && d == dir)
	{
		sum = 0;
		for (i = 0; i < n; i++) if ((s[i] - pos) * dir > 0.01 && (f - s[i]) * dir > 0.01) sum += K_STOP_COST + load[s[i]];
		return t + travelV(fabs(f - pos), v) + sum;
	}
	ext = pos;
	for (i = 0; i < n; i++) if ((s[i] - ext) * dir > 0) ext = s[i];
	if (ahead && (f - ext) * dir > 0) ext = f;
	sum = 0;
	for (i = 0; i < n; i++) sum += K_STOP_COST + load[s[i]];
	return t + travelV(fabs(ext - pos), v) + travelV(fabs(ext - f), v) + sum;
}

static double personCost(Hiss *e, Person *p)
{
	int s[64], n = stopFloors(e, s), i, a, b, lo, hi, mellan = 0, harB = 0, self, committed;
	double c, kg, over, o2, extraTrip, crowd, hot;
	c = eta(e, p->floor, p->dir);
	a = posOf(e, p->floor); b = posOf(e, p->dest); lo = a < b ? a : b; hi = a < b ? b : a;
	for (i = 0; i < n; i++) { if (s[i] > lo && s[i] < hi) mellan++; if (s[i] == b) harB = 1; }
	c += travelV(hi - lo, etaV(e)) + mellan * K_STOP_COST * 0.7;
	if (!harB) c += K_STOP_COST * 0.6;
	self = p->assigned == e->id;
	committed = e->npass + e->reserved + pickTotal(e) - (self ? 1 : 0);
	kg = loadKg(e) + e->pickKg - (self ? EST_KG : 0) + EST_KG;
	over = committed + 1 - e->cap;
	o2 = (kg - e->ratedKg * K_FULL_LOAD) / 80;
	if (o2 > over) over = o2;
	if (over < 0) over = 0;
	extraTrip = (2 * V_TOP / K_VMAX + 4 * K_STOP_COST) / K_CAP;
	c += committed * 0.4 + over * extraTrip + (isFull(e) || (e->deck2 && e->deckFull[deckOf(e, p->floor)]) ? 120 : 0);
	crowd = (committed + 1) * K_CAP / e->cap - 7;
	if (crowd < 0) crowd = 0;
	c += crowd * (S.strategy == STRAT_ECO ? 1 : S.strategy == STRAT_PEAK && S.peakMode ? 1 : 2.5);
	hot = S.strategy == STRAT_PEAK ? 0.85 : 0.6;
	if (e->heat > hot) c += (e->heat - hot) * 90;
	if (S.strategy == STRAT_ECO) c += ecoCost(e, p);
	return c;
}

/* Energisnål (ecoCost i dispatch.js): energin för att hämta p vägs mot väntetiden, 1 kWh ≈ ECO_S_PER_KWH s */
#define ECO_S_PER_KWH 400.0
#define ECO_START_S 8.0
static double moveKwh(double kg, double rated, double floors)
{
	double lift;
	if (!floors) return 0;
	lift = (kg - K_BALANCE * rated) * sgn(floors) * 9.81 * fabs(floors) * K_FLOOR_M / 3.6e6;
	return 3.0 * travelV(fabs(floors), K_VMAX) / 3600 + (lift > 0 ? lift / 0.8 : lift * 0.45);
}
static double fetchKwh(Hiss *e, Person *p)
{
	int s[64], n = stopFloors(e, s), f = posOf(e, p->floor), d = sgn(f - e->pos), i;
	if (!d) return 0;
	if (e->dir == d) for (i = 0; i < n; i++) if ((s[i] - f) * d >= 0) return 0;
	return moveKwh(loadKg(e), e->ratedKg, f - e->pos);
}
double ecoCost(Hiss *e, Person *p)
{
	int s[64], idle = !stopFloors(e, s) && !e->npass;
	return ECO_S_PER_KWH * fetchKwh(e, p) + (idle ? ECO_START_S : 0);
}

static void predict(Person *p, Hiss *e) { p->etaAt = S.t + eta(e, p->floor, p->dir); }

void etaOutcome(Person *p)
{
	double err;
	if (!DEF(p->etaAt)) return;
	err = S.t - p->etaAt;
	S.stats.etaErr += err; S.stats.etaAbs += fabs(err); S.stats.etaN++;
	p->etaAt = UNDEF;
}

void dispatchPerson(Person *p)
{
	Hiss *cands[HISSAR], *chosen;
	int nc = 0, k, harAndra = 0;
	double best;
	char info[160];
	Text why;
	if (crashed()) return;   /* Hiss-O-Matic har kraschat: ingen fördelar hissarna */
	if (!allowedFor(p, p->floor) || !allowedFor(p, p->dest))
	{
		toStairs(p, S.fire.finns && S.fire.mode == FM_RECALL ? "Brand\214terkallning \320 alla hissar avst\212ngda, tar trapporna" : "Hissarna k\232r inte hit pga branden \320 tar trapporna");
		return;
	}
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (operational(e) && !isFull(e) && canTake(e, p) && (prio(p) || !e->vipLock)
			&& (!S.fire.finns || (allowedPos(e, posOf(e, p->floor)) && allowedDest(e, p)))) cands[nc++] = e;
	}
	if (prio(p))
	{
		Hiss *mine[HISSAR], *empty[HISSAR];
		int nm = 0, ne = 0;
		for (k = 0; k < nc; k++)
		{
			if (cands[k]->vipLock) mine[nm++] = cands[k];
			if (!cands[k]->npass && !pickTotal(cands[k])) empty[ne++] = cands[k];
		}
		if (nm) { memcpy(cands, mine, nm * sizeof(Hiss *)); nc = nm; }
		else if (ne) { memcpy(cands, empty, ne * sizeof(Hiss *)); nc = ne; }
	}
	if (p->avoid != SAKNAS)
	{
		for (k = 0; k < nc; k++) if (cands[k]->id != p->avoid) harAndra = 1;
		if (harAndra)
		{
			int m = 0;
			for (k = 0; k < nc; k++) if (cands[k]->id != p->avoid) cands[m++] = cands[k];
			nc = m;
		}
	}
	if (!nc)
	{
		if (!p->noLiftNoted) { p->noLiftNoted = 1; pev(p, liftsAvailable() ? "Alla hissar \212r fulla \320 v\212ntar p\214 att n\214gon f\214r plats" : "Inga hissar g\214r just nu\311"); }
		return;
	}
	p->noLiftNoted = 0;
	if (S.strategy == STRAT_RANDOM)
	{
		chosen = cands[s_pick(ST_, nc)];
		strcpy(info, "slumpen avg\232r!"); why = Tx("slumpvis vald");
	}
	else if (S.strategy == STRAT_NEAREST)
	{
		long dist;
		chosen = cands[0];
		for (k = 1; k < nc; k++)
			if (fabs(cands[k]->pos - posOf(cands[k], p->floor)) < fabs(chosen->pos - posOf(chosen, p->floor))) chosen = cands[k];
		dist = labs(jsround(chosen->pos - posOf(chosen, p->floor)));
		{ Text t = Tx("n\212rmast ({0} v\214n bort)", taltext(dist)); snprintf(info, sizeof(info), "%s", T_in(t)); }
		why = Tx("n\212rmast, {0} v\214ningar bort", taltext(dist));
	}
	else
	{
		double c0[HISSAR];
		int n = 0, ds[64], ns, j, redan = 0;
		chosen = cands[0];
		best = c0[0] = personCost(cands[0], p);
		for (k = 1; k < nc; k++)
		{
			double c = c0[k] = personCost(cands[k], p);
			if (c < best) { best = c; chosen = cands[k]; }
		}
		info[0] = 0;
		for (k = 0; k < nc && n < (int)sizeof(info) - 24; k++) n += sprintf(info + n, "%s%s:%lds", k ? " " : "", cands[k]->name, jsround(c0[k]));
		ns = stopFloors(chosen, ds);
		for (j = 0; j < ns; j++) if (ds[j] == p->dest) redan = 1;
		why = redan ? Tx("{0}{1}", T_in(Tx("billigast \320 h\212mtning + resa ~ {0}s", taltext(jsround(best)))), T_in(Tx(", ska redan till {0}", vaning_et(p->dest))))
			: Tx("billigast \320 h\212mtning + resa ~ {0}s", taltext(jsround(best)));
	}
	p->assigned = chosen->id; chosen->parkTarget = SAKNAS; predict(p, chosen);
	pev(p, "Systemet ger mig hiss {0} ({1})", chosen->name, T_in(why));
	{ char a[8]; strcpy(a, vaning_et(p->floor)); logg(LOGG_ASSIGN, chosen->id, p->id, "{0} {1}->{2} \341 hiss {3} \341 {4}", pnamn(p), a, vaning_et(p->dest), chosen->name, info); }
	rebuildPicks();
}

/* felslag på terminalen: hur ofta, efter S.mistakes (av = 0, lite = 1, mycket = 3) */
static double mistakeRate(double base) { return base * (S.mistakes == 0 ? 0 : S.mistakes == 2 ? 3 : 1); }

void requestRide(Person *p)
{
	int k;
	Hiss *open = 0;
	pev(p, "T\212nker: jag ska till {0} {1}", vaning_et(p->dest), p->dir > 0 ? "^" : p->dir < 0 ? "v" : "\245");
	if (!keyed(p))
	{
		if (!S.hasLearnToday) emptyLearn();
		S.learnToday[learnBin(hour())][p->floor]++;
	}
	if (buttonsMode() && !keyed(p)) { pressHallButton(p); return; }
	if (crashed()) return;   /* (styrsystemet ligger nere: man väntar på den första hissen som öppnar åt rätt håll) */
	if (!keyed(p) && s_rng(ST_) < mistakeRate(0.04))
	{
		p->retypeAt = S.t + s_rand(ST_, 2, 4);
		S.stats.wrongPress++;
		pev(p, "Slog in fel v\214ning p\214 terminalen \320 sl\214r in igen");
		logg(LOGG_BUTTON, -1, p->id, "{0} slog in fel v\214ning p\214 {1} och b\232rjar om", pnamn(p), vaning_et(p->floor));
		return;
	}
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (operational(e) && canTake(e, p) && (prio(p) || !e->vipLock) && e->id != p->avoid
			&& e->state == H_DOORS && e->floor == posOf(e, p->floor) && e->doorPhase != D_CLOSING
			&& (e->dir == p->dir || e->dir == 0) && !isFull(e)) { open = e; break; }
	}
	if (open && allowed(p->dest) && allowedDest(open, p))
	{
		char a[8];
		p->assigned = open->id;
		pev(p, "Hiss {0} st\214r redan \232ppen h\212r och ska \214t r\212tt h\214ll \320 f\214r den direkt", open->name);
		strcpy(a, vaning_et(p->floor));
		logg(LOGG_ASSIGN, open->id, p->id, "{0} {1}->{2} \341 {3} st\214r redan h\212r", pnamn(p), a, vaning_et(p->dest), open->name);
		rebuildPicks();
		return;
	}
	dispatchPerson(p);
}

void reoptimize(void)
{
	int i, k;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		Hiss *cur, *best = 0;
		double cc, bc = INF;
		if (p->state != P_WAIT || p->assigned == SAKNAS) continue;
		cur = &S.elevators[p->assigned];
		if (cur->state == H_DOORS && cur->floor == posOf(cur, p->floor)) continue;
		cc = personCost(cur, p);
		if (cc < 6) continue;
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			double x;
			if (e == cur || isFull(e) || !operational(e) || !canTake(e, p) || (e->vipLock && !prio(p))) continue;
			x = personCost(e, p);
			if (x < bc) { bc = x; best = e; }
		}
		if (best && bc < cc * 0.6 && cc - bc > 6)
		{
			p->assigned = best->id; best->parkTarget = SAKNAS; predict(p, best);
			pev(p, "Omf\232rdelning! {0} -> {1} ({2}s -> {3}s)", cur->name, best->name, taltext(jsround(cc)), taltext(jsround(bc)));
			logg(LOGG_REOPT, best->id, p->id, "{0} flyttas {1}->{2} ({3}s -> {4}s)", pnamn(p), cur->name, best->name, taltext(jsround(cc)), taltext(jsround(bc)));
			rebuildPicks();
		}
	}
}

/* parkeringsvåningen (parkFloor); learned = 1 om det inlärda tog över */
static int parkFloor(Hiss *e, double h, int *learned, const char **why)
{
	const Hissdata *d = e->def;
	int plan, lf;
	*learned = 0;
	if (S.strategy == STRAT_PEAK)
	{
		int m = trafficMode(h);
		if (m == RUSH_UPP && meetTrain(e)) { *why = "UPP-l\212ge \320 t\214get kommer, m\232ter det vid perrongen"; return V_STATION; }
		if (m == RUSH_UPP) { *why = "UPP-l\212ge \320 tillbaka till entr\216n direkt"; return e->home; }
		if (m == RUSH_NED && !e->freight) { *why = "NED-l\212ge \320 v\212ntar h\232gst upp i zonen"; return e->maxF; }
	}
	if (h >= 20 || h < 6.5) { *why = "kv\212ll/natt \320 vila hemma"; return e->home; }
	if (h < 10.3) { plan = e->home; *why = "morgonrusning \320 v\212nta vid entr\216n"; }
	else if (h >= 11.2 && h < 13.4) { plan = d->park[1] >= 0 ? d->park[1] : e->home; *why = "lunchrusning"; }
	else if (h >= 15.5) { plan = d->park[2] >= 0 ? d->park[2] : e->home; *why = "hemg\214ng \320 v\212nta h\232gt upp"; }
	else { plan = d->park[0] >= 0 ? d->park[0] : e->home; *why = "j\212mn f\232rdelning \232ver huset"; }
	lf = learnedFloor(e, h);
	if (lf != SAKNAS && lf != plan && demand(lf, h) >= 2 * demand(plan, h) + 2) { *learned = 1; *why = "l\212rt sig: brukar bli k\232 h\212r s\214 h\212r dags"; return lf; }
	return plan;
}

void maybePark(Hiss *e)
{
	int z, f, target, learned;
	const char *why = "";
	if (benched(e) || e->indep || e->medicHold || e->zoneLock || e->hold || e->sleep) return;
	if (S.strategy == STRAT_ECO)
	{
		double h;
		int lf, f0;
		if (e->idleTime < 3) return;
		e->idleTime = 0;
		h = hour(); f0 = (int)jsround(e->pos);
		lf = h < 20 && h >= 6.5 ? learnedFloor(e, h) : SAKNAS;
		if (lf != SAKNAS && lf > f0)
		{
			e->parkTarget = lf; S.stats.learnedParks++;
			logg(LOGG_PARK, e->id, -1, "{0} parkerar upp\214t p\214 {1} (l\212rt sig att det brukar bli k\232 d\212r \320 tom hiss upp\214t \214termatar el)", e->name, vaning_et(lf));
		}
		return;
	}
	if (S.strategy != STRAT_SMART && S.strategy != STRAT_PEAK) return;
	if (e->idleTime < (S.strategy == STRAT_PEAK && S.peakMode == RUSH_UPP ? 0.5 : 3)) return;
	z = parkFloor(e, hour(), &learned, &why);
	f = (int)jsround(e->pos);
	target = allowedPos(e, z) && har(e->stops, z) ? z : e->home;
	if (target != f)
	{
		e->parkTarget = target;
		if (learned) S.stats.learnedParks++;
		logg(LOGG_PARK, e->id, -1, "{0}{1} parkerar p\214 {2} ({3})", "", e->name, vaning_et(target), why);
	}
	e->idleTime = 0;
}
