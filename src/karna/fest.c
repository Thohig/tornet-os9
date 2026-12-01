/*
 * Firmafesten (party.js): ett företag har fest, kollegorna kommer med ballonger och tårtan kommer med bud genom
 * entrén. Ballongerna fastnar i de vanliga hissdörrarna; driftchefen låter dem ta varuhissen (varu) eller vilken
 * hiss som helst (alla). En gång per dygn.
 */
#include <string.h>

#include "karna.h"

static Strom *FE_;                        /* stream('firmafest') */
void fest_init(void) { if (!FE_) FE_ = strom("firmafest"); }

#define GUESTS 10
#define STUCK_P 0.4
#define POP_P 0.3

int balloons(Person *p) { return p->cargo.kind == LAST_BALLONGER; }
int balloonFreight(Person *p) { return balloons(p) && S.party.finns && S.party.mode == PF_VARU; }

/* de som kan bli bjudna: anställda som sitter på sina kontor (inte på festvåningen) */
static int invitable(int f, Person **ut)
{
	int i, n = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->kind == SORT_EMP && !p->role && p->crewId < 0 && !p->dead && !p->leaving && p->state == P_OFFICE
			&& p->floor == p->home && p->home != f && !p->party && p->cast < 0) { if (ut) ut[n] = p; n++; }
	}
	return n;
}
/* våningar där en fest kan hållas: kontor som har öppet en stund till och där någon är på jobbet */
static int hosts(double h, int *ut)
{
	int off[V_FLOORS], no = officeFloors(off), i, j, n = 0;
	for (i = 0; i < no; i++)
	{
		int f = off[i];
		if (f == V_LOBBY || !floorOpen(f, h) || !floorOpen(f, h + 1.5)) continue;
		for (j = 0; j < S.npeople; j++)
		{
			Person *p = S.people[j];
			if (p->kind == SORT_EMP && p->home == f && p->floor == f && !p->dead) { ut[n++] = f; break; }
		}
	}
	return n;
}
int partyPossible(void)
{
	double h = hour();
	int hs[V_FLOORS];
	return !S.party.finns && S.partyDay != S.day && S.power && !S.fire.finns && h >= 13 && h < 18.5
		&& hosts(h, hs) > 0 && invitable(-1, 0) >= 4;
}

int startParty(void)
{
	int hs[V_FLOORS], nh, f, ni, i, ng;
	Person *inv[MAXFOLK], *c;
	long idx[MAXFOLK];
	double x;
	if (!partyPossible()) return 0;
	nh = hosts(hour(), hs);
	f = hs[s_pick(FE_, nh)];
	ni = invitable(f, inv);
	for (i = 0; i < ni; i++) idx[i] = i;
	s_shuffle(FE_, idx, ni);
	ng = ni < GUESTS ? ni : GUESTS;
	if (ng < 3) return 0;
	S.partyDay = (int)S.day;
	memset(&S.party, 0, sizeof(S.party));
	S.party.finns = 1; S.party.t0 = S.t; S.party.f = f; S.party.ph = PF_ON; S.party.mode = PF_INGEN;
	S.party.endAt = S.t + s_rand(FE_, 150, 210); S.party.cake = -1;
	for (i = 0; i < HISSAR; i++) S.party.seen[i] = -1;
	for (i = 0; i < ng; i++)
	{
		Person *p = inv[idx[i]];
		S.party.guests[S.party.nguests++] = p->id;
		p->party = 1; p->partyBag = p->cargo; p->harPartyBag = 1; p->cargo.kind = LAST_BALLONGER; p->cargo.kg = 1; p->cargo.figur = 0;
		setTripDefault(p, f, 0);
	}
	/* tårtan kommer med bud genom entrén – den väger för mycket för en vanlig hiss */
	x = -30 - s_rand(FE_, 0, 20);
	c = makePerson(SORT_VIS, V_LOBBY, x, 0);
	c->cargo.kind = LAST_TARTA; c->cargo.kg = 25; c->cake = 1;
	folk_add(c);
	setTrip(c, f, 0, 0);
	S.party.cake = c->id;
	incidentStarted();
	return 1;
}
int setPartyMode(int mode)
{
	int i;
	if (!S.party.finns) return 0;
	if (S.party.mode == mode) return 1;
	S.party.mode = mode;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (balloons(p) && (p->state == P_WAIT || p->state == P_TOQUEUE) && p->goal != SAKNAS) setTrip(p, p->goal, p->why, p->leaving);
	}
	return 1;
}

/* gästerna: till festen medan den pågår, och kvar där (1 = festen bestämmer, n->ok = 0: stanna) */
int partyNext(Person *p, Nasta *n)
{
	if (!p->party || !S.party.finns || S.party.ph != PF_ON) return 0;
	if (p->floor == S.party.f) { NASTA_INGEN(n); return 1; }
	n->ok = 1; n->f = S.party.f; n->why = 0; n->leaving = -1;
	return 1;
}
/* framme: gästen minglar, budet lämnar tårtan, och ballongerna följer med hem (1 = timern är satt) */
int partyArrive(Person *p)
{
	if (p->cake && S.party.finns && p->floor == S.party.f && p->cargo.kind)
	{
		p->cargo.kind = LAST_INGEN; p->cargo.kg = 0; S.party.caked = 1; p->timer = 2;
		return 1;
	}
	if (p->party && S.party.finns && S.party.ph == PF_ON && p->floor == S.party.f) { p->timer = s_rand(FE_, 20, 40); return 1; }
	if (balloons(p) && p->harPartyBag && p->floor == p->home) { p->cargo = p->partyBag; p->harPartyBag = 0; }
	return 0;
}

static void finish(void)
{
	int i;
	for (i = 0; i < S.party.nguests; i++)
	{
		int j;
		for (j = 0; j < S.npeople; j++) if (S.people[j]->id == S.party.guests[i]) { S.people[j]->party = 0; break; }
	}
	S.party.finns = 0;
	incidentOver(INC_PARTY);
}

void partyTick(double dt)
{
	int k, i;
	(void)dt;
	if (!S.party.finns) return;
	/* ballongerna fastnar i dörrarna (inte i varuhissens breda dörrar) */
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		Person *who = 0;
		if (e->state != H_DOORS || e->doorPhase != D_CLOSING || e->freight || e->door > 0.7 || S.party.seen[k] == e->trips) continue;
		for (i = 0; i < e->npass; i++) if (balloons(e->passengers[i])) { who = e->passengers[i]; break; }
		if (!who) continue;
		S.party.seen[k] = e->trips;
		if (s_rng(FE_) >= STUCK_P) continue;
		e->bounce = 0.6; S.stats.doorFights++;
		if (s_rng(FE_) < POP_P)
		{
			if (who->harPartyBag) who->cargo = who->partyBag; else { who->cargo.kind = LAST_INGEN; who->cargo.kg = 0; }
			who->harPartyBag = 0;
		}
	}
	if (S.party.ph == PF_ON && S.t >= S.party.endAt)
	{
		S.party.ph = PF_HOME; S.party.homeAt = S.t;
		for (i = 0; i < S.party.nguests; i++)
		{
			Person *p = personById(S.party.guests[i]);
			if (!p) continue;
			p->party = 0;
			if (p->state == P_OFFICE) { double r = s_rand(FE_, 0.5, 6); if (r < p->timer) p->timer = r; }
			else if (p->state == P_WAIT || p->state == P_TOQUEUE) setTrip(p, p->home, 0, 0);
		}
	}
	if (S.party.ph == PF_HOME)
	{
		int left = 0;
		for (i = 0; i < S.party.nguests && !left; i++) { Person *p = personById(S.party.guests[i]); if (p && balloons(p)) left = 1; }
		if (!left || S.t - S.party.homeAt > 240) finish();
	}
}
void partyReset(void) { S.party.finns = 0; S.partyDay = -1; }

/* driftchefen: ballongerna tar varuhissen om den går i vanlig trafik, annars vilken hiss som helst */
static char decParty;
int moveExists(void);
void partyChiefTick(int on)
{
	Hiss *V = 0;
	int k;
	if (!S.party.finns) { decParty = 0; beslut_slut("party"); }
	if (!on || !S.party.finns || S.party.ph != PF_ON || S.t - S.party.t0 < 2 || decParty) return;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].freight) { V = &S.elevators[k]; break; }
	if (V && V->mode == M_NORMAL && !V->indep && !V->medicHold && !moveExists() && setPartyMode(PF_VARU))
	{
		decParty = 1;
		beslut("party", INC_PARTY, -1, Tx("Ballongerna tar varuhissen"), Tx("de fastnar i de vanliga hissd\232rrarna \320 varuhissen har breda d\232rrar"), Tx("Ballongerna i varuhissen, tack!"));
	}
	else if (setPartyMode(PF_ALLA))
	{
		decParty = 1;
		beslut("party", INC_PARTY, -1, Tx("G\212sterna \214ker vilken hiss som helst"), V ? Tx("{0} \212r upptagen", V->name) : Tx("det finns ingen varuhiss"),
			Tx("Akta d\232rrarna med ballongerna!"));
	}
}
