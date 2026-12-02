/*
 * Människorna (people.js): vem som kommer, resvägen med hissbyten, kön, trappan, platserna och besluten.
 *
 * Slumptalen dras i samma ordning som i JS. Det gäller också där JS drar dem i argument (makePerson('emp', …,
 * -30 - G.rand(0, 20), G) drar x före makePerson) och i objektliteraler som räknar ut alla värden fast bara ett
 * används (rollernas timrar i exitDone).
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

static Strom *FO_, *G_, *G2_;             /* stream('folk'), stream('gestalt'), stream('inkallade') */
static const char *pool[NAMN_ANTAL];
static int npool;

#define STAIRS_UP 1
#define STAIRS_DOWN 2
#define STAIRS_IMPATIENT_UP 2
#define STAIRS_IMPATIENT_DOWN 4

void folk_init(void)
{
	int i;
	if (!FO_) { FO_ = strom("folk"); G_ = strom("gestalt"); G2_ = strom("inkallade"); }
	npool = 0;
	for (i = 0; i < NAMN_ANTAL; i++) if (!namnUpptaget(namnlista[i])) pool[npool++] = namnlista[i];
}

/* ---------- våningarna ---------- */
int floorOpen(int f, double h)
{
	const Vaningsdata *v = &vaningsdata[f];
	return v->oppnar < 0 || (h >= v->oppnar && h < v->stanger);
}
static int harTider(int f) { return vaningsdata[f].oppnar >= 0; }

int officeFloors(int *ut)
{
	int f, n = 0;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & TAG_OFFICE) ut[n++] = f;
	return n;
}
static int floorWithTag(unsigned long tag)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & tag) return f;
	return -1;
}

/* OFFICE_FLOORS.concat(CAFE).filter(öppet nu och om 1,2 timmar) */
int openFloors(double h, int *ut)
{
	int alla[V_FLOORS + 1], n = officeFloors(alla), k = 0, i;
	alla[n++] = V_CAFE;
	for (i = 0; i < n; i++) if (floorOpen(alla[i], h) && floorOpen(alla[i], h + 1.2)) ut[k++] = alla[i];
	return k;
}

/* ---------- platserna (S.occ) ---------- */
int platsIndex(const Plats *s, int *f, int *i)
{
	int k;
	for (k = 0; k < V_FLOORS; k++)
		if (platser[k].n && s >= platser[k].p && s < platser[k].p + platser[k].n) { *f = k; *i = (int)(s - platser[k].p); return 1; }
	return 0;
}
long occOf(const Plats *s)
{
	int f, i;
	return platsIndex(s, &f, &i) ? S.occ[f][i] : 0;
}
void setOcc(const Plats *s, long id)
{
	int f, i;
	if (platsIndex(s, &f, &i)) S.occ[f][i] = (int)id;
}
static int tillfallig(Person *p) { return p->spot == &p->egen.p; }

/* ---------- utseendet och namnet ---------- */
static const unsigned long SKIN[6] = { 0xffdbb8, 0xf6c48f, 0xd9a066, 0xa8693f, 0x7a4a2a, 0xffe4c8 };
static const unsigned long SHIRT[9] = { 0xff6fb5, 0x4dd2ff, 0x7cf06b, 0xffd23f, 0xff8c42, 0xb388ff, 0x2ec4b6, 0xff5d73, 0xffffff };
static const unsigned long PANTS[6] = { 0x2b2d6e, 0x3a3a3a, 0x6b4f2a, 0x1f6f8b, 0x5a2a6e, 0x2f5d3a };
static const unsigned long HAIR_NAT[6] = { 0x2a1a10, 0x5a3412, 0xd9a441, 0xb8461f, 0x1b1033, 0xe8e8e8 };
static const unsigned long HAIR_FUN[3] = { 0x3f7cff, 0xff4fa3, 0x7cf06b };
static const int ACC[9] = { 0, 0, 1, 1, 2, 2, 3, 4, 5 };

static void makeLook(Strom *G, Utseende *l)
{
	l->skin = SKIN[s_pick(G, 6)];
	l->shirt = SHIRT[s_pick(G, 9)];
	l->pants = PANTS[s_pick(G, 6)];
	l->hair = (int)s_randi(G, 0, 6);
	l->hairC = s_rng(G) < 0.12 ? HAIR_FUN[s_pick(G, 3)] : HAIR_NAT[s_pick(G, 6)];
	l->tie = s_rng(G) < 0.35;
	l->tieC = SHIRT[s_pick(G, 9)];
	l->stripe = s_rng(G) < 0.5;
	l->acc = ACC[s_pick(G, 9)];
}

static int namnAnvant(const char *n)
{
	int i;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->name && strcmp(S.people[i]->name, n) == 0) return 1;
	return 0;
}

/* freeName: ett namn som ingen i huset bär just nu (annars med en bokstav efter: Lisa B) */
static const char *freeName(Strom *G, char *buf)
{
	static const char SUFFIX[] = "BCDEFGHJKLMNOPRST";
	const char *fria[NAMN_ANTAL], *base;
	int nf = 0, i;
	double r;
	for (i = 0; i < npool; i++) if (!namnAnvant(pool[i])) fria[nf++] = pool[i];
	r = s_rng(G);
	if (nf) return fria[(int)floor(r * nf)];
	base = pool[(int)floor(r * npool)];
	for (i = 0; SUFFIX[i]; i++)
	{
		strcpy(buf, base);
		strcat(buf, " ");
		buf[strlen(buf) + 1] = 0;
		buf[strlen(buf)] = SUFFIX[i];
		if (!namnAnvant(buf)) return buf;
	}
	{
		char nr[16];
		long id = S.nextId, k = 0;
		char tmp[16];
		do { tmp[k++] = (char)('0' + id % 10); id /= 10; } while (id);
		for (i = 0; i < k; i++) nr[i] = tmp[k - 1 - i];
		nr[k] = 0;
		strcpy(buf, base); strcat(buf, " "); strcat(buf, nr);
	}
	return buf;
}

/* Personerna ligger i en pool med MAXFOLK platser; en plats blir ledig när personen har lämnat huset och tagits
 * bort ur S.people (folk_frigor). Ingen pekar på en borttagen person: de som pekar på personer (hissarna, platserna)
 * släpper dem innan personen lämnar huset, och delsystemen minns personer med id. */
static Person poolen[MAXFOLK];
static char upptagen[MAXFOLK];

void folk_tom(void) { memset(upptagen, 0, sizeof(upptagen)); }
void folk_frigor(Person *p) { if (p >= poolen && p < poolen + MAXFOLK) upptagen[p - poolen] = 0; }

static Person *blankPerson(int kind, int floor, double x)
{
	Person *p;
	int i;
	for (i = 0; i < MAXFOLK && upptagen[i]; i++) ;
	if (i == MAXFOLK) i = 0;   /* (fler än MAXFOLK samtidigt händer inte: MAXP är 240 för dem som kommer av sig själva) */
	upptagen[i] = 1;
	p = &poolen[i];
	memset(p, 0, sizeof(*p));
	p->id = S.nextId++; p->kind = kind; p->floor = floor; p->x = x; p->tx = x; p->dest = 0; p->dir = 0; p->state = P_TOQUEUE;
	p->face = 1; p->speedMul = 1; p->depth = -3;
	p->car = 0; p->assigned = SAKNAS; p->spot = 0;
	p->patience = 10; p->kg = 75; p->exitFloor = V_LOBBY; p->fit = 0.5; p->space = 7;
	/* valfria fält: undefined */
	p->goal = SAKNAS; p->role = ROLL_INGEN; p->cast = -1; p->crewId = -1; p->breakF = SAKNAS; p->homeSpot = SAKNAS;
	p->home = SAKNAS; p->apt = SAKNAS; p->autoId = 0; p->bank = SAKNAS; p->avoid = SAKNAS;
	p->kickedE = p->crowdSkipE = -1; p->offCar = p->offAt = SAKNAS; p->evacFrom = SAKNAS; p->job = SAKNAS; p->item = SAKNAS;
	p->keys = SAKNAS; p->ropeF = SAKNAS; p->dutyF = SAKNAS; p->dutyX = UNDEF;
	p->breakUntil = p->watch = p->wake = p->sleepAt = p->returnAt = p->leaveAt = p->lunchAt = p->backAt = UNDEF;
	p->fixAt = p->etaAt = p->lastWait = p->retypeAt = p->escT = p->nearX = p->boardAt = p->trapT = p->darkNoted = UNDEF;
	p->workT = p->talkedInc = p->sayUntil = UNDEF;
	return p;
}

Person *makePersonBlank(int kind, int floor, double x) { return blankPerson(kind, floor, x); }

Person *makePerson(int kind, int vaning, double x, Strom *G)
{
	const char *name;
	double walkPhase, speedMul, depth, patience, kg, fit;
	int space, polite;
	Utseende look;
	Person *p;
	char buf[24];
	if (!G) G = G2_;
	name = freeName(G, buf);
	walkPhase = s_rng(G) * 6;
	speedMul = s_rand(G, 0.85, 1.15);
	depth = s_rand(G, -7, 0);
	makeLook(G, &look);
	patience = s_rand(G, 5, 15);
	kg = (double)jsround(s_rand(G, 55, 105));
	fit = s_rng(G);
	space = 6 + (int)floor(s_rng(G) * 4);
	polite = s_rng(G) < 0.2;
	p = blankPerson(kind, vaning, x);
	if (name == buf) { strcpy(p->namn, buf); p->name = p->namn; } else p->name = name;
	p->walkPhase = walkPhase; p->speedMul = speedMul; p->depth = depth; p->look = look;
	p->patience = patience; p->kg = kg; p->fit = fit; p->space = space; p->polite = (char)polite;
	return p;
}

void withCargo(Person *p, int kind)
{
	static const double KG[] = { 0, 3, 8, 20, 60, 22, 6, 12, 7, 8, 1, 25 };
	p->cargo.kind = kind; p->cargo.kg = KG[kind];
}

double queueSpot(int f)
{
	int i, n = 0;
	double m;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->floor == f && (p->state == P_WAIT || p->state == P_TOQUEUE)) n++;
	}
	m = 60 + n * 9;
	return K_WAIT_X1 - s_rand(FO_, 0, m < 380 ? m : 380);
}

/* ---------- resvägen ---------- */
/* (en hiss som är reserverad för VIP-gruppen eller ambulansen räknas som ur drift för alla andra) */
static int down(int id, Person *p)
{
	Hiss *e = &S.elevators[id];
	return outLong(e) || (e->vipLock && !prio(p));
}

/* legs: nedre däcket (stops) och övre (upper) */
static int legOf(const Hissdata *d, int leg, int *ut)
{
	int n = 0, k;
	if (leg == 0) for (k = 0; k < d->nstops; k++) ut[n++] = d->stops[k];
	else for (k = 0; k < d->nupper; k++) ut[n++] = d->upper[k];
	return n;
}
static int nlegs(const Hissdata *d) { return d->nupper ? 2 : 1; }
static int inList(const int *a, int n, int f) { int i; for (i = 0; i < n; i++) if (a[i] == f) return 1; return 0; }

/* första delmålet på resvägen med minst antal byten (och kortast sträcka), eller SAKNAS */
static int route(int from, int goal, const int *lifts, int nl)
{
	int i, L, legs, k, g;
	int harB[V_FLOORS + 2], bLegs[V_FLOORS + 2], bDist[V_FLOORS + 2], bFirst[V_FLOORS + 2];
	int frontier[64], nf, next[64], nn;
	for (i = 0; i < nl; i++)
	{
		const Hissdata *d = &hissdata[lifts[i]];
		for (L = 0; L < nlegs(d); L++)
		{
			int leg[24], n = legOf(d, L, leg);
			if (inList(leg, n, from) && inList(leg, n, goal)) return goal;
		}
	}
	memset(harB, 0, sizeof(harB));
	harB[from] = 1; bLegs[from] = 0; bDist[from] = 0; bFirst[from] = -1;
	frontier[0] = from; nf = 1;
	for (legs = 1; legs <= 4 && nf; legs++)
	{
		nn = 0;
		for (k = 0; k < nf; k++)
		{
			int f = frontier[k], dist = bDist[f], first = bFirst[f];
			for (i = 0; i < nl; i++)
			{
				const Hissdata *d = &hissdata[lifts[i]];
				for (L = 0; L < nlegs(d); L++)
				{
					int leg[24], n = legOf(d, L, leg), j;
					if (!inList(leg, n, f)) continue;
					for (j = 0; j < n; j++)
					{
						int cl, cd, cf;
						g = leg[j];
						if (g == f) continue;
						cl = legs; cd = dist + (g > f ? g - f : f - g); cf = first < 0 ? g : first;
						if (!harB[g]) { harB[g] = 1; bLegs[g] = cl; bDist[g] = cd; bFirst[g] = cf; next[nn++] = g; }
						else if (bLegs[g] == legs && cd < bDist[g]) { bLegs[g] = cl; bDist[g] = cd; bFirst[g] = cf; }
					}
				}
			}
		}
		if (harB[goal]) return bFirst[goal];
		memcpy(frontier, next, nn * sizeof(int)); nf = nn;
	}
	return SAKNAS;
}

static int okLifts(Person *p, int *ut, int medDown)
{
	int i, n = 0;
	for (i = 0; i < HISSAR; i++) if (elevatorAllows(&hissdata[i], p) && (!medDown || !down(i, p))) ut[n++] = i;
	return n;
}

/* tar personen rulltrappan nu? inte när den är avspärrad, och står den still tar den som bär tungt eller ogärna går hissen */
static int escalatorOk(Person *p)
{
	return !escalatorClosed() && !(escalatorStopped() && p && ((p->cargo.kind && p->cargo.kg >= 15) || p->fit < 0.3));
}

static int upperDeckChoice(int goal, const int *ok, int nok)
{
	int up = V_SKY + 1, i, finns = 0;
	for (i = 0; i < nok; i++)
	{
		const Hissdata *d = &hissdata[ok[i]];
		if (d->deck2 && inList(d->upper, d->nupper, V_MEZZ) && inList(d->upper, d->nupper, up)) finns = 1;
	}
	if (!finns) return 0;
	if (goal == up) return 1;
	if (route(up, goal, ok, nok) == SAKNAS) return 0;
	if (costBased())
	{
		int qm = 0, ql = 0, esc = 0, k;
		for (k = 0; k < S.npeople; k++)
		{
			Person *q = S.people[k];
			if ((q->state == P_WAIT || q->state == P_TOQUEUE) && q->floor == V_MEZZ && q->dest == up) qm++;
			if ((q->state == P_WAIT || q->state == P_TOQUEUE) && q->floor == V_LOBBY && q->dest == V_SKY) ql++;
			if (q->escalator) esc++;
		}
		return qm + esc < ql;
	}
	return (goal - V_SKY) % 2 == 1;
}

int legDest(int from, int goal, Person *p)
{
	int ok[HISSAR], nok, plan, hop, alla[HISSAR], na;
	if (from == goal) return goal;
	nok = okLifts(p, ok, 1);
	plan = route(from, goal, ok, nok);
	if (plan != SAKNAS) hop = plan;
	else
	{
		na = okLifts(p, alla, 0);
		hop = route(from, goal, alla, na);
		if (hop == SAKNAS) hop = from != V_SKY ? V_SKY : goal;
	}
	if (V_MEZZ >= 0 && from == V_LOBBY && hop == V_SKY && goal > V_SKY && plan != SAKNAS && escalatorOk(p) && upperDeckChoice(goal, ok, nok))
		return V_MEZZ;
	return hop;
}

static int workingRoute(Person *p)
{
	int ok[HISSAR], nok = okLifts(p, ok, 1);
	return route(p->floor, p->goal, ok, nok) != SAKNAS;
}

/* ---------- rulltrappan ---------- */
static int escalatorHop(Person *p)
{
	return V_MEZZ >= 0 && p->goal != SAKNAS && !escalatorClosed()
		&& ((p->floor == V_LOBBY && p->dest == V_MEZZ && p->goal != V_MEZZ) || (p->floor == V_MEZZ && p->dest == V_LOBBY && p->fromUpper));
}
static void rideEscalator(Person *p)
{
	p->state = P_STAIRS; p->escalator = 1; p->fromUpper = 0; p->assigned = SAKNAS; p->car = 0; p->tx = K_STAIR_X;
	p->dir = sgn(p->dest - p->floor);
	S.stats.escalator++;
	pev(p, p->dest == V_MEZZ ? "Tar rulltrappan upp till mellanplanet \320 expressens \232vre d\212ck" : "Tar rulltrappan ner till entr\216n");
}
/* hur länge resan i rulltrappan tar: står den still går man – uppför flåsar man, och ju fler desto trängre */
static double escalatorTime(Person *p)
{
	if (!escalatorStopped()) return 1.6;
	return (p->dest > p->floor ? 6.5 : 4) + 0.8 * onEscalator(p);
}

/* ---------- resan ---------- */
void setTrip(Person *p, int goal, const char *why, int leaving)
{
	p->goal = goal; p->dest = legDest(p->floor, goal, p); p->dir = sgn(p->dest - p->floor);
	p->leaving = (char)leaving; p->assigned = SAKNAS;
	if (why && why != p->whyBuf) { strncpy(p->whyBuf, why, sizeof(p->whyBuf) - 1); p->whyBuf[sizeof(p->whyBuf) - 1] = 0; }
	p->why = why ? p->whyBuf : 0;
	p->state = P_TOQUEUE; p->tx = queueSpot(p->floor); p->mood = 0; p->bank = SAKNAS; p->fixAt = 0;
	if (goal == p->floor) arriveOnFloor(p);
	else if (escalatorHop(p)) rideEscalator(p);
}
void setTripDefault(Person *p, int goal, const char *why) { setTrip(p, goal, why, goal == p->exitFloor); }
static void setTripN(Person *p, Nasta *n) { if (n->leaving < 0) setTripDefault(p, n->f, n->why); else setTrip(p, n->f, n->why, n->leaving); }

const Plats *folk_egen(Person *p, double x, int k, int face, int win);
void releaseSpot(Person *p)
{
	const Plats *s = p->spot;
	if (s && !tillfallig(p) && occOf(s) == p->id) setOcc(s, 0);
	p->spot = 0;
}

/* en tillfällig plats (står i hallen …) */
static const Plats *egen(Person *p, double x, int k, int face, int win)
{
	memset(&p->egen, 0, sizeof(p->egen));
	p->egen.p.x = x; p->egen.p.k = k; p->egen.p.face = face; p->egen.p.win = win; p->egen.p.apt = -1;
	p->egen.aktiv = 1;
	return &p->egen.p;
}
const Plats *folk_egen(Person *p, double x, int k, int face, int win) { return egen(p, x, k, face, win); }
const char *folk_task(Person *p, const char *task)
{
	if (task != p->taskBuf) { strncpy(p->taskBuf, task, sizeof(p->taskBuf) - 1); p->taskBuf[sizeof(p->taskBuf) - 1] = 0; }
	return p->task = p->taskBuf;
}
const Plats *folk_desc(Person *p, const char *desc)
{
	if (!desc) p->egen.p.desc = 0;
	else
	{
		if (desc != p->egen.descBuf) { strncpy(p->egen.descBuf, desc, sizeof(p->egen.descBuf) - 1); p->egen.descBuf[sizeof(p->egen.descBuf) - 1] = 0; }
		p->egen.p.desc = p->egen.descBuf;
	}
	return &p->egen.p;
}

/* platsen som en ur personalen (crewSpot) eller en boende (homeSpot) valde: kopieras om den är tillfällig */
static const Plats *ta(Person *p, const Plats *s)
{
	int f, i;
	if (!s || platsIndex(s, &f, &i)) return s;
	if (s != &p->egen.p) { p->egen.p = *s; p->egen.aktiv = 1; }
	return folk_desc(p, s->desc);   /* (texten kan stå i en roterande buffert) */
}

static int fri(const Plats *s) { return !s->brk && !s->post && !s->mal && (s->k == PLATS_DOOR || occOf(s) == 0); }

static const Plats *pickSpot(Person *p, int f)
{
	const Platslista *list = &platser[f];
	const Plats *pref[32], *any[32], *s;
	int npr = 0, nan = 0, i, total;
	if (p->crewId >= 0) return ta(p, crewSpot(p, f));
	s = dutySpot(p, f);
	if (s) return ta(p, s);
	/* sysSpot i registrets ordning (kuppens gäng: steg 4f; hunden och de som jagar den) */
	if (p->robber) return heistSpot(p, f);
	if (p->dog) return dogSpot(p);
	if (p->chase) return chaseSpot(p);
	if (p->guest || p->touring)   /* (rundvisningen: gästen står bredvid guiden i hallen, visning.c) */
	{
		double x;
		int face;
		const char *d;
		if (visningSpotX(p, f, &x, &face, &d)) { egen(p, x, PLATS_STAND, face, SYNS_HALL); p->egen.p.tour = 1; return folk_desc(p, d); }
	}
	if (p->kind == SORT_RES && f == p->home) return homeSpot(p);
	if (p->role) for (i = 0; i < list->n; i++) if (list->p[i].roll == p->role) return &list->p[i];
	if (p->rescue || p->gondola) { egen(p, p->nearX, PLATS_STAND, 1, SYNS_HALL); return folk_desc(p, p->task); }   /* (räddningstjänsten syns i hallen) */
	/* (Stadsturen står ute på takterrassen och syns, stadstur.c) */
	if (p->tour)
	{
		double x;
		int face;
		const char *d;
		if (tourSpotX(p, f, &x, &face, &d)) { egen(p, x, PLATS_STAND, face, SYNS_HALL); return folk_desc(p, d); }
	}
	if (p->role)
	{
		double x = DEF(p->nearX) ? p->nearX : s_rand(FO_, 150, 470);
		int face = s_pick(FO_, 2) == 0 ? 1 : -1;
		egen(p, x, PLATS_STAND, face, SYNS_INGEN);
		/* (ROLE_SPOT_DESC i people.js) */
		return folk_desc(p, p->task ? p->task : p->role == ROLL_VAKTARE ? "Lyser med ficklampan och kollar att d\232rrarna \212r l\214sta"
			: p->role == ROLL_STADARE ? "Dammsuger och t\232mmer papperskorgar" : p->role == ROLL_NATTEKNIKER ? "K\232per kaffe ur automaten" : "Jobbar");
	}
	if (p->kind == SORT_EMP && f == p->home && p->homeSpot != SAKNAS && fri(&list->p[p->homeSpot])) return &list->p[p->homeSpot];
	for (i = 0; i < list->n; i++)
	{
		const Plats *q = &list->p[i];
		if (!fri(q)) continue;
		any[nan++] = q;
		if (p->kind == SORT_EMP ? q->staff : !q->staff) pref[npr++] = q;
	}
	total = npr ? npr : nan ? nan : 1;
	i = (int)s_pick(FO_, total);
	s = npr ? pref[i] : nan ? any[i] : 0;
	if (s) return s;
	{
		double x = s_rand(FO_, 170, 460);
		int face = s_pick(FO_, 2) == 0 ? 1 : -1;
		const Plats *t = egen(p, x, PLATS_STAND, face, SYNS_INGEN);
		p->egen.p.desc = "St\214r och v\212ntar p\214 en ledig plats";
		return t;
	}
}

void gotoSpot(Person *p, int f)
{
	p->spot = pickSpot(p, f);
	if (!tillfallig(p) && p->spot->k != PLATS_DOOR) setOcc(p->spot, p->id);
	p->tx = p->spot->x;
}

/* ---------- de som kommer ---------- */
static void addPerson(Person *p) { if (S.npeople < MAXFOLK) S.people[S.npeople++] = p; }
void folk_add(Person *p) { addPerson(p); }

Person *spawnEmployee(double trainX)
{
	int byTrain = DEF(trainX) && V_STATION >= 0, off[V_FLOORS], no, staff[32], ns = 0, i;
	double x = byTrain ? trainX : -30 - s_rand(G_, 0, 20), r;
	Person *p = makePerson(SORT_EMP, byTrain ? V_STATION : V_LOBBY, x, G_);
	if (byTrain) p->exitFloor = V_STATION;
	if (p->look.acc == 1) withCargo(p, LAST_PORTFOLJ); else if (p->look.acc == 5) withCargo(p, LAST_RYGGSACK);
	no = officeFloors(off);
	p->home = off[s_pick(G_, no)];
	for (i = 0; i < platser[p->home].n; i++) if (platser[p->home].p[i].staff) staff[ns++] = i;
	p->homeSpot = staff[s_pick(G_, ns)];
	r = s_rng(G_);
	p->leaveAt = r < 0.85 ? s_rand(G_, 15.8, 18.6) : r < 0.97 ? s_rand(G_, 19, 22.5) : s_rand(G_, 23, 27);
	if (p->leaveAt >= 19) p->overtime = 1;
	p->lunchAt = s_rng(G_) < 0.6 ? s_rand(G_, 11.2, 12.9) : 99;
	p->lunched = 0;
	{ Text t = Tx("Till jobbet p\214 {0}", vaningsdata[p->home].kort); setTripDefault(p, p->home, T_str(&t)); }
	if (!byTrain && s_rng(G_) < 0.35) arriveByCar(p, 0);
	addPerson(p);
	pev(p, "{0} \341 {1} ({2})", byTrain ? "Kliver av tunnelbanan" : "Kliver in i entr\216n", p->why ? p->why : "", vaning_et(p->home));
	logg(LOGG_PERSON, -1, p->id, "{0} anl\212nder{1} \341 ska till {2}", pnamn(p), byTrain ? " med tunnelbanan" : "", vaning_et(p->home));
	return p;
}

Person *spawnVisitor(int floor, double x, int dest, const char *why)
{
	double h = hour();
	int open[V_FLOORS + 1], no = openFloors(h, open), cand[V_FLOORS + 1], nc = 0, i;
	Person *p;
	if (dest != SAKNAS && dest != V_LOBBY && !(floorOpen(dest, h) && floorOpen(dest, h + 1.2))) dest = SAKNAS;
	if (dest == SAKNAS)
	{
		for (i = 0; i < no; i++) if (open[i] != floor) cand[nc++] = open[i];
		if (floor == V_LOBBY)
		{
			double r;
			int dentist = floorWithTag(TAG_DENTIST);
			if (!nc) return 0;
			r = s_rng(G_);
			if (r < 0.18 && inList(cand, nc, dentist)) dest = dentist;
			else if (r < 0.38 && inList(cand, nc, V_CAFE)) dest = V_CAFE;
			else dest = cand[s_pick(G_, nc)];
		}
		else dest = s_rng(G_) < 0.35 || !nc ? V_LOBBY : cand[s_pick(G_, nc)];
	}
	p = makePerson(SORT_VIS, floor, x, G_);
	setTripDefault(p, dest, why ? why : dest == V_LOBBY ? "Ska ut ur huset" : vaningsdata[dest].besok ? vaningsdata[dest].besok : "");
	addPerson(p);
	{
		char a[8];
		Text t = floor == V_LOBBY ? Tx("Kliver in i entr\216n") : Tx("Dyker upp p\214 v\214ning {0}", vaning_et(floor));
		pev(p, "{0} \341 {1} ({2})", T_in(t), p->why ? p->why : "", vaning_et(dest));
		strcpy(a, vaning_et(floor));
		logg(LOGG_PERSON, -1, p->id, "{0} dyker upp p\214 {1} \341 ska till {2}", pnamn(p), a, vaning_et(dest));
	}
	return p;
}

/* ---------- gå ---------- */
static int walk(Person *p, double dt, double speed)
{
	double dx = p->tx - p->x, st = speed * p->speedMul * dt;
	if (fabs(dx) <= st) { p->x = p->tx; return 1; }
	p->face = sgn(dx); p->x += p->face * st; p->walkPhase += dt * 10 * p->speedMul;
	return 0;
}

int liftsAvailable(void)
{
	int k;
	if (!S.power || (S.fire.finns && S.fire.mode == FM_RECALL)) return 0;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_NORMAL && !S.elevators[k].off && !S.elevators[k].hijack) return 1;
	return 0;
}

static int stranded(Person *p)
{
	int k;
	for (k = 0; k < HISSAR; k++) if (servesNow(&S.elevators[k], p)) return 0;
	return 1;
}

void rerouteStranded(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		int alt;
		double ws;
		if (p->state != P_WAIT || p->goal == SAKNAS || !stranded(p)) continue;
		alt = legDest(p->floor, p->goal, p);
		if (alt == p->dest) continue;
		{ char a[8]; strcpy(a, vaning_et(p->dest)); pev(p, "V\212gen via {0} \212r ur funktion \320 tar en annan v\212g via {1}", a, vaning_et(alt)); }
		ws = p->waitStart;
		setTrip(p, p->goal, p->why, p->leaving); p->keepWait = 1; p->waitStart = ws;
	}
}

/* ---------- trappan ---------- */
static int canWalk(Person *p) { return !p->vip && !p->evac && !p->dog && !(p->cargo.kind && p->cargo.kg >= 15) && p->goal != SAKNAS; }

static int stairsChoice(Person *p, int impatient)
{
	int span, dn, n;
	if (!canWalk(p) || !liftsAvailable() || p->tour || p->touring) return 0;
	span = p->goal - p->floor; dn = span < 0; n = span < 0 ? -span : span;
	if (!n) return 0;
	if (alwaysStairs(p) && !impatient)
	{
		S.stats.stairsChoice++; p->stairsByChoice = 1;
		{ Text t = Tx("{0} v\214ningar {1} till fots \320 som vanligt", taltext(n), dn ? "ner" : "upp"); toStairs(p, T_str(&t)); }
		say(p, REPLIK_STAIRS, 0);
		return 1;
	}
	if (!impatient)
	{
		if (n > (dn ? STAIRS_DOWN : STAIRS_UP) || p->fit < (dn ? 0.55 : 0.7)) return 0;
		S.stats.stairsChoice++; p->stairsByChoice = 1;
		{ Text t = n == 1 ? Tx("Det \212r bara en v\214ning \320 tar trappan {0}", dn ? "ner" : "upp") : Tx("Bara {0} v\214ningar ner \320 tar trappan", taltext(n)); toStairs(p, T_str(&t)); }
		return 1;
	}
	if (p->waited < 20 + p->patience * 2 || n > (dn ? STAIRS_IMPATIENT_DOWN : STAIRS_IMPATIENT_UP) || p->fit < 0.25) return 0;
	if (p->assigned != SAKNAS && eta(&S.elevators[p->assigned], p->floor, p->dir) < 8) return 0;
	S.stats.stairsChoice++; p->stairsByChoice = 1;
	{
		Text t = n > 1 ? Tx("Tr\232ttnar p\214 att v\212nta efter {0} s \320 det \212r bara {1} v\214ningar, tar trappan", taltext(jsround(p->waited)), taltext(n))
			: Tx("Tr\232ttnar p\214 att v\212nta efter {0} s \320 det \212r bara en v\214ning, tar trappan", taltext(jsround(p->waited)));
		toStairs(p, T_str(&t));
	}
	return 1;
}

/* dit man utryms: de som jobbar, bor eller är på besök samlas utanför entrén; inhyrd personal och VIP tar sin egen utgång */
static int evacKind(Person *p) { return p->kind == SORT_EMP || p->kind == SORT_VIS || p->kind == SORT_RES; }
int evacFloor(Person *p) { return !p->role && !p->vip && !p->movedOut && evacKind(p) ? V_LOBBY : p->exitFloor; }
/* det brinner dit p ska: ingen går trappan in i brandzonen – hen väntar utanför tills det är släckt */
static int fireDivert(Person *p)
{
	int to;
	double ws;
	if (!S.fire.finns || p->evac || p->role || p->vip || !evacKind(p) || p->goal == SAKNAS || !inFireZone(p->goal)) return 0;
	to = p->goal; ws = p->waitStart;
	pev(p, "Brandlarm p\214 v\212gen till {0} \320 dit g\214r ingen nu, v\212ntar utanf\232r tills det \212r sl\212ckt", vaning_et(to));
	p->evac = 1; p->evacFrom = to;
	setTrip(p, V_LOBBY, "BRANDLARM \320 v\212ntar utanf\232r tills det \212r sl\212ckt", 1);
	if (p->state == P_TOQUEUE) { p->keepWait = 1; p->waitStart = ws; }
	return 1;
}

void toStairs(Person *p, const char *why)
{
	if (fireDivert(p)) return;
	p->escalator = 0; p->fromUpper = 0;
	p->state = P_STAIRS; p->assigned = SAKNAS; p->tx = K_STAIR_X; p->car = 0; if (p->mood > 1) p->mood = 1;
	if (p->goal != SAKNAS) p->dest = p->goal;
	p->dir = sgn(p->dest - p->floor);
	if (why) pev(p, "{0}", why);
	{ char a[8]; strcpy(a, vaning_et(p->floor)); logg(LOGG_PERSON, -1, p->id, "{0} tar trapporna {1}->{2}", pnamn(p), a, vaning_et(p->dest)); }
}

static void stairsDone(Person *p)
{
	p->floor = p->dest; p->x = K_STAIR_X + 4; p->trips++; p->stairsByChoice = 0;
	if (p->escalator) { p->escalator = 0; pev(p, "Framme p\214 {0} med rulltrappan", vaning_et(p->floor)); arriveOnFloor(p); return; }
	S.stats.stairs++;
	pev(p, "Framme p\214 {0} via trapporna \320 fl\214sar", vaning_et(p->floor));
	arriveOnFloor(p);
}

static int closedFor(Person *p, int f)
{
	return !p->role && !p->guest && p->kind != SORT_RES && !p->vip && f != p->home && f != p->exitFloor && harTider(f) && !floorOpen(f, hour());
}

static void turnBack(Person *p)
{
	int back = p->kind == SORT_EMP ? p->home : p->exitFloor;
	double ws = p->waitStart;
	const char *namn = vaningsdata[p->goal].namn;
	Text t;
	pev(p, "{0} har hunnit st\212nga \320 v\212nder p\214 {1}", namn, vaning_et(p->floor));
	t = back == p->exitFloor ? Tx("{0} har hunnit st\212nga \320 g\214r ut", namn) : Tx("{0} har hunnit st\212nga \320 tillbaka till jobbet", namn);
	setTripDefault(p, back, T_str(&t));
	if (p->state == P_TOQUEUE) { p->keepWait = 1; p->waitStart = ws; }
}

static int exitOf(Person *p) { return p->evac ? evacFloor(p) : p->exitFloor; }

void arriveOnFloor(Person *p)
{
	int out;
	if (p->goal != SAKNAS && p->floor != p->goal && closedFor(p, p->goal)) { turnBack(p); return; }
	if (p->goal != SAKNAS && p->floor != p->goal)
	{
		S.stats.transfers++;
		p->dest = legDest(p->floor, p->goal, p); p->dir = sgn(p->dest - p->floor);
		p->state = P_TOQUEUE; p->tx = queueSpot(p->floor); p->assigned = SAKNAS; p->bank = SAKNAS; p->fixAt = 0;
		if (escalatorHop(p)) { rideEscalator(p); return; }
		pev(p, "Byter hiss p\214 {0} \320 vidare mot {1}", vaning_et(p->floor), vaning_et(p->goal));
		{ char a[8]; strcpy(a, vaning_et(p->floor)); logg(LOGG_PERSON, -1, p->id, "<-> {0} byter hiss p\214 {1} (mot {2})", pnamn(p), a, vaning_et(p->goal)); }
		return;
	}
	if (p->evacBack) { p->evacBack = 0; if (fireReturn(p, "Faran \232ver \320 tillbaka in")) return; }
	out = exitOf(p);
	if (p->evac && p->floor == out) { S.stats.evacuated++; if (S.fire.finns) S.fire.evac++; }
	if (p->floor == out && p->leaving)
	{
		p->state = P_EXITING; p->spot = 0;
		if (p->floor == V_STATION) { p->toTrain = 1; p->tx = s_rand(FO_, K_TRAIN_X0 + 10, K_TRAIN_X1 - 10); return; }
		p->tx = -40;
		if (p->autoId) { double ax; int af; if (autoPlats(p->autoId, &af, &ax) && af == p->floor) p->tx = ax + 22; }
		return;
	}
	p->state = P_EXITING;
	gotoSpot(p, p->floor);
}

static void boardDone(Person *p)
{
	Hiss *e = p->car;
	e->reserved--; e->resKg = e->resKg - personKg(p) > 0 ? e->resKg - personKg(p) : 0;
	e->passengers[e->npass++] = p; p->state = P_RIDE;
	if (loadKg(e) > e->ratedKg) { kickOff(e, p); return; }
	p->avoid = SAKNAS;
	maybeStumble(e, p);
	if (moveBoard(e, p)) return;
	if (!carCallsHas(e, posOf(e, p->dest)))
	{
		carCallsAdd(e, posOf(e, p->dest));
		pev(p, "Inne i hiss {0} \320 {1} l\212ggs p\214 hissens stopplista", e->name, vaning_et(p->dest));
		logg(LOGG_CAR, e->id, p->id, "{0}: {1} ska till {2} \320 nytt stopp", e->name, pnamn(p), vaning_et(p->dest));
	}
	else pev(p, "Inne i hiss {0} \320 den ska redan till {1}", e->name, vaning_et(p->dest));
	if (buttonsMode() && !keyed(p)) carButtonMistakes(p, e);
	if (p->cast >= 0) castBoard(p, e);
	incidentTalk(p, e);
}

/* ---------- nästa händelse och rumstimern ---------- */
static double nextEventH(Person *p, double h)
{
	double ts[24], m = INF;
	int n = 0, i;
	if (p->role) return INF;
	if (p->kind == SORT_RES)
	{
		for (i = 0; i < p->nsched; i++) if (!p->sched[i].done) ts[n++] = p->sched[i].at;
		if (DEF(p->sleepAt)) ts[n++] = p->sleepAt;
		if (DEF(p->wake)) { ts[n++] = p->wake; ts[n++] = p->wake + 24; }
	}
	else
	{
		ts[n++] = 27.5;
		if (p->kind == SORT_EMP)
		{
			ts[n++] = p->leaveAt;
			if (!p->lunched && p->floor != V_CAFE) ts[n++] = p->lunchAt;
		}
		if (harTider(p->floor) && p->floor != p->home) ts[n++] = vaningsdata[p->floor].stanger;
	}
	for (i = 0; i < n; i++) if (ts[i] > h && ts[i] < m) m = ts[i];
	return m;
}

void capTimer(Person *p)
{
	double h = hour(), t = nextEventH(p, h), units;
	if (t >= INF) return;
	units = room_units(h, t + 0.005);
	if (units < p->timer) p->timer = units;
}

void exitDone(Person *p)
{
	if (p->toTrain && p->leaving && p->floor == V_STATION && p->floor == p->exitFloor)
	{
		p->state = P_PLATFORM; p->face = 1; p->waitStart = S.t;
		pev(p, trainHere() ? "Framme p\214 perrongen \320 t\214get st\214r inne!" : "V\212ntar p\214 t\214get p\214 perrongen");
		return;
	}
	if (!p->spot && p->evacBack) { p->evacBack = 0; if (fireReturn(p, "Faran \232ver \320 tillbaka in")) return; }
	if ((p->leaving && p->floor == exitOf(p) && (p->tx < 0 || p->autoId)) || !p->spot) { leaveBuilding(p); return; }
	p->state = P_OFFICE;
	p->face = p->spot->face ? p->spot->face : 1;
	if (p->spot->desc) pev(p, "{0}", p->spot->desc);   /* (som värde: den egna platsens text byts) */
	if (inFireZone(p->floor)) p->timer = s_rand(FO_, 0.5, 2);
	else if (!p->role && p->kind != SORT_RES && p->floor != p->home && !floorOpen(p->floor, hour()) && harTider(p->floor))
	{
		p->timer = s_rand(FO_, 0.3, 1);
		pev(p, "{0} har redan st\212ngt \320 v\212nder direkt", vaningsdata[p->floor].namn);
	}
	else if (p->kind == SORT_RES) p->timer = p->floor == p->home ? s_rand(FO_, 12, 25) : s_rand(FO_, 25, 45);
	else if (p->floor == V_STATION && !p->role) { p->timer = s_rand(FO_, 0.3, 1.2); pev(p, trainIsDone() ? "Inga fler t\214g i natt \320 g\214r upp till entr\216n" : "Tittar p\214 tidtabellen"); }
	/* (sysArrive i registrets ordning: kuppens gäng, hunden – steg 4f; festen) */
	else if (p->robber) p->timer = 3;
	else if (dogArrive(p)) { }
	else if (partyArrive(p)) { }
	else if (p->role == ROLL_BUD) { p->timer = s_rand(FO_, 8, 15); S.stats.deliveries++; }
	else if (p->role == ROLL_FLYTTGUBBE) p->timer = moverTimer(p);
	else if (p->role == ROLL_AMBULANS) p->timer = s_rand(FO_, 5, 8);
	else if (p->role == ROLL_BRANDMAN) p->timer = S.fire.finns && p->floor >= S.fire.floor ? 1e9 : s_rand(FO_, 0.3, 1);
	else if (p->role == ROLL_HISSTEKNIKER) p->timer = p->job != SAKNAS ? 1e9 : s_rand(FO_, 1, 3);
	else if (p->crewId >= 0) p->timer = CREW_LOOK;
	else if (p->role == ROLL_ARBETSLEDARE) p->timer = 6;
	else if (p->role == ROLL_RADDARE) p->timer = 4;
	else if (p->role)
	{
		/* (objektliteralen i JS räknar ut alla rollernas timrar och tar sedan en) */
		double vaktare = s_rand(FO_, 8, 15), stadare = s_rand(FO_, 25, 45), vaktm = s_rand(FO_, 30, 50), dj = s_rand(FO_, 60, 120);
		double natt = p->floor == V_LOBBY ? s_rand(FO_, 4, 8) : s_rand(FO_, 30, 70);
		p->timer = p->role == ROLL_VAKTARE ? vaktare : p->role == ROLL_STADARE ? stadare : p->role == ROLL_VAKTMASTARE ? vaktm
			: p->role == ROLL_NATTDJ ? dj : p->role == ROLL_NATTEKNIKER ? natt : UNDEF;
	}
	else if (p->floor == V_CAFE) p->timer = s_rand(FO_, 25, 60);
	else if (p->kind == SORT_VIS) p->timer = s_rand(FO_, 20, 50);
	else if (p->floor == p->home) p->timer = s_rand(FO_, 40, 110);
	else p->timer = s_rand(FO_, 30, 70);
	capTimer(p);
}

/* ---------- besluten ---------- */
static void satt(Nasta *n, int f, const char *why, int leaving) { n->ok = 1; n->f = f; n->why = why; n->leaving = leaving; }

static const char *const JANITOR_TASKS[5] = { "Byter ett lysr\232r", "Lagar en knarrande d\232rr", "Kollar ventilationen",
	"Torkar upp en kaffefl\212ck", "Sm\232rjer d\232rrg\214ngj\212rn" };

static void roleNext(Person *p, double h, Nasta *n)
{
	int i;
	NASTA_INGEN(n);
	if (p->crewId >= 0) { crewNext(p, h, n); return; }
	if (p->keys != SAKNAS && keyNext(p, n) >= 0) return;   /* (nyckelbäraren låser upp ett stängt stopp åt rundvisningen) */
	if (sysRole(p, h, n)) return;
	switch (p->role)
	{
	case ROLL_BUD: satt(n, p->exitFloor, "Paketet levererat \320 tillbaka till lastbilen", -1); return;
	case ROLL_VAKTARE:
		if (h >= 27 || p->shiftEnd) { satt(n, p->exitFloor, "Passet \212r slut \320 g\214r hem", -1); return; }
		for (i = 0; i < p->nroute; i++)
		{
			int f;
			p->ri = (p->ri + 1) % p->nroute;
			f = p->route[p->ri];
			if (f != p->floor)
			{
				Text t = Tx("V\212ktarrunda: kollar v\214ning {0}", vaning_et(f));
				satt(n, f, f == V_LOBBY ? "V\212ktarrunda: kollar entr\216n" : T_str(&t), -1);
				return;
			}
		}
		return;
	case ROLL_STADARE:
		while (p->nroute && p->route[0] == p->floor) { memmove(p->route, p->route + 1, (p->nroute - 1) * sizeof(int)); p->nroute--; }
		if (p->nroute) { int f = p->route[0]; memmove(p->route, p->route + 1, (p->nroute - 1) * sizeof(int)); p->nroute--; satt(n, f, "St\212dar n\212sta v\214ning", -1); }
		else satt(n, p->exitFloor, "Klar med st\212dningen \320 g\214r hem", -1);
		return;
	case ROLL_VAKTMASTARE:
		if (p->dutyKind) { dutyNext(p, n); return; }
		while (p->nroute && p->route[0] == p->floor) { memmove(p->route, p->route + 1, (p->nroute - 1) * sizeof(int)); p->nroute--; }
		if (!p->nroute) { satt(n, p->exitFloor, p->jour ? "Uppdraget klart \320 \214ker hem igen" : "Alla jobb fixade \320 g\214r hem", -1); return; }
		{
			int f = p->route[0];
			if (f == V_DOCK) p->task = "Tittar till pannan i pannrummet";
			else p->task = JANITOR_TASKS[s_pick(FO_, 5)];
			memmove(p->route, p->route + 1, (p->nroute - 1) * sizeof(int)); p->nroute--;
			satt(n, f, p->task, -1);
		}
		return;
	case ROLL_NATTDJ:
		if (h >= 27 || p->shiftEnd) { satt(n, p->exitFloor, "Natts\212ndningen \212r slut \320 godnatt!", -1); return; }
		if (p->floor != floorWithTag(TAG_RADIO)) satt(n, floorWithTag(TAG_RADIO), "Till studion \320 natts\212ndning p\214 Kanal 97", -1);
		return;
	case ROLL_NATTEKNIKER:
		if (h >= 27 || p->shiftEnd) { satt(n, p->exitFloor, "Passet \212r slut \320 g\214r hem", -1); return; }
		if (p->floor != floorWithTag(TAG_SERVER)) { satt(n, floorWithTag(TAG_SERVER), "Tillbaka till serverhallen", -1); return; }
		if (s_rng(FO_) < 0.5) satt(n, V_LOBBY, "H\212mtar kaffe fr\214n automaten i entr\216n", -1);
		return;
	}
}

static void decideNext(Person *p, Nasta *n)
{
	double h = hour();
	int spa = floorWithTag(TAG_SPA), mal;
	NASTA_INGEN(n);
	/* brandlarm: personalen går ner till entrén, teknikern vevar ner instängda först, alla andra utryms */
	if (inFireZone(p->floor) && p->crewId >= 0) { p->onBreak = 0; satt(n, V_LOBBY, "BRANDLARM \320 g\214r ner till entr\216n", 0); return; }
	if (inFireZone(p->floor) && p->role == ROLL_HISSTEKNIKER && fireCrank(p)) return;
	if (inFireZone(p->floor) && !p->ff) { p->evac = 1; p->evacFrom = p->floor; satt(n, evacFloor(p), "BRANDLARM \320 utrymning!", 1); return; }
	/* sysNext i registrets ordning (kuppens hjälte och gisslan, hunden: steg 4f; festen) */
	if (p->hero && heistOn()) { NASTA_INGEN(n); return; }
	if (p->hostage && hostageNext(p, n)) return;
	if (p->chase && !p->role) { chaseNext(p, n); return; }
	if (partyNext(p, n)) return;
	if (p->touring && p->role && p->crewId < 0) return;
	if (p->role) { roleNext(p, h, n); return; }
	if (p->collapsed) { p->timer = 1e9; return; }
	if (p->kind == SORT_RES) { resNext(p, h, n); return; }
	if (p->tour || p->guide)   /* (Stadsturen: guiden säger till när gruppen går vidare) */
	{
		if (p->tour && S.tour.finns) return;
		satt(n, p->exitFloor, p->guide ? "Turen \212r slut \320 g\214r hem" : T_in(Tx("Har tappat bort {0} \320 g\214r ut p\214 egen hand", "Stadsturen")), -1);
		return;
	}
	if (p->guest) { guestNext(p, n); return; }   /* (rundvisningen: guiden säger till när de går vidare) */
	if (h >= 27.5) { satt(n, p->exitFloor, "Natten \212r slut \320 \212ntligen hem", -1); return; }
	if (p->kind == SORT_VIS)
	{
		if (p->floor == spa && p->cargo.kind == LAST_RAGGIG) { p->cargo.kind = LAST_INGEN; p->cargo.kg = 0; pev(p, "L\212mnar in den raggiga pudeln \320 h\212mtas i morgon"); satt(n, p->exitFloor, "G\214r ut utan hund", -1); return; }
		if (p->floor == spa && !p->cargo.kind) { withCargo(p, LAST_PUDEL); pev(p, "F\214r tillbaka sin nyklippta pudel"); satt(n, p->exitFloor, "G\214r ut med pudeln", -1); return; }
		satt(n, p->exitFloor, "\200rendet klart \320 g\214r ut", -1);
		return;
	}
	if (h >= p->leaveAt) { satt(n, p->exitFloor, p->overtime ? "\205vertiden \212r slut \320 hemg\214ng" : "Arbetsdagen \212r slut \320 hemg\214ng", -1); return; }
	if (!floorOpen(p->floor, h) && p->floor != p->home) { Text t = Tx("{0} st\212nger \320 tillbaka till jobbet", vaningsdata[p->floor].namn); satt(n, p->home, T_str(&t), -1); return; }
	if (!p->lunched && h >= p->lunchAt && h < 13.6 && p->floor != V_CAFE && floorOpen(V_CAFE, h)) { Text t = Tx("Lunchsugen \320 till {0}", vaningsdata[V_CAFE].namn); p->lunched = 1; satt(n, V_CAFE, T_str(&t), -1); return; }
	if (p->floor != p->home) { Text t = Tx("Tillbaka till jobbet p\214 {0}", vaningsdata[p->home].kort); satt(n, p->home, T_str(&t), -1); return; }
	if (castNext(p, h, &mal)) { satt(n, mal, 0, -1); return; }
	if (s_rng(FO_) < 0.14 && h < 16.5)
	{
		int off[V_FLOORS], no = officeFloors(off), g[V_FLOORS + 1], ng = 0, i, k;
		for (i = 0; i < no; i++) if (off[i] != p->home && floorOpen(off[i], h) && floorOpen(off[i], h + 1.5)) g[ng++] = off[i];
		g[ng++] = SAKNAS;     /* .concat([null]) */
		k = g[s_pick(FO_, ng)];
		if (k != SAKNAS) { Text t = Tx("M\232te p\214 {0}", vaningsdata[k].kort); satt(n, k, T_str(&t), -1); return; }
	}
}

static void officeDone(Person *p)
{
	Nasta r;
	int leaveHere;
	decideNext(p, &r);
	leaveHere = r.ok && r.f == p->floor && p->floor == p->exitFloor && r.leaving != 0;
	if (r.ok && r.f == p->floor && p->mover && !leaveHere) { p->timer = moverTimer(p); return; }
	if (!r.ok || (r.f == p->floor && !leaveHere))
	{
		if (p->crewId >= 0) { p->timer = CREW_LOOK; return; }
		p->timer = p->collapsed ? 1e9 : s_rand(FO_, 40, 110);
		if (!p->collapsed) capTimer(p);
		return;
	}
	p->x = p->spot ? p->spot->x : p->x;
	releaseSpot(p);
	setTripN(p, &r);
	if (p->ffStairs) { p->ffStairs = 0; if (p->state == P_TOQUEUE) toStairs(p, r.why); }
	pev(p, "Best\212mmer sig: {0} ({1})", p->why ? p->why : "", vaning_et(r.f));
	logg(LOGG_PERSON, -1, p->id, "{0}: {1} -> {2}", pnamn(p), p->why ? p->why : "", vaning_et(r.f));
}

/* ---------- kvälls- och nattpersonalen ---------- */
Person *spawnStaff(int role, int extra) { return spawnStaffOpt(role, extra, SAKNAS, 0, 0); }

/* jourvaktmästaren (callJanitor i crew.js): spawnStaff('vaktmästare', false, { jour: true, duty }) */
static int jourKind, jourF, jourDesc;
static double jourX;
Person *spawnJour(int kind, int f, double x, int desc)
{
	jourKind = kind; jourF = f; jourX = x; jourDesc = desc;
	return spawnStaffOpt(ROLL_VAKTMASTARE, 0, SAKNAS, 0, 0);
}

/* spawnStaff(role, extra, o): o sätter fält efter att personen skapats (arbetsledaren: watch, namn, utseende) */
/* rundvisningen: jourvaktmästaren som rings in med nycklarna till ett stängt stopp (spawnStaff med keys) */
static int jourNycklar = SAKNAS;
Person *spawnKeyJour(int f)
{
	Person *p;
	jourNycklar = f;
	p = spawnStaffOpt(ROLL_VAKTMASTARE, 0, SAKNAS, 0, 0);
	return p;
}
Person *spawnStaffOpt(int role, int extra, int watch, const Utseende *look, const char *name)
{
	Strom *G = G2_;
	double x = -30 - s_rand(G, 0, 30);
	Person *p = makePerson(SORT_STAFF, V_LOBBY, x, G);
	int off[V_FLOORS], no = officeFloors(off), floors[V_FLOORS + 1], nf, i;
	Nasta first;
	long tmp[V_FLOORS + 1];
	p->role = role;
	if (watch != SAKNAS) p->watch = watch;
	if (look) p->look = *look;
	if (name) p->name = name;
	if (jourNycklar != SAKNAS) { p->jour = 1; p->keys = jourNycklar; p->title = "Jourvaktm\212stare (inringd med nycklarna)"; jourNycklar = SAKNAS; }
	if (jourKind) { p->jour = 1; p->dutyKind = jourKind; p->dutyF = jourF; p->dutyX = jourX; p->dutyDesc = jourDesc; jourKind = 0; }
	if (role == ROLL_STADARE) withCargo(p, LAST_STADVAGN);
	if (role == ROLL_VAKTMASTARE) withCargo(p, LAST_VERKTYGSLADA);
	if (role == ROLL_HISSTEKNIKER) { withCargo(p, LAST_SERVICEVASKA); p->job = SAKNAS; p->workT = 0; p->extra = (char)extra; }
	memcpy(floors, off, no * sizeof(int)); floors[no] = V_CAFE; nf = no + 1;
	if (role == ROLL_VAKTARE)
	{
		for (i = 0; i < nf; i++) p->route[i] = floors[nf - 1 - i];
		p->route[nf] = V_LOBBY; p->nroute = nf + 1; p->ri = -1;
	}
	if (role == ROLL_STADARE)
	{
		for (i = 0; i < nf; i++) tmp[i] = floors[i];
		s_shuffle(G, tmp, nf);
		for (i = 0; i < 4; i++) p->route[i] = (int)tmp[i];
		p->nroute = 4;
	}
	if (role == ROLL_VAKTMASTARE)
	{
		if (p->jour) p->nroute = 0;
		else
		{
			p->route[0] = V_DOCK;
			for (i = 0; i < nf; i++) tmp[i] = floors[i];
			s_shuffle(G, tmp, nf);
			for (i = 0; i < 3; i++) p->route[1 + i] = (int)tmp[i];
			p->nroute = 4;
		}
	}
	roleNext(p, hour(), &first);
	if (!first.ok)
	{
		if (p->dutyKind) satt(&first, p->dutyF, dutyWhyPublic(p->dutyKind, p->dutyF), 0);
		else satt(&first, p->exitFloor, "Inget att g\232ra i kv\212ll \320 g\214r hem", -1);
	}
	setTripN(p, &first);
	addPerson(p);
	{
		static const char *const ROLL[23] = { "", "Vaktm\212stare", "Natt-DJ p\214 Kanal 97", "Nattekniker p\214 Modemkungen", "Driftchef", "Bildproducent", "Receptionist",
			"F\232nsterputsare", "Lastare p\214 Lyft & B\212r", "Vikarie fr\214n Kontorsservice", "Kv\212llsv\212rd", "V\212ktare", "St\212dare", "Bud", "Hisstekniker", "Flyttgubbe p\214 Lyft & B\212r",
			"Ambulanssjukv\214rdare", "Arbetsledare p\214 hissjouren", "R\214nare i overall fr\214n \042Fasad & F\232nster AB\042", "Brandman", "R\212ddare", "Hund", "Hundfris\232r" };
		const char *title = extra ? "Extra hisstekniker (inringd)" : p->title ? p->title : role > 0 && role < 23 ? ROLL[role] : "";
		char gem[80];
		int k;
		pev(p, "Kliver in i entr\216n \341 {0} \341 {1}", title, p->why ? p->why : "");
		for (k = 0; title[k] && k < 79; k++)
		{
			unsigned char c = (unsigned char)title[k];
			gem[k] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c == 0x81 ? 0x8C : c == 0x80 ? 0x8A : c == 0x85 ? 0x9A : c);
		}
		gem[k] = 0;
		logg(LOGG_PERSON, -1, p->id, "{0} ({1}) kommer till jobbet", pnamn(p), gem);
	}
	return p;
}

void spawnDogOwner(void)
{
	int drop = s_rng(FO_) < 0.5;
	Person *p = spawnVisitor(V_LOBBY, -30, floorWithTag(TAG_SPA), drop ? "L\212mnar pudeln f\232r klippning" : 0);
	if (p && drop) withCargo(p, LAST_RAGGIG);
}

void spawnPizza(void)
{
	Person *p = spawnVisitor(V_LOBBY, -30, floorWithTag(TAG_RADIO), "Levererar pizza till natts\212ndningen");
	if (p) { withCargo(p, LAST_PIZZA); castPizza(p); }
}

/* ---------- ett steg för en person ---------- */
void updatePerson(Person *p, double dt)
{
	switch (p->state)
	{
	case P_TOQUEUE:
		if (walk(p, dt, K_WALK))
		{
			p->state = P_WAIT; if (!p->keepWait) p->waitStart = S.t; p->keepWait = 0; p->face = 1;
			if (p->sayLater) flushSay(p);
			if (stairsChoice(p, 0)) break;
			requestRide(p);
		}
		break;
	case P_WAIT:
		p->waited = S.t - p->waitStart;
		p->mood = p->waited > 55 ? 2 : p->waited > 28 ? 1 : 0;
		if (p->mood == 2 && !p->angryNoted) { p->angryNoted = 1; pev(p, "B\232rjar bli riktigt sur\311 #@%!"); }
		if ((p->medic || p->ff) && !S.power) { Text t = Tx("Str\232mavbrott \320 b\212r {0} i trapporna", p->cargo.kind ? last_text(p) : "utrustningen"); toStairs(p, T_str(&t)); break; }
		if (p->role == ROLL_HISSTEKNIKER && p->goal != SAKNAS && !workingRoute(p)) { Text t = Tx("Ingen hiss som g\214r n\214r {0} \320 tar trappan till jobbet", vaning_et(p->goal)); toStairs(p, T_str(&t)); break; }
		if (!S.power && S.outage.finns && p->cargo.kind && p->cargo.kg >= 15)
		{
			if (p->darkNoted != S.outage.t0) { p->darkNoted = S.outage.t0; pev(p, "Str\232mavbrott \320 {0} g\214r inte att b\212ra i trapporna, v\212ntar ut det", last_text(p)); }
			castWaitTick(p);
			break;
		}
		if (!liftsAvailable() && p->waited > p->patience && !(p->ff && ffCarRunning())) { toStairs(p, S.power ? "Hissarna \212r avst\212ngda \320 tar trapporna" : "Hissarna st\214r still (str\232mavbrott) \320 tar trapporna"); break; }
		if (p->waited > p->patience + 15 && S.power && stranded(p) && canWalk(p)) { toStairs(p, "Ingen hiss g\214r hit just nu (fel eller service) \320 tar trapporna"); break; }
		if (p->dutyKind && p->waited > 3 && (stranded(p) || !liftsAvailable())) { toStairs(p, "Ingen hiss g\214r \320 springer i trappan"); break; }
		if (stairsChoice(p, 1)) break;
		if (p->goal != SAKNAS && p->goal != p->floor && closedFor(p, p->goal)) { turnBack(p); break; }
		castWaitTick(p);
		break;
	case P_BOARDING:
		if (walk(p, dt, K_WALK)) boardDone(p);
		break;
	case P_EXITING:
		if (walk(p, dt, K_WALK)) exitDone(p);
		break;
	case P_STAIRS:
		if (walk(p, dt, p->evac ? K_WALK * 1.3 : K_WALK))
		{
			p->state = P_INSTAIRS;
			p->timer = p->escalator ? escalatorTime(p)
				: (2 + abs(p->dest - p->floor) * 1.8) * (p->cargo.kind && p->cargo.kg >= 15 ? 1.4 : 1);
			if (p->escalator) p->escT = p->timer;
			if (p->escalator && escalatorStopped())
			{
				walkedEscalator();
				pev(p, p->dest > p->floor ? "G\214r uppf\232r den stillast\214ende rulltrappan \320 fl\214sar" : "G\214r nerf\232r den stillast\214ende rulltrappan");
			}
			else if (p->escalator) { char a[8]; strcpy(a, vaning_et(p->floor)); pev(p, "\201ker rulltrappa {0} -> {1}", a, vaning_et(p->dest)); }
			else { char a[8]; strcpy(a, vaning_et(p->floor)); pev(p, "G\214r i trapphuset {0} -> {1}", a, vaning_et(p->dest)); }
		}
		break;
	case P_INSTAIRS:
		p->timer -= dt;
		if (p->timer <= 0) stairsDone(p);
		break;
	case P_AWAY: case P_INCAR: case P_PLATFORM: break;
	case P_ASSEMBLY: if (!S.fire.finns && S.t >= (DEF(p->backAt) ? p->backAt : 0)) backFromAssembly(p); break;
	case P_OFFICE:
		p->timer -= dt * activity_rate(hour());
		if (p->timer <= 0) officeDone(p);
		break;
	}
}
