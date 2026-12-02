/*
 * Incidenterna (incidents.js och registrets incidentposter i systems.js): dygnets tidtabell med förvarningar,
 * branden med brandkåren och strömavbrottet. Stormen ligger i drift.c (weather.js), hissfel, motorvärme och
 * linbrott i drift.c (service.js).
 *
 * Tidtabellen har en egen slumpström (tidtabell), incidenterna en annan (incidenter). Vilken incident som
 * väljs vägs i registrets ordning, så vikterna för alla registrets incidenter räknas här, även för de
 * incidenter som bara finns som vikt än.
 */
#include <math.h>
#include <string.h>

#include "karna.h"
#include "drift.h"
#include "incidenter.h"

static Strom *IN_, *TT_;                  /* stream('incidenter'), stream('tidtabell') */

void incidenter_init(void) { if (!IN_) { IN_ = strom("incidenter"); TT_ = strom("tidtabell"); } }
Strom *incStrom(void) { return IN_; }

static int floorWithTag(unsigned long tag)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & tag) return f;
	return -1;
}

/* ---------- när en incident börjar och är över ---------- */
void (*sim_incident)(int floor);   /* (hooks.incident: gränssnittet tittar till våningen, -1 = ingen) */
void incidentStarted(int floor) { S.stats.incidents++; if (sim_incident && floor >= 0) sim_incident(floor); }
/* incidentOver (state.js): informationsrutan kommer i steg 5; folk pratar om den senaste i hissen (incidentTalk) */
void incidentOver(int type)
{
	S.lastInc.finns = 1; S.lastInc.id = ++S.incId; S.lastInc.type = type; S.lastInc.t = S.t;
}

/* ---------- hissar som tidtabellen kan välja ---------- */
static int busyCar(Hiss *e) { return e->mode == M_NORMAL && !e->hold && !e->breakNext && !e->indep && !e->hot; }
static int busyCars(Hiss **ut)
{
	int k, n = 0;
	for (k = 0; k < HISSAR; k++) if (busyCar(&S.elevators[k])) ut[n++] = &S.elevators[k];
	return n;
}
/* linorna i den mest slitna hissen (bara om de är rejält slitna); vikten i *w */
static Hiss *cableRisk(double *w)
{
	Hiss *c = 0;
	int k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (cableCandidate(e) && e->wear >= 0.25 && (!c || e->wear > c->wear)) c = e;
	}
	if (c) *w = (c->wear - 0.2) * 1.2;
	return c;
}
static Hiss *panoCar(void)
{
	int k;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].facade) return &S.elevators[k];
	return 0;
}
int panoCandidate(Hiss *e) { return e && e->facade && e->mode == M_NORMAL && !e->hold && !e->indep && !e->panoNext; }

/* ---------- registrets villkor för incidenterna som inte är porterade än (de pågår aldrig här) ---------- */

/* ---------- dygnets tidtabell ---------- */
static double incWeight(double h)
{
	return h < 7 ? 0 : h < 7.5 ? 0.6 : h < 9.5 ? 1.6 : h < 11 ? 1 : h < 13 ? 1.5 : h < 15.5 ? 1 : h < 18.5 ? 1.6 : h < 22 ? 0.7 : 0;
}
#define INC_GAP 1.2

void planIncidents(double from)
{
	int lv = S.incLevel, n, i, j, k;
	double h0, left, night, gap;
	S.warn.finns = 0;
	S.nincPlan = 0;
	if (lv == 0) return;
	h0 = from > 7 ? from : 7; left = (22 - h0) / 15; if (left < 0) left = 0;
	if (lv == 2) { n = 1; n += s_rng(TT_) < 0.6 ? 1 : 0; n += s_rng(TT_) < 0.25 ? 1 : 0; }
	else if (lv == 1) n = s_rng(TT_) < 0.6 ? 1 : 0;
	else { n = 3; n += s_rng(TT_) < 0.6 ? 1 : 0; n += s_rng(TT_) < 0.4 ? 1 : 0; }
	if (from > 6) n = (int)jsround(n * left);
	if (h0 < 22)
		for (i = 0; i < n; i++)
			for (;;)
			{
				double h = s_rand(TT_, h0, 22);
				if (s_rng(TT_) * 1.6 < incWeight(h)) { S.incPlan[S.nincPlan].at = h; S.incPlan[S.nincPlan].night = 0; S.nincPlan++; break; }
			}
	night = lv == 2 ? 0.3 : lv == 1 ? 0.1 : 0.6;
	if (s_rng(TT_) < night) { S.incPlan[S.nincPlan].at = s_rand(TT_, from > 23.5 ? from : 23.5, 28.5); S.incPlan[S.nincPlan].night = 1; S.nincPlan++; }
	/* (stabil sortering på klockslaget) */
	for (i = 1; i < S.nincPlan; i++)
	{
		double at = S.incPlan[i].at; char ni = S.incPlan[i].night;
		for (j = i - 1; j >= 0 && S.incPlan[j].at > at; j--) S.incPlan[j + 1] = S.incPlan[j];
		S.incPlan[j + 1].at = at; S.incPlan[j + 1].night = ni;
	}
	gap = lv == 3 ? INC_GAP / 2 : INC_GAP;
	for (i = 1; i < S.nincPlan; i++) if (S.incPlan[i].at < S.incPlan[i - 1].at + gap) S.incPlan[i].at = S.incPlan[i - 1].at + gap;
	for (i = 0, k = 0; i < S.nincPlan; i++) if (S.incPlan[i].at < 29.5 && S.incPlan[i].at >= from) S.incPlan[k++] = S.incPlan[i];
	S.nincPlan = k;
}

/* ---------- välj incident (viktad, i registrets ordning) ---------- */
static double weightOf(int type)
{
	Hiss *busy[HISSAR];
	int n, k;
	double w = 0;
	switch (type)
	{
	case INC_FIRE: return !S.fire.finns ? 1 : 0;
	case INC_POWER: return S.power ? 1 : 0;
	case INC_FAULT: return busyCars(busy) > 0 ? 1.2 : 0;
	case INC_STORM: return !S.storm.finns ? 0.8 : 0;
	case INC_HEAT:
	{
		double t = S.weatherTemp - 15, mx = -INF;
		n = busyCars(busy);
		if (!n) return 0;
		for (k = 0; k < n; k++) if (busy[k]->heat > mx) mx = busy[k]->heat;
		return 0.4 + (t > 0 ? t : 0) * 0.06 + mx * 0.6;
	}
	case INC_CABLE: return cableRisk(&w) ? w : 0;
	case INC_PANO: { Hiss *P = panoCar(); return panoCandidate(P) && P->npass > 0 && !S.pano.finns ? 0.3 : 0; }
	case INC_HEIST: return heistPossible() && S.heistDay != S.day ? (S.incLevel == 3 ? 0.5 : 0.2) : 0;
	case INC_GONDOLA: return gondolaCandidate() ? 0.35 : 0;
	case INC_DOG: return dogPossible() && floorOpen(floorWithTag(TAG_SPA), hour()) ? 0.4 : 0;
	case INC_LEAK: return leakPossible() ? 0.5 : 0;
	case INC_CRASH: return crashPossible() ? 0.3 : 0;
	case INC_TUNNEL: return tunnelPossible() && hour() >= 7 && hour() < 21 ? 0.3 : 0;
	case INC_PANIC: return panicPossible() ? 0.3 : 0;
	case INC_PARTY: return partyPossible() ? 0.35 : 0;
	case INC_RULLTRAPPA: return rulltrappaPossible() && hour() >= 7 && hour() < 20 ? 0.3 : 0;
	}
	return 0;
}

/* var incidenten händer (pick i registret) */
static void pickFor(int type, int *floor, int *car)
{
	Hiss *busy[HISSAR], *act[HISSAR];
	int n, na = 0, k, off[V_FLOORS], no;
	double w;
	*floor = SAKNAS; *car = SAKNAS;
	switch (type)
	{
	case INC_FIRE:
		no = officeFloors(off);
		*floor = off[1 + s_pick(IN_, no - 1)];
		break;
	case INC_FAULT:
		n = busyCars(busy);
		for (k = 0; k < n; k++) if (busy[k]->npass || busy[k]->ncarCalls) act[na++] = busy[k];
		*car = na ? act[s_pick(IN_, na)]->id : busy[s_pick(IN_, n)]->id;
		break;
	case INC_HEAT:
	{
		Hiss *c = 0;
		n = busyCars(busy);
		/* (stabil sortering: varmast först, sedan flest passagerare – den första som är bäst) */
		for (k = 0; k < n; k++)
			if (!c || busy[k]->heat > c->heat || (busy[k]->heat == c->heat && busy[k]->npass > c->npass)) c = busy[k];
		*car = c->id;
		break;
	}
	case INC_CABLE: *car = cableRisk(&w)->id; break;
	case INC_PANO: *car = panoCar()->id; break;
	case INC_HEIST: *floor = floorWithTag(TAG_BANK); break;
	}
}

static int chooseIncident(int night, int *floor, int *car)
{
	double w[INC_ANTAL], sum = 0, r;
	int k, chosen = -1, first = -1;
	*floor = SAKNAS; *car = SAKNAS;
	if (night) return S.power && !S.fire.finns ? INC_POWER : -1;
	for (k = 0; k < INC_ANTAL; k++) { w[k] = weightOf(k); if (w[k]) { sum += w[k]; if (first < 0) first = k; } }
	if (first < 0) return -1;
	r = s_rng(IN_) * sum; chosen = first;
	for (k = 0; k < INC_ANTAL; k++)
	{
		if (!w[k]) continue;
		r -= w[k];
		if (r <= 0) { chosen = k; break; }
	}
	pickFor(chosen, floor, car);
	return chosen;
}

/* förvarningens längd (s) per incidenttyp (warnS i systems.js) */
static const double WARN_S[INC_ANTAL] = { 10, 6, 8, 14, 10, 40, 10, 18, 8, 6, 10, 8, 8, 6, 8, 8 };

/* förvarningens rad i loggen (warn i systems.js) */
static void warnLog(int type, int floor, int car)
{
	Hiss *e = car != SAKNAS ? &S.elevators[car] : 0;
	int k = e ? e->id : -1, i;
	switch (type)
	{
	case INC_FIRE:
		logg(LOGG_ALERT, -1, -1, "Det luktar br\212nt p\214 v\214ning {0}\311", vaning_et(floor));
		for (i = 0; i < S.npeople; i++) if (S.people[i]->floor == floor && S.people[i]->state == P_OFFICE) pev(S.people[i], "K\212nner ni lukten? Det luktar br\212nt\311");
		break;
	case INC_POWER: logg(LOGG_ALERT, -1, -1, "Lamporna i huset flimrar\311"); break;
	case INC_FAULT: if (e) logg(LOGG_ALERT, k, -1, "{0} l\214ter konstigt \320 det gnisslar i korgen\311", e->name); break;
	case INC_STORM: logg(LOGG_ALERT, -1, -1, "Det m\232rknar \232ver staden och vinden friskar i\311"); break;
	case INC_HEAT: if (e) logg(LOGG_ALERT, k, -1, "Motorn i {0}s maskinrum brummar anstr\212ngt\311", e->name); break;
	case INC_CABLE:
		if (!e) break;
		logg(LOGG_ALERT, k, -1, "Det knarrar i b\212rlinorna p\214 {0} \320 de \212r slitna ({1} %)\311", e->name, taltext(jsround(e->wear * 100)));
		for (i = 0; i < e->npass; i++) pev(e->passengers[i], "Det knarrar i linorna ovanf\232r korgen\311");
		break;
	case INC_PANO: if (e) logg(LOGG_ALERT, k, -1, "{0} hackar p\214 fasaden \320 det luktar hydraulolja\311", e->name); break;
	case INC_HEIST: logg(LOGG_ALERT, -1, -1, "En sk\214pbil fr\214n {0} st\214r vid lastkajen med motorn ig\214ng\311", "Fasad & F\232nster AB"); break;
	case INC_GONDOLA: logg(LOGG_ALERT, -1, -1, "Det gnisslar i gondolens vinsch uppe p\214 taket\311"); break;
	case INC_DOG: logg(LOGG_ALERT, -1, -1, "Det sk\212ller ilsket uppe p\214 Vovve Spa\311"); break;
	case INC_LEAK: logg(LOGG_ALERT, -1, -1, "Det droppar fr\214n taket n\214gonstans\311 och det knackar i r\232ren"); break;
	case INC_CRASH: logg(LOGG_ALERT, -1, -1, "Sk\212rmarna i driftcentralen fryser till en sekund\311 och en till"); break;
	case INC_TUNNEL: logg(LOGG_ALERT, -1, -1, "Det skrapar och gnisslar l\214ngt inne i tunneln\311"); break;
	case INC_PANIC: logg(LOGG_ALERT, -1, -1, "Det \212r tr\214ngt och varmt i hissarna i dag\311"); break;
	case INC_PARTY: logg(LOGG_ALERT, -1, -1, "N\214gon bl\214ser upp ballonger p\214 ett av kontoren\311"); break;
	case INC_RULLTRAPPA: logg(LOGG_ALERT, -1, -1, "Det gnisslar och skrapar i rulltrappan i entr\216n\311"); break;
	}
}

static void startWarn(int type, int floor, int car)
{
	S.warn.finns = 1; S.warn.type = type; S.warn.floor = floor; S.warn.car = car;
	S.warn.t0 = S.t; S.warn.until = S.t + WARN_S[type];
	if (type == INC_CABLE && car != SAKNAS) S.elevators[car].creak = 1;
	warnLog(type, floor, car);
}

/* förvarningen är slut: incidenten bryter ut (om den fortfarande kan) – hit i registret */
static void fireWarn(int type, int floor, int car)
{
	Hiss *e = car != SAKNAS ? &S.elevators[car] : 0;
	switch (type)
	{
	case INC_FIRE: startFire(floor); break;
	case INC_POWER: startOutage(); break;
	case INC_FAULT: if (e) triggerFault(e); break;
	case INC_STORM: if (startStorm()) incidentStarted(-1); break;
	case INC_HEAT: if (e) triggerHeat(e); break;
	case INC_CABLE: if (!e) break; e->creak = 0; if (cableCandidate(e)) triggerCable(e); break;
	case INC_PANO: if (e && panoCandidate(e) && !S.pano.finns) e->panoNext = 1; break;
	case INC_HEIST: if (startHeist(1)) S.heistDay = (int)S.day; break;
	case INC_GONDOLA: triggerGondola(); break;
	case INC_DOG: startDog(); break;
	case INC_LEAK: startLeak(); break;
	case INC_CRASH: startCrash(); break;
	case INC_TUNNEL: startTunnel(); break;
	case INC_PANIC: startPanic(); break;
	case INC_PARTY: startParty(); break;
	case INC_RULLTRAPPA: startRulltrappa(); break;
	default: break;   /* registrets incidenter: steg 4f */
	}
}

void incidentTick(double dt)
{
	int type, floor, car;
	if (S.fire.finns) fireTick();
	brigadeTick();
	if (S.outage.finns) outageTick(dt);
	if (S.incLevel == 0)
	{
		if (S.warn.finns) { if (S.warn.car != SAKNAS) S.elevators[S.warn.car].creak = 0; S.warn.finns = 0; }
		return;
	}
	if (S.warn.finns)
	{
		if (S.t >= S.warn.until) { S.warn.finns = 0; fireWarn(S.warn.type, S.warn.floor, S.warn.car); }
		return;
	}
	if (!S.nincPlan || hour() < S.incPlan[0].at) return;
	{
		int night = S.incPlan[0].night;
		memmove(S.incPlan, S.incPlan + 1, (S.nincPlan - 1) * sizeof(S.incPlan[0]));
		S.nincPlan--;
		type = chooseIncident(night, &floor, &car);
	}
	if (type >= 0) startWarn(type, floor, car);
}

/* ---------- brand ---------- */
#define FF_ATTACK_S 45.0
static void spawnFirefighter(int tf, int i, int walk);

/* brand på våning f; larmet återkallar hissarna automatiskt */
void startFire(int f)
{
	int i;
	if (S.fire.finns) return;
	if (f < 0) { int off[V_FLOORS], no = officeFloors(off); f = off[1 + s_pick(IN_, no - 1)]; }   /* (startFire() utan våning) */
	memset(&S.fire, 0, sizeof(S.fire));
	S.fire.finns = 1; S.fire.floor = f; S.fire.t0 = S.t; S.fire.mode = FM_NONE; S.fire.brigadeAt = S.t + s_rand(IN_, 22, 30);
	S.fire.outAt = UNDEF; S.fire.stairs0 = S.stats.stairs;
	logg(LOGG_ALERT, -1, -1, "BRAND p\214 v\214ning {0}! Larmet g\214r \320 v\214ning {1} och upp\214t utryms", vaning_et(f), vaning_et(f - 1));
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		int queued, out;
		if (!inFireZone(p->floor)) continue;
		queued = p->state == P_WAIT || p->state == P_TOQUEUE; out = evacFloor(p);
		if (p->state == P_OFFICE) p->timer = s_rand(IN_, 0.2, 3);
		else if (queued && p->crewId >= 0)
		{
			if (p->goal != V_LOBBY) { double x = p->x; p->onBreak = 0; setTrip(p, V_LOBBY, 0, 0); p->x = x; }
		}
		else if (queued && !(p->goal == out && p->leaving))
		{
			double x = p->x;
			p->evac = 1; p->evacFrom = p->goal; setTrip(p, out, "BRANDLARM \320 utrymning!", 1); p->x = x;
			pev(p, "Brandlarmet g\214r! \200ndrar m\214l till {0}", vaning_et(out));
			if (p->floor == out) arriveOnFloor(p);
		}
		else if ((p->state == P_WAIT || p->state == P_TOQUEUE || p->state == P_STAIRS || p->state == P_INSTAIRS) && p->goal == out && p->leaving) p->evac = 1;
	}
	rebuildPicks();
	logg(LOGG_ALERT, -1, -1, "Brandlarmet \214terkallar alla hissar automatiskt");
	setFireMode(FM_RECALL);
	incidentStarted(S.fire.floor);
}

void setFireMode(int m)
{
	int k, i;
	if (!S.fire.finns || S.fire.mode == m) return;
	S.fire.mode = m;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		e->zoneLock = 0;
		if (e->mode == M_RECALL || e->mode == M_LOCKED) restoreElevator(e);
	}
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->mode == M_NORMAL) for (i = 0; i < e->npass; i++) if (e->passengers[i]->state == P_RIDE) carCallsAdd(e, posOf(e, e->passengers[i]->dest));
	}
	if (m == FM_RECALL)
	{
		for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_NORMAL && !S.elevators[k].ffCar) recallCar(&S.elevators[k]);
		for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) S.people[i]->assigned = SAKNAS;
		logg(LOGG_ALERT, -1, -1, "BRAND\201TERKALLNING: alla hissar k\232r direkt till sin hemv\214ning (oftast E) och st\212ngs av");
	}
	else if (m == FM_ZONE)
	{
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (p->state == P_WAIT && (!allowedFor(p, p->floor) || !allowedFor(p, p->dest))) { Text t = Tx("Hissarna k\232r bara upp till {0} \320 tar trapporna", vaning_et(S.fire.floor - 2)); toStairs(p, T_str(&t)); }
		}
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			int safe = safeFloor(e), drop = safe != SAKNAS ? safe : e->minF, c[24], nc, j;
			e->zoneLock = safe == SAKNAS;
			nc = e->ncarCalls; memcpy(c, e->carCalls, nc * sizeof(int));
			for (j = 0; j < nc; j++) if (!allowedPos(e, c[j])) carCallsDelete(e, c[j]);
			for (i = 0; i < e->npass; i++)
			{
				Person *p = e->passengers[i];
				if (allowedDest(e, p)) continue;
				if (!canBrakeToPublic(e, drop)) continue;
				p->viaStairs = 1; p->dest = deckFloorPublic(e, p, drop); carCallsAdd(e, drop);
				pev(p, "Brandzonen sp\212rrad \320 hiss {0} sl\212pper av mig p\214 {1}, sen trappan", e->name, vaning_et(drop));
			}
			if (e->zoneLock) logg(LOGG_ALERT, e->id, -1, "{0} n\214r ingen v\214ning utanf\232r brandzonen \320 k\232r till {1} och st\212ngs av", e->name, vaning_et(drop));
			if (e->parkTarget != SAKNAS && !allowedPos(e, e->parkTarget)) e->parkTarget = drop;
		}
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			Hiss *e = p->state == P_WAIT && p->assigned != SAKNAS ? &S.elevators[p->assigned] : 0;
			if (e && (!allowedPos(e, posOf(e, p->floor)) || !allowedDest(e, p))) p->assigned = SAKNAS;
		}
		logg(LOGG_ALERT, -1, -1, "BRANDZON SP\200RRAD: hissarna k\232r bara upp till {0}", vaning_et(S.fire.floor - 2));
	}
	else logg(LOGG_ALERT, -1, -1, "Brandl\212ge: normal drift \320 hissarna k\232r som vanligt (genom r\232ken!)");
	rebuildPicks();
}

static void brigadeArrives(void)
{
	Hiss *V = 0, *car = 0;
	int k, low = S.fire.floor - 2 <= V_LOBBY, tf = low ? S.fire.floor : S.fire.floor - 2, i;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].freight) { V = &S.elevators[k]; break; }
	if (!low && V && ((V->stops >> tf) & 1) && ((V->stops >> V_LOBBY) & 1)
		&& (V->mode == M_NORMAL || V->mode == M_RECALL || V->mode == M_LOCKED) && !V->hot && S.power)
	{
		V->ffCar = 1;
		if (V->mode != M_NORMAL) restoreElevator(V);
		V->indep = 1; V->zoneLock = 0; V->parkTarget = SAKNAS; V->sleep = 0;
		releaseCallsWhy(V, "blir brandhiss \214t brandk\214ren");
		car = V;
		logg(LOGG_ALERT, V->id, -1, "{0} blir brandhiss \320 brandm\212nnen \214ker upp till {1}", V->name, vaning_et(tf));
	}
	S.brigade.finns = 1; S.brigade.t0 = S.t; S.brigade.car = car ? car->id : SAKNAS; S.brigade.floor = S.fire.floor;
	for (i = 0; i < 3; i++) spawnFirefighter(tf, i, !car);
}

static void spawnFirefighter(int tf, int i, int walk)
{
	Person *p = makePerson(SORT_STAFF, V_LOBBY, -30 - i * 18, 0);
	p->role = ROLL_BRANDMAN; p->ff = 1; p->fit = 1; p->task = "Sl\212cker branden";
	p->look.shirt = 0x2b2f45; p->look.pants = 0x2b2f45; p->look.tie = 0; p->look.acc = 0; p->look.hair = 1; p->look.hairC = 0xffd23f;
	{ Text t = walk ? Tx("Brandk\214ren: springer upp till {0}", vaning_et(tf)) : Tx("Brandk\214ren: upp till {0} med brandhissen", vaning_et(tf)); setTripDefault(p, tf, T_str(&t)); }
	folk_add(p);
	if (walk && p->state == P_TOQUEUE) toStairs(p, "Brandk\214ren: springer upp i trapphuset");
	pev(p, "Springer in i entr\216n i r\232kdykarutrustning \341 {0}", p->why ? p->why : "");
	logg(LOGG_PERSON, -1, p->id, "{0} (brandman) g\214r in", pnamn(p));
}

/* brandmannens nästa beslut (rollogiken) */
void ffNext(Person *p, Nasta *n)
{
	if (!S.fire.finns) { n->ok = 1; n->f = p->exitFloor; n->why = "Branden \212r sl\212ckt \320 tillbaka till brandbilen"; n->leaving = -1; return; }
	if (p->floor < S.fire.floor) { p->ffStairs = 1; n->ok = 1; n->f = S.fire.floor; n->why = "Springer de sista v\214ningarna upp till branden"; n->leaving = -1; return; }
	NASTA_INGEN(n);
}

static void endFire(void)
{
	int k, i, back = 0;
	long stairs = S.stats.stairs - S.fire.stairs0;
	logg(LOGG_ALERT, -1, -1, "Branden p\214 {0} \212r sl\212ckt \341 {1} utrymda \341 {2} r\232kexponerade", vaning_et(S.fire.floor), taltext(S.fire.evac), taltext(S.fire.smoked));
	S.fire.finns = 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		e->zoneLock = 0;
		if (e->mode == M_RECALL || e->mode == M_LOCKED) restoreElevator(e);
		if (e->ffCar) { e->ffCar = 0; e->indep = 0; }
	}
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dog && p->leaving)
		{
			p->leaving = 0;
			if (p->state == P_WAIT || p->state == P_TOQUEUE) { double x = p->x; setTrip(p, p->floor, p->why, 0); p->x = x; }
		}
		if (p->evac && !p->role && p->state != P_ASSEMBLY && p->evacFrom != SAKNAS)
		{
			if (p->state == P_WAIT || p->state == P_TOQUEUE) { p->evac = 0; fireReturn(p, "Faran \232ver \320 tillbaka in"); }
			else p->evacBack = 1;
		}
		p->evac = 0;
		if (p->ff && p->state == P_OFFICE) { double r = s_rand(IN_, 1, 3); if (r < p->timer) p->timer = r; }
		if (p->state == P_ASSEMBLY) p->backAt = S.t + s_rand(IN_, 2, 14);
	}
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_ASSEMBLY) back++;
	incidentOverT(INC_FIRE, Tx("Branden \212r sl\212ckt"), Tx("{0}{1}. {2}",
		T_in(Tx("Branden p\214 v\214ning {0} varade {1} s. {2} utrymdes{3}", vaning_et(S.fire.floor), taltext(jsround(S.t - S.fire.t0)), taltext(S.fire.evac),
			back ? T_in(Tx(" \320 {0} v\212ntade p\214 \214tersamlingsplatsen och g\214r in igen", taltext(back))) : "")),
		stairs ? T_in(Tx(", {0} tog trapporna", taltext(stairs))) : "",
		S.fire.smoked ? T_in(Tx("{0} fick r\232k i sig.", taltext(S.fire.smoked))) : "Ingen fick r\232k i sig."), S.fire.floor, -1);
}

void fireTick(void)
{
	int k, i;
	if (!S.fire.brigade && S.t >= S.fire.brigadeAt)
	{
		S.fire.brigade = 1; S.fire.attackBy = S.t + FF_ATTACK_S;
		logg(LOGG_ALERT, -1, -1, "Brandk\214ren \212r p\214 plats \320 brandm\212nnen g\214r in");
		brigadeArrives();
	}
	if (S.fire.brigade && !DEF(S.fire.outAt))
	{
		int at = 0;
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (p->ff && !p->dead && p->state == P_OFFICE && p->floor == S.fire.floor) { at = 1; break; }
		}
		if (at || S.t >= S.fire.attackBy)
		{
			S.fire.outAt = S.t + 16;
			if (at) logg(LOGG_ALERT, -1, -1, "Brandm\212nnen \212r framme p\214 {0} och sl\212cker", vaning_et(S.fire.floor));
			else logg(LOGG_ALERT, -1, -1, "Brandk\214ren sl\212cker utifr\214n med stegbilen");
		}
	}
	if (DEF(S.fire.outAt) && S.t >= S.fire.outAt) { endFire(); return; }
	/* rök: hissar i eller ovanför brandzonen, och folk som väntar på brandvåningen */
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->pos < S.fire.floor - 0.5) continue;
		for (i = 0; i < e->npass; i++)
		{
			Person *p = e->passengers[i];
			if (p->smoked) continue;
			p->smoked = 1; S.fire.smoked++; S.stats.smoked++; p->mood = 2;
			pev(p, "R\232k i hisschaktet! *host host* (hiss {0} vid v\214ning {1})", e->name, vaning_et(jsround(e->pos)));
			logg(LOGG_ALERT, e->id, p->id, "{0} fick r\232k i sig i hiss {1}", pnamn(p), e->name);
		}
	}
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state == P_WAIT && p->floor == S.fire.floor && S.t - p->waitStart > 4 && !p->smoked)
		{
			p->smoked = 1; S.fire.smoked++; S.stats.smoked++;
			pev(p, "St\214r och v\212ntar p\214 hissen mitt i r\232ken! *host*");
			logg(LOGG_ALERT, -1, p->id, "{0} st\214r i r\232ken p\214 {1} och v\212ntar p\214 hiss", pnamn(p), vaning_et(S.fire.floor));
		}
	}
}

/* brandkåren åker när alla brandmän har gått ut */
void brigadeTick(void)
{
	int i;
	if (!S.brigade.finns || S.fire.finns) return;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->ff && !S.people[i]->dead) return;
	S.brigade.finns = 0;
	logg(LOGG_ALERT, -1, -1, "Brandbilen \214ker iv\212g");
}

/* ---------- strömavbrott ---------- */
void startOutage(void)
{
	int k, i;
	if (!S.power) return;
	S.power = 0;
	memset(&S.outage, 0, sizeof(S.outage));
	S.outage.finns = 1; S.outage.t0 = S.t; S.outage.backAt = S.t + s_rand(IN_, 40, 55); S.outage.genAt = UNDEF;
	S.outage.busy = SAKNAS;
	S.outage.nextTalk = S.t + s_rand(IN_, 3, 6);
	S.outage.stairs0 = S.stats.stairs;
	for (k = 0; k < HISSAR; k++) { Hiss *e = &S.elevators[k]; e->v = 0; if (e->state == H_MOVING) e->stuck = 1; }
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) S.people[i]->assigned = SAKNAS;
	rebuildPicks();
	logg(LOGG_ALERT, -1, -1, "STR\205MAVBROTT! Alla hissar stannar d\212r de \212r");
	incidentStarted(-1);
}

/* hissar där folk sitter fast när strömmen går: i normal drift, eller på väg hem i en brandåterkallning */
static int stranded(Hiss *e) { return e->mode == M_NORMAL || e->mode == M_RECALL; }
static int doorsOpen(Hiss *e) { return e->state == H_DOORS && e->door >= 0.95; }
static int canRescue(Hiss *e)
{
	return !S.power && S.outage.finns && S.outage.gen && S.outage.busy == SAKNAS && stranded(e) && e->npass > 0 && !doorsOpen(e);
}
void incStartRescue(Hiss *e);
int incCanRescue(Hiss *e);
static void startRescue(Hiss *e, int du)
{
	int f, below = e->minF, i, med = 0;
	if (!canRescue(e)) return;
	for (f = 0; f < V_FLOORS; f++) if (((e->stops >> f) & 1) && f <= e->pos + 1e-6 && f > below) below = f;
	setMode(e, M_RESCUE); e->rs = RS_MOVE; e->rescueTarget = below; e->v = 0;
	S.outage.busy = e->id; S.outage.rescued++;
	for (i = 0; i < e->npass; i++) if (e->passengers[i]->medic) med = 1;
	logg(LOGG_ALERT, e->id, -1, "{0} n\232ds\212nker hiss {1} till {2} ({3} inst\212ngda{4})", du ? "Du" : "Auto-r\212ddning", e->name, vaning_et(e->rescueTarget),
		taltext(e->npass), med ? ", ambulanspersonalen f\232rst" : "");
	for (i = 0; i < e->npass; i++) pev(e->passengers[i], "Hiss {0} n\232ds\212nks p\214 reservkraft \320 snart ute!", e->name);
}
void incStartRescue(Hiss *e) { startRescue(e, 1); }
int incCanRescue(Hiss *e) { return canRescue(e); }
void startGenerator(void)
{
	if (!S.outage.finns || DEF(S.outage.genAt)) return;
	S.outage.genAt = S.t + 5;
	logg(LOGG_ALERT, -1, -1, "Reservkraften startar\311 (5s)");
}
void toggleAutoRescue(int on)
{
	if (!S.outage.finns) return;
	S.outage.autoR = (char)on;
	logg(LOGG_ALERT, -1, -1, "Auto-r\212ddning {0}", on ? "P\201 \320 ambulansen f\232rst, sedan fullaste hissen" : "AV");
}

static void endOutage(void)
{
	int k, i;
	long trapped = jsround(S.stats.trappedSec), st = S.stats.stairs - S.outage.stairs0;
	int n = S.outage.ntrap, r = S.outage.rescued;
	S.power = 1; S.powerBack = S.t;
	S.outage.finns = 0;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		e->stuck = 0;
		if (e->mode == M_DEAD || e->mode == M_RESCUE) restoreElevator(e);
	}
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->mode == M_SNAPPED) continue;
		for (i = 0; i < e->npass; i++)
		{
			if (e->passengers[i]->trapNoted) pev(e->passengers[i], "Str\232mmen \212r tillbaka \320 hissen rullar igen!");
			e->passengers[i]->trapT = 0; e->passengers[i]->trapNoted = 0;
		}
	}
	for (k = 0; k < HISSAR; k++) S.elevators[k].restartAt = S.t + 0.8 + k * 0.7;
	logg(LOGG_ALERT, -1, -1, "Str\232mmen \212r tillbaka! (totalt {0} inst\212ngd-sekunder idag) \320 hissarna startar om en i taget", taltext(trapped));
	/* startströmmen: ibland blir en motor het när allt går igång samtidigt */
	if (s_rng(IN_) < 0.4)
	{
		Hiss *c = 0;
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			if (e->mode != M_NORMAL || e->hot || e->hold) continue;
			if (!c || e->npass > c->npass || (e->npass == c->npass && e->heat > c->heat)) c = e;
		}
		if (c)
		{
			if (c->heat < 1.02) c->heat = 1.02;
			logg(LOGG_ALERT, c->id, -1, "Startstr\232mmen v\212rmer motorn i {0} \320 \232verhettningsskyddet l\232ser ut", c->name);
		}
	}
	incidentOverT(INC_POWER, Tx("Str\232mmen \212r tillbaka"), Tx("{0}{1}", T_in(Tx("{0}{1}{2}{3}",
		T_in(Tx("Avbrottet{0} varade {1} s.", S.outage.blixt ? " (blixtnedslaget)" : "", taltext(jsround(S.t - S.outage.t0)))),
		n ? T_in(Tx(" {0} satt fast i hissarna, l\212ngst {1} s.", taltext(n), taltext(jsround(S.outage.maxTrap)))) : " Ingen satt fast i hissarna.",
		r > 1 ? T_in(Tx(" Reservkraften n\232ds\212nkte {0} hissar.", taltext(r))) : r ? " Reservkraften n\232ds\212nkte en hiss." : "",
		st ? T_in(Tx(" {0} tog trapporna.", taltext(st))) : "")), " Hissarna startar om en i taget."), -1, -1);
}

void outageTick(double dt)
{
	int k, i;
	if (DEF(S.outage.genAt) && !S.outage.gen && S.t >= S.outage.genAt) { S.outage.gen = 1; logg(LOGG_ALERT, -1, -1, "Reservkraften \212r ig\214ng \320 r\212cker till EN hiss i taget"); }
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (!stranded(e)) continue;
		if (doorsOpen(e)) { if (e->npass) exitAll(e, e->floor, "Str\232mavbrott \320 d\232rrarna st\214r \232ppna, g\214r ut"); continue; }
		for (i = 0; i < e->npass; i++)
		{
			Person *p = e->passengers[i];
			p->trapT = (DEF(p->trapT) && p->trapT ? p->trapT : 0) + dt; S.stats.trappedSec += dt;
			if (p->trapT > S.outage.maxTrap) S.outage.maxTrap = p->trapT;
			if (!p->trapNoted)
			{
				p->trapNoted = 1; S.outage.ntrap++;
				pev(p, "Hiss {0} tv\212rstannade \320 vi sitter fast{1}!", e->name, fabs(e->pos - jsround(e->pos)) > 0.05 ? " mellan v\214ningarna" : "");
			}
			p->mood = p->trapT > 25 ? 2 : p->trapT > 8 ? 1 : 0;
		}
	}
	if (S.t >= S.outage.nextTalk)
	{
		Hiss *cars[HISSAR];
		int n = 0;
		S.outage.nextTalk = S.t + s_rand(IN_, 6, 11);
		for (k = 0; k < HISSAR; k++) { Hiss *e = &S.elevators[k]; if (stranded(e) && e->npass && !doorsOpen(e)) cars[n++] = e; }
		if (n) trappedTalk(cars[s_pick(IN_, n)]);
	}
	if (S.outage.gen && S.outage.autoR && S.outage.busy == SAKNAS)
	{
		/* ambulanspersonalen först, sedan den fullaste hissen */
		Hiss *c = 0;
		int cm = 0;
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			int m = 0;
			if (!canRescue(e)) continue;
			for (i = 0; i < e->npass; i++) if (e->passengers[i]->medic) m = 1;
			if (!c || m > cm || (m == cm && e->npass > c->npass)) { c = e; cm = m; }
		}
		if (c) startRescue(c, 0);
	}
	if (S.t >= S.outage.backAt) endOutage();
}
