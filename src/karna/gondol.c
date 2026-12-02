/*
 * Fönsterputsaren fastnar (gondola.js): gondolens vinsch kärvar och Hasse hänger fast utanför en våning. Han tas ner
 * genom en lastlucka (hatch), vaktmästaren vevar upp gondolen för hand (crank), eller räddningstjänsten firar ner
 * honom till takterrassen (rope). Driftchefen väljer, annars ringer Hasse själv vaktmästaren.
 */
#include <math.h>
#include <string.h>

#include "karna.h"

static Strom *GO_;                        /* stream('gondolen') */
void gondol_init(void) { if (!GO_) GO_ = strom("gondolen"); }

#define CRANK_V 9.0
#define ROPE_V 26.0
#define HATCH_T 6.0
#define RIG_T 6.0
#define GONDOLA_CREW_S 14.0
#define GONDOLA_DEFAULT_S 16.0
#define HATCH_NEAR 60.0
#define GONDOLA_SLOW_S 70.0
#define WIND_STOP 0.45
#define PARK_Y (K_FLOOR_Y(V_TOP) + 34)
#define TERRACE_Y K_FLOOR_Y(V_SEAM_F)


static Person *cleanerPerson(void)
{
	int i;
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->role == ROLL_FONSTERPUTSARE && p->crewId >= 0 && !p->dead) return p; }
	return 0;
}
int gondolaStuck(void) { return S.gondola.finns && S.gondola.ph == GO_STUCK; }
int gondolaCandidate(void)
{
	double y; int crew, scrub;
	gondol_info(&y, &crew, &scrub);
	return HAS_TOWER && !S.gondola.finns && crew && !cleanerParked() && S.power && !S.fire.finns;
}
static int floorAt(double y) { int f = 0, i; for (i = 0; i < V_FLOORS; i++) if (K_FLOOR_Y(i) >= y) f = i; return f; }
static int hatchNear(double y)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if ((vaningsdata[f].tags & TAG_HATCH) && fabs(K_FLOOR_Y(f) - 22 - y) <= HATCH_NEAR) return f;
	return -1;
}
static int gondolaWindy(void) { return windAt() > WIND_STOP; }

int triggerGondola(void)
{
	double y = *cleanerYp();
	if (!gondolaCandidate()) return 0;
	memset(&S.gondola, 0, sizeof(S.gondola));
	S.gondola.finns = 1; S.gondola.t0 = S.t; S.gondola.ph = GO_STUCK; S.gondola.how = GO_INGEN; S.gondola.y0 = y;
	S.gondola.f = floorAt(y); S.gondola.hatchF = hatchNear(y); S.gondola.jan = -1; S.gondola.ropeY = UNDEF;
	cleanerNoScrub();
	{
		Person *h = cleanerPerson();
		if (h) pev(h, "Vinschen k\212rvar \320 gondolen sitter fast mitt p\214 fasaden!");
		logg(LOGG_ALERT, -1, -1, "Gondolens vinsch k\212rvar \320 {0} sitter fast utanf\232r v\214ning {1}", h ? h->name : "f\232nsterputsaren", vaning_et(S.gondola.f));
		fx(K_INNER_X1 + 60, y - 40, "KNARRK!", 0xff9f1c, 1.6, 0);
	}
	incidentStarted(S.gondola.f);
	return 1;
}

static int dutyFloorG(void) { return S.gondola.how == GO_HATCH ? S.gondola.hatchF : V_ROOF; }
static int dutyDescG(void) { return S.gondola.how == GO_HATCH ? DESC_HATCH : DESC_CRANK; }

int setGondolaHow(int how)
{
	int was;
	Person *jan;
	if (!S.gondola.finns || S.gondola.ph != GO_STUCK) return 0;
	if (how == GO_HATCH && S.gondola.hatchF < 0) return 0;
	if (S.gondola.how == how) return 1;
	was = S.gondola.how;
	S.gondola.how = how; S.gondola.t = 0; S.gondola.noted = 0;
	jan = personById(S.gondola.jan);
	if (how == GO_ROPE)
	{
		dutyDone(jan); S.gondola.jan = -1;
		if (!S.gondola.crew && !S.gondola.crewAt) S.gondola.crewAt = S.t + GONDOLA_CREW_S;
	}
	else if (jan && was != GO_ROPE) moveDuty(jan, dutyFloorG(), dutyDescG());
	return 1;
}

/* räddarens nästa beslut: upp på taket, hem när Hasse är nere */
void gondolaCrewNext(Person *p, Nasta *n)
{
	if (!S.gondola.finns || S.gondola.ph == GO_DONE || S.gondola.how != GO_ROPE) { n->ok = 1; n->f = p->exitFloor; n->why = "F\232nsterputsaren \212r nere \320 tillbaka till r\212ddningsbilen"; n->leaving = -1; return; }
	if (inFireZone(V_ROOF) || p->floor == V_ROOF) { NASTA_INGEN(n); return; }
	n->ok = 1; n->f = V_ROOF; n->why = "R\212ddningstj\212nsten: upp p\214 taket med repet"; n->leaving = 0;
}

static void spawnRescuer(int i)
{
	double x = -30 - i * 18 - s_rand(GO_, 0, 6);
	Person *p = makePerson(SORT_STAFF, V_LOBBY, x, 0);
	Nasta first;
	p->role = ROLL_RADDARE; p->gondola = 1; p->fit = 1; p->exitFloor = V_LOBBY;
	p->look.shirt = 0xc81e3a; p->look.pants = 0x2b2f45; p->look.tie = 0; p->look.acc = 0; p->look.hair = 1; p->look.hairC = 0xffd23f; p->look.stripe = 1;
	p->nearX = K_INNER_X1 - 22 - i * 16;
	p->task = "R\212ddningstj\212nsten: firar ner f\232nsterputsaren fr\214n taket";
	gondolaCrewNext(p, &first);
	setTrip(p, first.ok ? first.f : V_ROOF, first.ok && first.why ? first.why : "R\212ddningstj\212nsten: upp p\214 taket med repet", 0);
	folk_add(p);
	pev(p, "Kliver ur r\212ddningsbilen med rep och sele \341 {0}", p->why ? p->why : "");
	logg(LOGG_PERSON, -1, p->id, "{0} (r\212ddningstj\212nsten) g\214r in", pnamn(p));
}

int moveHoistOn(void);
static void finish(Person *h, int how)
{
	int to = how == GO_HATCH ? S.gondola.hatchF : how == GO_ROPE ? V_TERRACE_F : V_ROOF, i;
	Person *jan;
	S.gondola.ph = GO_DONE; S.gondola.t1 = S.t; S.gondola.ropeY = UNDEF;
	jan = personById(S.gondola.jan);
	dutyDone(jan);
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->gondola && p->state == P_OFFICE && p->timer > 1) p->timer = 1; }
	if (!h) { logg(LOGG_ALERT, -1, -1, "Gondolen vevas upp tom"); return; }
	releaseSpot(h);
	h->floor = to; h->offDuty = 1; h->state = P_OFFICE; h->x = K_INNER_X1 - 30; h->timer = 1;
	folk_egen(h, K_INNER_X1 - 30, PLATS_STAND, -1, SYNS_HALL);
	folk_desc(h, "St\214r p\214 fast mark igen \320 benen skakar");
	{
		const char *sec = taltext(jsround(S.gondola.t1 - S.gondola.t0)), *who = jan ? jan->name : "vaktm\212staren";
		const char *line = how == GO_CRANK ? T_in(Tx("{0} vevade upp gondolen till taket f\232r hand", who))
			: how == GO_HATCH ? T_in(Tx("{0} \232ppnade lastluckan p\214 {1} och Hasse klev in", who, vaning_et(to))) : "r\212ddningstj\212nsten firade ner honom med rep till takterrassen";
		pev(h, "Nere efter {0} s \320 jag tar inte gondolen mer i dag", sec);
		logg(LOGG_ALERT, -1, h->id, "F\232nsterputsaren \212r nere \320 {0}", line);
		incidentOverT(INC_GONDOLA, Tx("F\232nsterputsaren \212r nere"), Tx("{0}{1}", T_in(Tx("{0} h\212ngde fast utanf\232r v\214ning {1} i {2} s \320 {3}. Han putsar inget mer i dag, och gondolen vevas upp tom.",
			h->name, vaning_et(S.gondola.f), sec, line)), moveHoistOn() ? " Hissbalken fick v\212nta p\214 takskenan under tiden." : ""), to, -1);
	}
}

static int anyCrew(void)
{
	int i;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->gondola && !S.people[i]->dead) return 1;
	return 0;
}

static void ropeTick(Person *h, double dt)
{
	int i, onRoof = 0;
	double y;
	if (!anyCrew() && S.t >= S.gondola.crewAt && !S.fire.finns)
	{
		logg(LOGG_ALERT, -1, -1, S.gondola.crew ? "R\212ddningstj\212nsten \212r tillbaka f\232r f\232nsterputsaren" : "R\212ddningstj\212nsten \212r p\214 plats \320 de ska fira ner f\232nsterputsaren fr\214n taket");
		S.gondola.crew = 1;
		for (i = 0; i < 2; i++) spawnRescuer(i);
	}
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->gondola && !p->dead && p->state == P_OFFICE && p->floor == V_ROOF) { onRoof = 1; break; }
	}
	if (!S.gondola.rigged)
	{
		if (!onRoof) return;
		S.gondola.t += dt;
		if (S.gondola.t < RIG_T) return;
		S.gondola.rigged = 1;
		logg(LOGG_ALERT, -1, -1, "Repet \212r riggat p\214 taket \320 Hasse f\214r selen p\214 sig");
		pev(h, "Selen p\214 \320 nu firas jag ner till takterrassen");
	}
	if (gondolaWindy())
	{
		if (!S.gondola.noted) { S.gondola.noted = 1; logg(LOGG_ALERT, -1, -1, "F\232r bl\214sigt f\232r repet \320 r\212ddarna v\212ntar ut vinden p\214 taket"); }
		return;
	}
	S.gondola.noted = 0;
	y = (DEF(S.gondola.ropeY) ? S.gondola.ropeY : *cleanerYp()) + ROPE_V * dt;
	S.gondola.ropeY = y < TERRACE_Y ? y : TERRACE_Y;
	if (S.gondola.ropeY >= TERRACE_Y) finish(h, GO_ROPE);
}

void gondolaTick(double dt)
{
	Person *h, *jan;
	if (!S.gondola.finns) return;
	if (S.gondola.ph == GO_DONE) { if (!anyCrew()) S.gondola.finns = 0; return; }
	h = cleanerPerson();
	if (!h) { finish(0, GO_INGEN); return; }
	if (!S.gondola.how && S.t - S.gondola.t0 >= GONDOLA_DEFAULT_S)
	{
		int how = S.gondola.hatchF >= 0 && !gondolaWindy() ? GO_HATCH : GO_CRANK;
		setGondolaHow(how);
		logg(LOGG_ALERT, -1, -1, "Ingen s\212ger n\214got \320 Hasse ringer sj\212lv vaktm\212staren: {0}", how == GO_HATCH ? "in genom lastluckan" : "vaktm\212staren vevar upp gondolen");
	}
	if (!S.gondola.how) return;
	if (S.gondola.how == GO_ROPE) { ropeTick(h, dt); return; }
	jan = personById(S.gondola.jan);
	if (!jan || jan->dutyKind != DUTY_GONDOLA) { jan = callJanitor(DUTY_GONDOLA, dutyFloorG(), UNDEF, dutyDescG()); S.gondola.jan = jan->id; }
	if (!onDuty(jan, DUTY_GONDOLA)) return;
	if (S.gondola.how == GO_CRANK)
	{
		double *y = cleanerYp();
		*y = *y - CRANK_V * dt > PARK_Y ? *y - CRANK_V * dt : PARK_Y;
		if (*y <= PARK_Y + 1e-6) { *y = PARK_Y; finish(h, GO_CRANK); }
		return;
	}
	if (gondolaWindy())
	{
		if (!S.gondola.noted) { S.gondola.noted = 1; logg(LOGG_ALERT, -1, -1, "F\232r bl\214sigt f\232r att \232ppna lastluckan \320 vaktm\212staren v\212ntar"); }
		return;
	}
	S.gondola.noted = 0;
	S.gondola.t += dt;
	if (S.gondola.t >= HATCH_T) finish(h, GO_HATCH);
}
void gondolaReset(void) { S.gondola.finns = 0; }

/* driftchefen: lastluckan om gondolen hänger vid en och det är lugnt, annars vevar vaktmästaren; går det för
 * långsamt och det inte blåser ringer chefen räddningstjänsten */
void gondolaChiefTick(int on)
{
	int windy;
	Text where;
	if (!S.gondola.finns || S.gondola.ph == GO_DONE) { beslut_slut("gondola"); }
	if (!on || !chef_fri("gondola") || !S.gondola.finns || S.gondola.ph != GO_STUCK || S.t - S.gondola.t0 < 2) return;
	windy = gondolaWindy();
	if (!har_beslut("gondola"))
	{
		if (S.gondola.hatchF >= 0 && !windy && setGondolaHow(GO_HATCH))
		{
			beslut("gondola", INC_GONDOLA, -1, Tx("In genom lastluckan"), Tx("gondolen h\212nger vid lastluckan p\214 {0} \320 vaktm\212staren \232ppnar och Hasse kliver in", vaning_et(S.gondola.hatchF)), Tx("\205ppna lastluckan \214t Hasse!"));
		}
		else if (setGondolaHow(GO_CRANK))
		{
			{
				char vind[64];
				strcpy(vind, windy ? oversatt("det bl\214ser f\232r mycket f\232r rep och lucka \320") : "");
				if (windy) strcat(vind, " ");
				beslut("gondola", INC_GONDOLA, -1, Tx("Vaktm\212staren vevar upp gondolen"), Tx("{0}vinschen g\214r att veva f\232r hand fr\214n taket, en v\214ning i taget", vind),
					Tx("Upp p\214 taket och veva!"));
			}
		}
		return;
	}
	where = Tx("utanf\232r {0}", vaning_et(S.gondola.f));
	if (S.gondola.how == GO_CRANK && !windy && S.t - S.gondola.t0 > GONDOLA_SLOW_S && setGondolaHow(GO_ROPE))
		beslut("gondola", INC_GONDOLA, -1, Tx("R\212ddningstj\212nsten firar ner honom"), Tx("vevandet g\214r f\232r l\214ngsamt \320 Hasse h\212nger fortfarande {0}", T_str(&where)), Tx("Ring r\212ddningstj\212nsten \320 det g\214r f\232r sakta!"));
}
