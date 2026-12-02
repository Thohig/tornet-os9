/*
 * Husets liv (life.js): bilarna i garaget, leveransbilen och buden vid lastkajen, de boendes dygnsrutiner
 * och VIP-besöken med helikopter. Allt här händer även en lugn dag.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

static Strom *LI_, *BUD_;                 /* stream('liv'), stream('bud') */

void liv_init(void) { if (!LI_) { LI_ = strom("liv"); BUD_ = strom("bud"); } }

/* ---------- garaget ---------- */
typedef struct { int id, floor; double slot, x; int state; long owner; int farg; } Bil;
enum { BIL_IN, BIL_PARKED, BIL_OUT };
static Bil bilar[64];
static int nbilar, nextAutoId;

static int floorWithTag(unsigned long tag)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & tag) return f;
	return -1;
}

/* SLOTS: P2 har sex platser, P1 (lastkajen till vänster) tre; i garagevåningarnas ordning */
static int slotList(int *fl, double *xs)
{
	static const double P2[6] = { 130, 200, 270, 340, 410, 480 }, P1[3] = { 330, 400, 470 };
	int f, n = 0, i;
	for (f = 0; f < V_FLOORS; f++)
	{
		if (!(vaningsdata[f].tags & TAG_GARAGE)) continue;
		if (strcmp(vaningsdata[f].etikett, "P2") == 0) for (i = 0; i < 6; i++) { fl[n] = f; xs[n++] = P2[i]; }
		if (strcmp(vaningsdata[f].etikett, "P1") == 0) for (i = 0; i < 3; i++) { fl[n] = f; xs[n++] = P1[i]; }
	}
	return n;
}

int autoPlats(int id, int *floor, double *x)
{
	int i;
	for (i = 0; i < nbilar; i++) if (bilar[i].id == id) { *floor = bilar[i].floor; *x = bilar[i].x; return 1; }
	return 0;
}
static Bil *bil(int id)
{
	int i;
	for (i = 0; i < nbilar; i++) if (bilar[i].id == id) return &bilar[i];
	return 0;
}

int arriveByCar(Person *p, int parked)
{
	int fl[16], n, i, k, nf = 0, fria[16], val;
	double xs[16];
	Bil *a;
	n = slotList(fl, xs);
	for (i = 0; i < n; i++)
	{
		int upptagen = 0;
		for (k = 0; k < nbilar; k++) if (bilar[k].floor == fl[i] && bilar[k].slot == xs[i]) upptagen = 1;
		if (!upptagen) fria[nf++] = i;
	}
	if (!nf) return 0;
	val = fria[s_pick(LI_, nf)];
	if (nbilar == 64) return 0;
	a = &bilar[nbilar++];
	a->id = nextAutoId++; a->floor = fl[val]; a->slot = xs[val]; a->x = parked ? xs[val] : -140;
	a->state = parked ? BIL_PARKED : BIL_IN; a->owner = p->id;
	a->farg = (int)s_pick(LI_, 8);    /* färgen (CAR_COLORS) */
	p->autoId = a->id; p->exitFloor = a->floor; p->floor = a->floor;
	if (!parked)
	{
		setTripDefault(p, p->goal, p->why);
		p->state = P_INCAR; p->x = a->x;
		S.stats.carsIn++;
		pev(p, "K\232r in i garaget p\214 {0} och parkerar", vaning_et(a->floor));
	}
	return 1;
}

static void autoTick(double dt)
{
	int i, k = 0;
	for (i = 0; i < nbilar; i++)
	{
		Bil *a = &bilar[i];
		if (a->state == BIL_IN)
		{
			a->x = a->x + 170 * dt < a->slot ? a->x + 170 * dt : a->slot;
			if (a->x >= a->slot)
			{
				int j;
				a->state = BIL_PARKED;
				for (j = 0; j < S.npeople; j++)
				{
					Person *q = S.people[j];
					if (q->id == a->owner) { if (q->state == P_INCAR) { q->state = P_TOQUEUE; q->x = a->x + 22; } break; }
				}
			}
		}
		else if (a->state == BIL_OUT) a->x -= 170 * dt;
	}
	for (i = 0; i < nbilar; i++) if (bilar[i].x > -170) bilar[k++] = bilar[i];
	nbilar = k;
}

void leaveBuilding(Person *p)
{
	/* utrymd vid brand: väntar på återsamlingsplatsen utanför entrén och går in igen när branden är släckt */
	if (p->evac && S.fire.finns && p->floor == V_LOBBY && !p->role && !p->vip && !p->movedOut
		&& (p->kind == SORT_EMP || p->kind == SORT_VIS || p->kind == SORT_RES))
	{
		p->state = P_ASSEMBLY; p->backAt = UNDEF; S.fire.assembled++;
		pev(p, "Ute! V\212ntar p\214 \214tersamlingsplatsen utanf\232r entr\216n tills branden \212r sl\212ckt");
		return;
	}
	if (p->autoId) { Bil *a = bil(p->autoId); if (a) a->state = BIL_OUT; p->autoId = 0; }
	if (p->kind == SORT_RES && !p->movedOut)
	{
		int i;
		const Rutinsteg *ev = 0;
		for (i = 0; i < p->nsched; i++) if (!p->sched[i].done && p->sched[i].go == -2) { ev = &p->sched[i]; break; }
		p->state = P_AWAY; p->returnAt = ev ? ev->at : 99; p->spot = 0;
		if (ev) pev(p, "G\214r ut \341 {0}{1}", p->why ? p->why : "", T_in(Tx(" \320 tillbaka ca {0}", klocka(ev->at))));
		else pev(p, "G\214r ut \341 {0}{1}", p->why ? p->why : "", "");
		logg(LOGG_PERSON, -1, p->id, "{0} g\214r hemifr\214n \341 {1}", pnamn(p), p->why ? p->why : "");
		return;
	}
	moverLeaves(p);
	p->dead = 1;
	pev(p, p->movedOut ? "Flyttar h\212rifr\214n \320 hejd\214 huset!" : "L\212mnar huset \320 hejd\214!");
	if (p->exitFloor != V_LOBBY) logg(LOGG_PERSON, -1, p->id, "{0} l\212mnar huset{1}", pnamn(p), T_in(Tx(" (fr\214n {0})", vaning_et(p->exitFloor))));
	else logg(LOGG_PERSON, -1, p->id, "{0} l\212mnar huset{1}", pnamn(p), "");
}

/* branden är släckt: tillbaka in från återsamlingsplatsen – dit man var på väg, eller hem om det har blivit sent */
void backFromAssembly(Person *p)
{
	p->evac = 0; p->state = P_TOQUEUE; p->floor = V_LOBBY; p->x = -30 - s_rand(LI_, 0, 30);
	if (p->guest && p->touring) { p->evacFrom = SAKNAS; setTrip(p, V_LOBBY, "Tillbaka in efter branden \320 guiden v\212ntar", 0); return; }
	if (!fireReturn(p, "Tillbaka in efter branden")) leaveBuilding(p);
}
/* efter branden: p går tillbaka dit hen var (evacFrom); 0 om det inte finns något att gå tillbaka till */
int fireReturn(Person *p, const char *why)
{
	double h = hour();
	int to = p->evacFrom;
	p->evacFrom = SAKNAS;
	if (to == SAKNAS || to == V_LOBBY || to == p->exitFloor || h >= 21 || (!floorOpen(to, h) && to != p->home)) return 0;
	setTrip(p, to, why, 0);
	pev(p, "Branden \212r sl\212ckt \320 g\214r in igen till {0}", vaning_et(to));
	return 1;
}

/* ---------- leveransbilen ---------- */
static struct { int finns; double x; int state; int sent; } truck;

/* för grafiken: bilarna på väg in och ut, leveransbilen och helikoptern */
int liv_bil(int i, double *x, double *slot, int *state, int *farg)
{
	if (i >= nbilar) return 0;
	*x = bilar[i].x; *slot = bilar[i].slot; *state = bilar[i].state; *farg = bilar[i].farg;
	return 1;
}
int liv_truck(double *x, int *state) { if (!truck.finns) return 0; *x = truck.x; *state = truck.state; return 1; }

int truckAtDock(void) { return truck.finns && truck.state != BIL_OUT; }

static void spawnCourier(void)
{
	int open[V_FLOORS + 1], no = openFloors(hour(), open), goals[V_FLOORS + 1], ng = 0, i, g;
	Person *p;
	int sky = floorWithTag(TAG_SKY);
	for (i = 0; i < no; i++) if (open[i] != sky) goals[ng++] = open[i];
	if (!ng) return;
	p = makePerson(SORT_STAFF, V_DOCK, truck.x + 150, 0);
	p->role = ROLL_BUD; p->exitFloor = V_DOCK; p->cargo.kind = LAST_PAKET; p->cargo.kg = 40;
	g = goals[s_pick(BUD_, ng)];
	{ Text t = Tx("Levererar paket till {0}", vaningsdata[g].kort); setTripDefault(p, g, T_str(&t)); }
	S.people[S.npeople++] = p; truck.sent++;
	pev(p, "Lastar av paket vid lastkajen \341 {0} ({1})", p->why ? p->why : "", vaning_et(g));
	logg(LOGG_PERSON, -1, p->id, "{0} levererar till {1} \320 tar varuhissen", pnamn(p), vaning_et(g));
}

static int truckNoted;   /* (S.move.notes.truck: sägs en gång per flytt) */
int truckWaitNoted(void) { return truckNoted; }
static void truckTick(double dt)
{
	double h = hour();
	if (!moveOn()) truckNoted = 0;
	if (!truck.finns && h >= 8 && h < 11.5)
	{
		if (moveOn()) { if (!truckNoted) { truckNoted = 1; logg(LOGG_ALERT, -1, -1, "Leveransbilen f\214r v\212nta p\214 gatan \320 flyttbilen st\214r vid lastkajen, buden kommer senare"); } return; }
		if (heistVanAtDock()) return;   /* (kuppens skåpbil står vid kajen) */
		truck.finns = 1; truck.x = -260; truck.state = BIL_IN; truck.sent = 0;
		logg(LOGG_SYS, -1, -1, "Leveransbilen backar in vid lastkajen p\214 P1");
		return;
	}
	if (!truck.finns) return;
	if (truck.state == BIL_IN) { truck.x = truck.x + 150 * dt < 70 ? truck.x + 150 * dt : 70; if (truck.x >= 70) truck.state = BIL_PARKED; }
	else if (truck.state == BIL_PARKED)
	{
		int busy = 0, i;
		for (i = 0; i < S.npeople; i++) if (S.people[i]->role == ROLL_BUD) busy++;
		if (h < 11.5) { double r = s_rng(BUD_); if (busy < 3 && r < 0.03 * pace(h) * dt) spawnCourier(); }
		if (h >= 12 && busy == 0) { truck.state = BIL_OUT; logg(LOGG_SYS, -1, -1, "Leveransbilen k\232r iv\212g"); }
	}
	else if (truck.state == BIL_OUT) { truck.x -= 150 * dt; if (truck.x < -300) truck.finns = 0; }
}

/* ---------- de boende ---------- */
/* go i rutinen: -1 = out, -2 = home, annars en våning (roof) */
#define GO_OUT (-1)
#define GO_HOME (-2)

static void steg(Person *p, double at, int go, const char *why)
{
	Rutinsteg *r = &p->sched[p->nsched++];
	r->at = at; r->go = go; r->why = why; r->done = 0;
}

static void routine(Person *p, const char *type)
{
	int roof = floorWithTag(TAG_ROOF);
	Strom *L = LI_;
	p->nsched = 0;
	if (strcmp(type, "worker") == 0)
	{
		double a, b;
		p->wake = s_rand(L, 6.2, 6.8); p->sleepAt = s_rand(L, 22.5, 23.5);
		a = s_rand(L, 7, 8.3); b = s_rand(L, 16.5, 18.3);
		steg(p, a, GO_OUT, "Till jobbet"); steg(p, b, GO_HOME, "Hem fr\214n jobbet");
		if (s_rng(L) < 0.35)
		{
			double c = s_rand(L, 18.6, 19.2), d = s_rand(L, 19.4, 19.9);
			steg(p, c, roof, "Kv\212llssol p\214 takterrassen"); steg(p, d, GO_HOME, "Hem fr\214n takterrassen");
		}
	}
	else if (strcmp(type, "child") == 0)
	{
		double a, b, c, d;
		p->wake = s_rand(L, 6.6, 7); p->sleepAt = s_rand(L, 19.8, 20.3);
		a = s_rand(L, 7.4, 7.8); b = s_rand(L, 15, 15.5); c = s_rand(L, 16, 16.8); d = s_rand(L, 17.5, 18);
		steg(p, a, GO_OUT, "Till skolan"); steg(p, b, GO_HOME, "Hem fr\214n skolan");
		steg(p, c, roof, "Leker p\214 takterrassen"); steg(p, d, GO_HOME, "Middag!");
	}
	else if (strcmp(type, "student") == 0)
	{
		double a, b, c, d;
		p->wake = s_rand(L, 8.3, 9); p->sleepAt = s_rand(L, 25.5, 27.5);
		a = s_rand(L, 9.3, 10.5); b = s_rand(L, 15.5, 17); c = s_rand(L, 21, 22); d = s_rand(L, 24, 25.5);
		steg(p, a, GO_OUT, "Till f\232rel\212sningen"); steg(p, b, GO_HOME, "Hem fr\214n skolan");
		steg(p, c, GO_OUT, "Ut och festar"); steg(p, d, GO_HOME, "Hem fr\214n festen (tyst i hissen \311)");
	}
	else if (strcmp(type, "pensioner") == 0)
	{
		double a, b, c, d;
		p->wake = s_rand(L, 6.5, 7.2); p->sleepAt = s_rand(L, 21, 22);
		a = s_rand(L, 10, 10.8); b = s_rand(L, 11.5, 12.2); c = s_rand(L, 14, 14.5); d = s_rand(L, 15, 15.6);
		steg(p, a, GO_OUT, "Handlar p\214 torget"); steg(p, b, GO_HOME, "Hem med matkassarna");
		steg(p, c, roof, "Vattnar tomaterna p\214 taket"); steg(p, d, GO_HOME, "Eftermiddagskaffe hemma");
	}
	else if (strcmp(type, "vd") == 0)
	{
		double a, b;
		p->wake = s_rand(L, 5.9, 6.2); p->sleepAt = s_rand(L, 23.2, 24);
		a = s_rand(L, 6.5, 7); b = s_rand(L, 20, 21);
		steg(p, a, GO_OUT, "Tidigt frukostm\232te p\214 stan"); steg(p, b, GO_HOME, "Hem efter en l\214ng dag");
	}
	else if (strcmp(type, "artist") == 0)
	{
		double a, b, c, d;
		p->wake = s_rand(L, 10.5, 11.5); p->sleepAt = s_rand(L, 26.5, 28);
		a = s_rand(L, 12.5, 13); b = s_rand(L, 14, 14.5); c = s_rand(L, 21.5, 22.5); d = s_rand(L, 24.5, 26);
		steg(p, a, roof, "Skissar utsikten fr\214n taket"); steg(p, b, GO_HOME, "Tillbaka till atelj\216n");
		steg(p, c, GO_OUT, "Vernissage p\214 stan"); steg(p, d, GO_HOME, "Hem fr\214n vernissagen");
	}
	else { p->wake = 7; p->sleepAt = 23; }
	/* ev.sort((a, b) => a.at - b.at): stabil insättningssortering */
	{
		int i, j;
		for (i = 1; i < p->nsched; i++)
		{
			Rutinsteg x = p->sched[i];
			for (j = i; j > 0 && p->sched[j - 1].at > x.at; j--) p->sched[j] = p->sched[j - 1];
			p->sched[j] = x;
		}
	}
}

const Plats *homeSpot(Person *p)
{
	const Platslista *l = &platser[p->home];
	const Plats *mine[16], *want[16];
	int nm = 0, nw = 0, i;
	for (i = 0; i < l->n; i++) if (l->p[i].apt == p->apt) mine[nm++] = &l->p[i];
	for (i = 0; i < nm; i++)
	{
		long o = occOf(mine[i]);
		if (!!mine[i]->bed == !!p->sleeping && (o == 0 || o == p->id)) want[nw++] = mine[i];
	}
	return nw ? want[s_pick(LI_, nw)] : mine[s_pick(LI_, nm)];
}

/* hushållen per bostadsvåning: [vänster lägenhet, höger lägenhet] */
static const char *const HUSHALL[3][2][3] = {
	{ { "worker:bil", "worker", "child" }, { "student", 0, 0 } },
	{ { "pensioner", 0, 0 }, { "worker:bil", "worker", 0 } },
	{ { "vd:bil", 0, 0 }, { "artist", 0, 0 } },
};

static int bor(int f, int apt)
{
	int i;
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->kind == SORT_RES && !p->dead && p->home == f && p->apt == apt) return 1; }
	return 0;
}
static void makeResidentsOnly(int bara_tomma);
static void makeResidents(void) { makeResidentsOnly(0); }
static void makeResidentsOnly(int bara_tomma)
{
	int homes[V_FLOORS], nh = 0, i, apt, m, f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & TAG_HOME) homes[nh++] = f;
	for (i = 0; i < 3; i++)
	{
		if (i >= nh) continue;
		f = homes[i];
		for (apt = 0; apt < 2; apt++)
		{
			if (bara_tomma && bor(f, apt)) continue;
			for (m = 0; m < 3 && HUSHALL[i][apt][m]; m++)
			{
				const char *def = HUSHALL[i][apt][m];
				static const char *const TYPER[6] = { "worker", "child", "student", "pensioner", "vd", "artist" };
				const char *typ = "worker";
				const char *kolon = strchr(def, ':');
				Person *p = makePerson(SORT_RES, f, 0, 0);
				const Plats *s;
				size_t n = kolon ? (size_t)(kolon - def) : strlen(def);
				int t;
				for (t = 0; t < 6; t++) if (strlen(TYPER[t]) == n && !strncmp(TYPER[t], def, n)) typ = TYPER[t];   /* (rtype pekar på en fast sträng) */
				p->home = f; p->apt = apt; p->rtype = typ; p->child = strcmp(typ, "child") == 0; p->goal = f; p->dest = f;
				castResident(p);
				routine(p, typ);
				p->why = "Hemma";
				p->sleeping = 1;
				if (kolon) { p->hasCar = 1; arriveByCar(p, 1); }
				p->floor = f;
				s = homeSpot(p);
				p->spot = s; setOcc(s, p->id); p->x = s->x; p->state = P_OFFICE; p->timer = s_rand(LI_, 1, 5);
				p->face = s->face ? s->face : 1;
				S.people[S.npeople++] = p;
			}
		}
	}
}

void resNext(Person *p, double h, Nasta *n)
{
	int i, shouldSleep;
	const Plats *s;
	n->ok = 0;
	if (p->moving && movingResNext(p, n))
	{
		for (i = 0; i < p->nsched; i++) if (p->sched[i].at <= h) p->sched[i].done = 1;
		return;
	}
	for (i = 0; i < p->nsched; i++)
	{
		Rutinsteg *ev = &p->sched[i];
		if (ev->done || ev->at > h) continue;
		ev->done = 1;
		if (ev->go == GO_OUT) { p->sleeping = 0; n->ok = 1; n->f = p->exitFloor; n->why = ev->why; n->leaving = -1; return; }
		if (ev->go == GO_HOME) { if (p->floor != p->home) { n->ok = 1; n->f = p->home; n->why = ev->why; n->leaving = -1; } return; }
		if (ev->go >= 0 && (floorOpen(ev->go, h) || vaningsdata[ev->go].tags & TAG_ROOF) && p->floor != ev->go)
		{ n->ok = 1; n->f = ev->go; n->why = ev->why; n->leaving = -1; }
		return;
	}
	if (p->floor != p->home) return;
	shouldSleep = h >= p->sleepAt || h < p->wake;
	if (shouldSleep != !!p->sleeping) { p->sleeping = (char)shouldSleep; pev(p, shouldSleep ? "L\212gger sig och somnar " : "Vaknar och g\212spar "); }
	s = homeSpot(p);
	if (s != p->spot)
	{
		if (p->spot && occOf(p->spot) == p->id) setOcc(p->spot, 0);
		p->spot = s; setOcc(s, p->id); p->x = s->x; p->face = s->face ? s->face : 1;
	}
}

static void awayTick(Person *p)
{
	int i;
	const Rutinsteg *ev = 0;
	if (hour() < p->returnAt || S.fire.finns) return;   /* vid brand släpps ingen in */
	for (i = 0; i < p->nsched; i++) if (!p->sched[i].done && p->sched[i].go == GO_HOME) { ev = &p->sched[i]; p->sched[i].done = 1; break; }
	p->floor = V_LOBBY; p->exitFloor = V_LOBBY; p->x = -30 - s_rand(LI_, 0, 20);
	setTripDefault(p, p->home, ev ? ev->why : "Hem");
	if (p->hasCar && !arriveByCar(p, 0)) p->exitFloor = V_LOBBY;
	pev(p, "Kommer hem \341 {0}", p->why ? p->why : "");
	logg(LOGG_PERSON, -1, p->id, "{0} kommer hem till {1}", pnamn(p), vaning_et(p->home));
}

/* ---------- VIP-besök med helikopter ---------- */
typedef struct { double at; int goal; char done; } Vipbesok;
static Vipbesok vip[3];   /* (det tredje: spelarens oanmälda besök, vipNow) */
static int nvip;
static struct { int finns, state; double y; int besok; } heli;
int heli_syns(void) { return heli.finns; }   /* (tidslinjen i panelen) */
enum { HELI_LAND, HELI_PARKED, HELI_LEAVE };
/* helikoptern för regissören: 0 = ingen, 1 = landar, 2 = står på taket, 3 = lyfter */
int heli_lage(void) { return heli.finns ? heli.state + 1 : 0; }

static const char *const VIP_NAMES[5] = { "VD Gunilla", "Ministern", "Rockstj\212rnan Ziggy", "Arvtagaren", "Astronauten" };
static void spawnVips(Vipbesok *v)
{
	int i;
	for (i = 0; i < 3; i++)
	{
		Person *p = makePerson(SORT_VIS, V_ROOF, 470 - i * 26, 0);
		p->vip = 1; p->exitFloor = V_ROOF;
		if (i == 0) { p->name = VIP_NAMES[s_pick(LI_, 5)]; p->look.tie = 1; p->look.shirt = 0x1b1033; }   /* pick(VIP_NAMES) */
		else { sprintf(p->namn, "Livvakt %d", i); p->name = p->namn; p->look.acc = 3; p->look.shirt = 0x2b2d6e; }
		setTripDefault(p, v->goal, 0);
		S.people[S.npeople++] = p;
		pev(p, "Kliver ur helikoptern p\214 taket \341 {0}", i == 0 ? T_in(Tx("VIP-bes\232k p\214 {0}", vaningsdata[v->goal].kort)) : "Eskorterar VIP:en");
	}
	S.stats.vips++;
	logg(LOGG_ALERT, -1, -1, "VIP-gruppen kliver ur helikoptern och ska till {0}", vaning_et(v->goal));
}

static void heliTick(double dt)
{
	double h = hour();
	int i;
	if (!heli.finns)
	{
		for (i = 0; i < nvip && !S.fire.finns; i++)   /* (vid brandlarm väntar helikoptern) */
			if (!vip[i].done && h >= vip[i].at)
			{
				vip[i].done = 1; heli.finns = 1; heli.state = HELI_LAND; heli.y = -260; heli.besok = i;
				logg(LOGG_ALERT, -1, -1, "En helikopter n\212rmar sig takterrassen \320 VIP-bes\232k till {0}!", vaningsdata[vip[i].goal].kort);
				break;
			}
		return;
	}
	if (heli.state == HELI_LAND)
	{
		heli.y = heli.y + 90 * dt < 0 ? heli.y + 90 * dt : 0;
		if (heli.y >= 0) { heli.state = HELI_PARKED; spawnVips(&vip[heli.besok]); }
	}
	else if (heli.state == HELI_PARKED)
	{
		int nagon = 0;
		for (i = 0; i < S.npeople; i++) if (S.people[i]->vip) nagon = 1;
		if (!nagon) { heli.state = HELI_LEAVE; logg(LOGG_SYS, -1, -1, "Helikoptern lyfter fr\214n taket"); }
	}
	else if (heli.state == HELI_LEAVE) { heli.y -= 110 * dt; if (heli.y < -300) heli.finns = 0; }
}

void lifeReset(void)
{
	int bank = floorWithTag(TAG_BANK), law = floorWithTag(TAG_LAW), off[V_FLOORS];
	officeFloors(off);
	nbilar = 0; nextAutoId = 1; truck.finns = 0; heli.finns = 0;
	vip[0].at = s_rand(LI_, 10.8, 11.6); vip[0].goal = bank >= 0 ? bank : off[0]; vip[0].done = 0;
	vip[1].at = s_rand(LI_, 15, 15.8); vip[1].goal = law >= 0 ? law : off[0]; vip[1].done = 0;
	nvip = V_ROOF < 0 ? 0 : 2;
	makeResidents();
}

/* mjukt dygnsskifte (lifeRoll): nya VIP-besök, de boende får en ny dag, tomma lägenheter får nya hyresgäster */
void lifeRoll(void)
{
	int bank = floorWithTag(TAG_BANK), law = floorWithTag(TAG_LAW), off[V_FLOORS], i, k, before;
	officeFloors(off);
	vip[0].at = s_rand(LI_, 10.8, 11.6); vip[0].goal = bank >= 0 ? bank : off[0]; vip[0].done = 0;
	vip[1].at = s_rand(LI_, 15, 15.8); vip[1].goal = law >= 0 ? law : off[0]; vip[1].done = 0;
	nvip = V_ROOF < 0 ? 0 : 2;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->kind != SORT_RES || p->dead) continue;
		routine(p, p->rtype);
		if (p->state == P_AWAY)
		{
			double r = DEF(p->returnAt) ? p->returnAt : 99;
			if (r > 30.5) r = 30.5;
			r -= 24; if (r < 6) r = 6;
			p->returnAt = r;
			for (k = p->nsched; k > 0; k--) p->sched[k] = p->sched[k - 1];
			p->sched[0].at = r; p->sched[0].go = GO_HOME; p->sched[0].why = "Hem efter natten ute"; p->sched[0].done = 0;
			p->nsched++;
		}
	}
	before = S.npeople;
	makeResidentsOnly(1);
	if (S.npeople > before) logg(LOGG_SYS, -1, -1, "Nya hyresg\212ster har flyttat in i den tomma l\212genheten");
}

void lifeTick(double dt)
{
	int i;
	autoTick(dt);
	if (V_DOCK >= 0) truckTick(dt);
	if (V_ROOF >= 0) heliTick(dt);
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_AWAY) awayTick(S.people[i]);
}

/* spelaren: en helikopter med VIP-besök landar nu (om taket är ledigt) */
int vipNow(void)
{
	int off[V_FLOORS], no, i;
	if (V_ROOF < 0 || heli.finns || S.fire.finns) return 0;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->vip) return 0;
	no = officeFloors(off);
	vip[2].at = hour(); vip[2].goal = off[s_pick(LI_, no)]; vip[2].done = 1;
	heli.finns = 1; heli.state = HELI_LAND; heli.y = -260; heli.besok = 2;
	logg(LOGG_ALERT, -1, -1, "En helikopter n\212rmar sig takterrassen \320 oanm\212lt VIP-bes\232k till {0}!", vaningsdata[vip[2].goal].kort);
	return 1;
}

int liv_heli(double *y, int *state) { if (!heli.finns) return 0; *y = heli.y; *state = heli.state; return 1; }
