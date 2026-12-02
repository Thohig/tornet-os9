/*
 * Husets personal (crew.js): driftcheferna, bildproducenterna, receptionisten och kvällsvärden,
 * vaktmästaren, fönsterputsaren, lastaren och vikarien. Skift, poster och raster. Drar inga slumptal.
 */
#include <math.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

/* takskena.c och besok.c: det personalen behöver veta om gondolen och flyttdagen */
int cleanerParked(void);
int cleanerRecall(void);
int gondolaBusy(void);       /* hissbalken har takskenan, eller flytten behöver den */
int hoistBusy(void);         /* hissbalken har takskenan */
int moveHoistDone(void);     /* !S.move || flytten klar || utan hissbalk (lastarens pass) */
int visningDone(void);       /* !S.visning || rundvisningen klar */

static int postFloor(int post)
{
	switch (post)
	{
	case POST_CHIEF: case POST_PRODUCER: return V_CONTROL;
	case POST_RECEPTION: return V_LOBBY;
	case POST_GONDOLA: return V_ROOF;
	case POST_TERRACE: return V_TERRACE_F;
	case POST_BOILER: return V_DOCK;
	}
	return -1;
}
static int whereFloor(int mal)
{
	switch (mal)
	{
	case MAL_BREAK: return V_BREAK;
	case MAL_CAFE: return V_CAFE;
	case MAL_ROOF: return V_ROOF;
	case MAL_KIOSK: return V_STATION;
	case MAL_VENDING: return V_LOBBY;
	case MAL_PLATFORM: return V_STATION;
	case MAL_DOCK: return V_DOCK;
	}
	return SAKNAS;
}
static const Plats *postSpot(int post)
{
	int f = postFloor(post), i;
	if (f < 0) return 0;
	for (i = 0; i < platser[f].n; i++) if (platser[f].p[i].post == post) return &platser[f].p[i];
	return 0;
}

int crewAlarm(void);
static int alarm(void) { return crewAlarm(); }
int crewAlarm(void)
{
	int k;
	if (S.fire.finns || S.outage.finns || S.storm.finns || S.warn.finns) return 1;
	if (S.leak.finns && !S.leak.shut) return 1;
	if (gondolaStuck()) return 1;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->mode == M_SNAPPED || e->hot || (e->mode == M_BROKEN && e->hasFault && e->fault.trapped)) return 1;
	}
	return 0;
}

static Person *crewPerson(int i)
{
	int k;
	for (k = 0; k < S.npeople; k++) if (S.people[k]->crewId == i && !S.people[k]->dead) return S.people[k];
	return 0;
}

static int atPost(Person *p)
{
	return p && p->state == P_OFFICE && p->spot && p->spot->post == personal[p->crewId].post && p->floor == postFloor(p->spot->post);
}
Person *crewPersonPublic(int i) { return crewPerson(i); }
int atPostPublic(Person *p) { return p && p->crewId >= 0 && atPost(p); }
int crew_postvaning(int crewId) { return crewId >= 0 && crewId < PERSONAL ? postFloor(personal[crewId].post) : -1; }
/* driftchefen som har passet (chiefOnDuty): den andra chefen från sitt pass, annars den första */
int chiefIndexNow(double h)
{
	int k, forsta = -1, andra = -1;
	for (k = 0; k < PERSONAL; k++) if (personal[k].post == POST_CHIEF) { if (forsta < 0) forsta = k; else if (andra < 0) andra = k; }
	return andra >= 0 && h >= personal[andra].from ? andra : forsta;
}
static int manned(int post)
{
	int k;
	for (k = 0; k < S.npeople; k++)
	{
		Person *p = S.people[k];
		if (p->crewId >= 0 && !p->dead && atPost(p) && p->spot->post == post) return 1;
	}
	return 0;
}

static int hasTemp(Person *p) { return p->spot == &p->egen.p; }

/* ---------- platserna ---------- */
static const Plats *tempPlats(Person *p, double x, int face, int win, const char *desc)
{
	static Plats t;
	memset(&t, 0, sizeof(t));
	t.x = x; t.k = PLATS_STAND; t.face = face; t.win = win; t.apt = -1; t.desc = desc;
	(void)p;
	return &t;    /* (folk.c kopierar den och texten till personens egen plats) */
}

/* vad vaktmästaren gör på uppdraget (desc i callJanitor och moveDuty) */
static const char *dutyDescText(Person *p)
{
	switch (p->dutyKind)
	{
	case DUTY_LEAK: return "Vrider om huvudkranen i pannrummet";
	case DUTY_RULLTRAPPA: return "Letar efter det som l\232ste ut n\232dstoppet i rulltrappan";
	case DUTY_DOG: return T_in(Tx("F\232rs\232ker locka till sig {0}", dogName()));
	case DUTY_GONDOLA: return p->dutyDesc == DESC_HATCH ? "\205ppnar lastluckan och str\212cker ut en hand \214t Hasse" : "Vevar upp gondolen f\232r hand \320 en v\214ning i taget";
	}
	return 0;
}
const Plats *dutySpot(Person *p, int f)
{
	if (!p->dutyKind || p->dutyF != f) return 0;
	return tempPlats(p, DEF(p->dutyX) ? p->dutyX : f == V_DOCK ? K_BOILER_STAND : 440, -1, SYNS_HALL, dutyDescText(p));
}

/* ---------- vaktmästarens uppdrag vid olyckorna ---------- */
int onDuty(Person *p, int kind) { return p && !p->dead && p->dutyKind == kind && p->floor == p->dutyF && p->state == P_OFFICE; }
static Person *freeJanitor(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *q = S.people[i];
		if (!q->dead && q->role == ROLL_VAKTMASTARE && !q->dutyKind && !q->offDuty && q->state != P_AWAY && (q->state == P_OFFICE || !q->leaving)) return q;
	}
	return 0;
}
/* ge husets vaktmästare ett uppdrag (finns ingen ledig rings en jourvaktmästare in); x NaN = standardplatsen */
/* uppdragets text (why i callJanitor) */
static const char *dutyWhy(int kind, int f)
{
	switch (kind)
	{
	case DUTY_LEAK: return "Springer ner till pannrummet \320 st\212nger huvudkranen";
	case DUTY_RULLTRAPPA: return "G\214r till rulltrappan \320 n\232dstoppet har l\232st ut";
	case DUTY_DOG: return T_in(Tx("Hj\212lper till att f\214nga {0}", dogName()));
	case DUTY_GONDOLA: return f == V_ROOF ? "Upp p\214 taket \320 vevar upp gondolen f\232r hand" : T_in(Tx("Till {0} \320 \232ppnar lastluckan \214t f\232nsterputsaren", vaning_et(f)));
	}
	return "";
}
const char *dutyWhyPublic(int kind, int f) { return dutyWhy(kind, f); }
Person *callJanitor(int kind, int f, double x, int desc)
{
	Person *p = freeJanitor();
	if (p)
	{
		p->dutyKind = kind; p->dutyF = f; p->dutyX = x; p->dutyDesc = desc;
		if (p->state == P_OFFICE) p->timer = 0;
		pev(p, "Uppdrag: {0}", dutyWhy(kind, f));
		logg(LOGG_PERSON, -1, p->id, "{0} (vaktm\212stare): {1}", pnamn(p), dutyWhy(kind, f));
	}
	else
	{
		p = spawnJour(kind, f, x, desc);
		logg(LOGG_ALERT, -1, p->id, "Ingen vaktm\212stare i huset \320 jourvaktm\212staren {0} rings in: {1}", pnamn(p), dutyWhy(kind, f));
	}
	return p;
}
/* flytta uppdraget (hunden springer vidare, gondolen) */
void moveDuty(Person *p, int f, int desc)
{
	if (!p || !p->dutyKind || (p->dutyF == f && p->dutyDesc == desc)) return;
	p->dutyF = f; p->dutyDesc = desc;
	if (p->state == P_OFFICE) p->timer = 0;
}
/* uppdraget är klart: tillbaka till det hen höll på med (jourvaktmästaren åker hem) */
void dutyDone(Person *p)
{
	if (!p || !p->dutyKind) return;
	p->dutyKind = DUTY_INGEN;
	if (p->state == P_OFFICE) p->timer = 0;
}
Person *personById(long id)
{
	int i;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->id == id && !S.people[i]->dead) return S.people[i];
	return 0;
}

static const char *offReason(Person *p, double h);

static int mine(Person *p, const Plats *s) { long o = occOf(s); return o == 0 || o == p->id; }

const Plats *crewSpot(Person *p, int f)
{
	const Personal *c = &personal[p->crewId];
	const Platslista *l = &platser[f];
	const Plats *s;
	int i;
	if (p->touring)   /* (guiden på rundvisning står med gästen i hallen, visning.c) */
	{
		double x;
		int face;
		const char *d;
		if (visningSpotX(p, f, &x, &face, &d)) { const Plats *t = tempPlats(p, x, face, SYNS_HALL, d); ((Plats *)t)->tour = 1; return t; }
	}
	s = dutySpot(p, f);
	if (s) return s;
	if (p->onBreak && p->breakWhere == MAL_JOB) return tempPlats(p, 452, -1, SYNS_HALL, p->breakWhy && p->breakWhy[0] ? p->breakWhy : "Fixar n\214got i hallen");
	for (i = 0; i < l->n; i++)
		if (l->p[i].post == c->post) { if (mine(p, &l->p[i]) && !p->onBreak && !offReason(p, hour())) return &l->p[i]; break; }
	if (p->onBreak && p->breakWhere)
	{
		for (i = 0; i < l->n; i++)
			if (l->p[i].mal == p->breakWhere && (l->p[i].k == PLATS_DOOR || mine(p, &l->p[i]))) return &l->p[i];
		if (p->breakWhere == MAL_CAFE || p->breakWhere == MAL_ROOF)
			for (i = 0; i < l->n; i++)
			{
				const Plats *q = &l->p[i];
				if (!q->post && !q->mal && !q->brk && !q->staff && q->k != PLATS_DOOR && occOf(q) == 0) return q;
			}
	}
	for (i = 0; i < l->n; i++) if (l->p[i].brk && mine(p, &l->p[i])) return &l->p[i];
	return tempPlats(p, 470 - (p->crewId % 4) * 26, -1, SYNS_INGEN,
		f == V_LOBBY ? "St\214r i entr\216n och v\212ntar" : p->onBreak ? p->breakWhy : "St\214r i hallen och v\212ntar");
}

/* ---------- besluten ---------- */
static const char *gondolaOff(void)
{
	if (windAt() > 0.45 * 0.8) return "Bl\214sigt \320 gondolen hissas upp, v\212ntar i personalrummet";
	if (hoistBusy()) return "Hissbalken har takskenan \320 v\212ntar i personalrummet";
	if (gondolaBusy()) return "Hissbalken beh\232ver takskenan \320 v\212ntar i personalrummet";
	return 0;
}

/* den som tar över posten när c:s pass är slut (index i personal, -1 = ingen) */
static int relief(int ci)
{
	const Personal *c = &personal[ci];
	int i, best = -1;
	double until = c->until >= 0 ? c->until : K_START_H;
	for (i = 0; i < PERSONAL; i++)
		if (i != ci && personal[i].sub < 0 && personal[i].post == c->post && personal[i].from == until) return i;
	if (c->until >= 0) return -1;
	for (i = 0; i < PERSONAL; i++)   /* (sort på from: stabil, första med lägst from) */
		if (i != ci && personal[i].sub < 0 && personal[i].post == c->post && personal[i].until >= 0 && (best < 0 || personal[i].from < personal[best].from))
			best = i;
	return best;
}
static int relieved(int ci) { int nx = relief(ci); return nx < 0 || crewPerson(nx) != 0; }

/* (offReasonT med text = 1 bygger hela texten med klockslaget, som resans skäl; annars räcker att det finns ett) */
static const char *offReasonT(Person *p, double h, int text)
{
	const Personal *c = &personal[p->crewId];
	if (c->post == POST_CHIEF && !S.chiefOn) return "G\214r p\214 rast \320 du f\214r ta besluten s\214 l\212nge";
	if (h < c->from && !(p->shiftEnd && !relieved(p->crewId)))
		return text ? T_in(Tx("H\212nger av sig jackan i personalrummet \320 passet b\232rjar kl {0}", taltext((long)floor(c->from)))) : "H\212nger av sig jackan i personalrummet";
	if (p->offDuty) return c->post == POST_GONDOLA ? "Tar inte gondolen mer i dag \320 kaffe i personalrummet" : "Av passet \320 v\212ntar i personalrummet";
	if (c->post == POST_GONDOLA) return gondolaOff();
	return 0;
}
static const char *offReason(Person *p, double h) { return offReasonT(p, h, 0); }

static int deskRelief(int ci, double h)
{
	int i;
	for (i = 0; i < PERSONAL; i++)
	{
		const Personal *x = &personal[i];
		Person *q;
		if (i == ci || x->sub >= 0 || x->post != personal[ci].post || !(h >= x->from && h < (x->until >= 0 ? x->until : 31))) continue;
		q = crewPerson(i);
		if (q && !q->touring && !q->shiftEnd) return 1;
	}
	return 0;
}

static int shiftOver(Person *p, double h, int busy)
{
	const Personal *c = &personal[p->crewId];
	if (c->post == POST_TERRACE) return moveHoistDone();
	if (c->sub >= 0) return visningDone() || deskRelief(p->crewId, h);
	if (p->shiftEnd) return relieved(p->crewId) && !(busy && c->urgent);
	return c->until >= 0 && h >= c->until && (!busy || !c->urgent || h >= c->until + 0.5);
}

static int mayLeave(Person *p)
{
	if (personal[p->crewId].post != POST_GONDOLA || !atPost(p)) return 1;
	if (cleanerParked()) return 1;
	if (cleanerRecall()) pev(p, "Hissar upp gondolen till taket");
	return 0;
}

static void satt(Nasta *n, int f, const char *why, int leaving) { n->ok = 1; n->f = f; n->why = why; n->leaving = leaving; }

static int ok(int f) { return f >= 0 && !inFireZone(f); }
static void there(Person *p, Nasta *n, int f, const char *why) { if (p->floor == f || !ok(f)) n->ok = 0; else satt(n, f, why, 0); }

static void sitDown(Person *p, int f, Nasta *n)
{
	releaseSpot(p); p->state = P_EXITING; gotoSpot(p, f);
	n->ok = 0;
}

static int jobFloor(Person *p, int bi)
{
	int alla[V_FLOORS + 1], n = officeFloors(alla), list[V_FLOORS + 1], nl = 0, i;
	double h = hour();
	alla[n++] = V_CAFE;
	for (i = 0; i < n; i++) if (!inFireZone(alla[i]) && floorOpen(alla[i], h)) list[nl++] = alla[i];
	if (!nl) return V_BREAK;
	(void)p;
	return list[(S.day * 5 + bi * 3) % nl];
}

void dutyNext(Person *p, Nasta *n)
{
	if (p->floor == p->dutyF || inFireZone(p->dutyF)) { n->ok = 0; return; }
	satt(n, p->dutyF, dutyWhy(p->dutyKind, p->dutyF), 0);
}

void crewNext(Person *p, double h, Nasta *n)
{
	const Personal *c = &personal[p->crewId];
	int busy = alarm(), pf = postFloor(c->post), here, i;
	const char *off;
	n->ok = 0;
	if (p->touring || heistTied()) return;   /* (under kuppen sitter personalen still) */
	if (c->post == POST_GONDOLA && gondolaStuck() && atPost(p)) return;   /* (sitter fast i gondolen) */
	if (p->dutyKind) { p->onBreak = 0; p->breakWhere = MAL_INGEN; dutyNext(p, n); return; }
	if (shiftOver(p, h, busy))
	{
		if (!mayLeave(p)) return;
		{
			int nx = relief(p->crewId);
			Text t;
			if (c->post == POST_TERRACE) t = Tx("Flytten \212r klar \320 \214ker med flyttbilen");
			else if (c->sub >= 0) { Person *g = personById(visning_host()); t = Tx("{0} \212r tillbaka \320 tackar f\232r sig och g\214r", g ? g->name : "Receptionisten"); }
			else t = Tx("Passet \212r slut{0}", nx >= 0 ? T_in(Tx(" \320 {0} tar \232ver", personal[nx].namn)) : "");
			satt(n, p->exitFloor, T_str(&t), -1);
		}
		return;
	}
	if (p->onBreak && ((busy && c->urgent) || S.t >= p->breakUntil))
	{
		p->onBreak = 0; p->breakWhere = MAL_INGEN; p->breakF = SAKNAS;
		pev(p, busy && c->urgent ? "Larm! Rasten f\214r v\212nta" : "Rasten \212r slut");
	}
	if (p->onBreak)
	{
		int f = p->breakF != SAKNAS ? p->breakF : whereFloor(p->breakWhere) != SAKNAS ? whereFloor(p->breakWhere) : V_BREAK;
		there(p, n, f, p->breakWhy);
		return;
	}
	off = offReasonT(p, h, 1);
	if (off)
	{
		if (!mayLeave(p)) return;
		there(p, n, V_BREAK, off);
		return;
	}
	here = atPost(p);
	if (here && !busy)
	{
		Personalrast *b = 0;
		int bi = -1;
		for (i = 0; i < p->nbreaks; i++) if (!p->breaks[i].done && h >= p->breaks[i].at) { b = &p->breaks[i]; bi = i; break; }
		if (b)
		{
			int coverOk = 1;
			if (c->cover)
			{
				int k, finns = 0;
				for (k = 0; k < PERSONAL; k++) if (personal[k].post == c->cover && crewPerson(k)) finns = 1;
				coverOk = manned(c->cover) || !finns;
			}
			if (coverOk)
			{
				int to;
				if (!mayLeave(p)) return;
				b->done = 1;
				to = b->where == MAL_JOB ? jobFloor(p, bi) : whereFloor(b->where) != SAKNAS ? whereFloor(b->where) : V_BREAK;
				if (h < b->at + 1 && (c->until < 0 || h < c->until - 0.5) && ok(to))
				{
					p->onBreak = 1; p->breakUntil = S.t + b->len; p->breakWhy = b->why; p->breakWhere = b->where; p->breakF = to;
					if (to == p->floor) { sitDown(p, to, n); return; }
					satt(n, to, b->why, 0);
					return;
				}
			}
			else if (h >= b->at + 1) b->done = 1;
		}
	}
	if (here) return;
	{
		const Plats *spot = postSpot(c->post);
		int taken = !spot || (occOf(spot) != 0 && occOf(spot) != p->id);
		if (taken || !ok(pf))
		{
			if (p->floor == V_BREAK || p->floor == V_LOBBY || !ok(V_BREAK)) return;
			satt(n, V_BREAK, "V\212ntar i personalrummet p\214 att f\214 ta \232ver", 0);
			return;
		}
	}
	if (p->floor == pf) { sitDown(p, pf, n); return; }
	satt(n, pf, busy && c->urgent ? "Larm! Skyndar tillbaka till kontrollrummet"
		: p->floor == V_BREAK ? "Tillbaka till jobbet" : c->post == POST_GONDOLA ? "Tillbaka till jobbet p\214 taket" : "Tillbaka till jobbet p\214 posten", 0);
}

/* ---------- skiftet ---------- */
Person *spawnCrew(int i, int atStart, int from)
{
	const Personal *c = &personal[i];
	int pf = postFloor(c->post), k;
	Person *p;
	if (pf < 0 || crewPerson(i)) return 0;
	p = makePersonBlank(SORT_STAFF, from, -30 - (i % 4) * 12);
	p->name = c->namn; p->look = c->look; p->kg = c->kg; p->fit = c->fit; p->speedMul = c->speed;
	p->walkPhase = i * 2; p->depth = -1 - (i % 5) * 1.3; p->patience = 8; p->space = c->space; p->polite = c->polite;
	p->role = c->roll; p->crewId = i; p->title = c->titel; p->onBreak = 0; p->breakUntil = 0; p->breakWhy = ""; p->breakWhere = MAL_INGEN;
	p->nbreaks = c->nrast;
	for (k = 0; k < c->nrast; k++)
	{
		p->breaks[k].at = c->rast[k].at; p->breaks[k].len = c->rast[k].sek; p->breaks[k].where = c->rast[k].mal;
		p->breaks[k].why = c->rast[k].varfor; p->breaks[k].done = 0;
	}
	if (from != V_LOBBY) p->exitFloor = from;
	S.people[S.npeople++] = p;
	if (atStart)
	{
		const char *off = offReason(p, hour());
		p->floor = off && V_BREAK >= 0 ? V_BREAK : pf;
		gotoSpot(p, p->floor);
		p->x = p->spot->x; p->state = P_OFFICE; p->face = p->spot->face ? p->spot->face : 1; p->timer = CREW_LOOK;
		pev(p, "{0} \341 {1}", c->titel, p->spot->desc ? p->spot->desc : "");
	}
	else
	{
		Nasta first;
		crewNext(p, hour(), &first);
		if (!first.ok) { first.f = pf; first.why = "Till jobbet"; }
		setTrip(p, first.f, first.why, 0);
		pev(p, "{0} \341 {1} \341 {2}", from == V_LOBBY ? "Kliver in i entr\216n" : "Kliver ur flyttbilen vid lastkajen", c->titel, p->why ? p->why : "");
		logg(LOGG_PERSON, -1, p->id, "{0} ({1}) kommer till jobbet", pnamn(p), roll_namn[c->roll]);
	}
	(void)hasTemp;
	return p;
}

/* mjukt dygnsskifte: nattskiftet går hem när dagskiftet har kommit, och dagskiftet kommer in genom entrén */
void crewRoll(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->crewId >= 0 && personal[p->crewId].until < 0 && personal[p->crewId].sub < 0) { p->shiftEnd = 1; if (p->timer > CREW_LOOK) p->timer = CREW_LOOK; }
	}
	for (i = 0; i < PERSONAL; i++) if (personal[i].arrive == -1 && !crewPerson(i)) spawnCrew(i, 0, V_LOBBY);
}
void crewStart(void)
{
	int i;
	for (i = 0; i < PERSONAL; i++) if (personal[i].arrive == -1) spawnCrew(i, 1, V_LOBBY);
}

void crewArrivals(void)
{
	int i;
	for (i = 0; i < PERSONAL; i++)
		if (personal[i].arrive >= 0)
		{
			Schemapost *e = &S.sched[S.nsched++];
			e->at = personal[i].arrive; e->vad = SK_PERSONAL; e->arg = i; e->done = 0;
		}
}
