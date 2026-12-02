/*
 * Panoramahissen fastnar på fasaden (pano.js): hydraulventilen låser sig och korgen hänger mellan två våningar
 * utanpå huset. Räddningstjänsten firar ner de instängda en i taget med rep från taket (till takterrassen eller
 * gatan; repet stannar i blåst) eller tar dem nerför stegbilens stege (når de nedre våningarna). Driftchefen
 * väljer, annars räddningsledaren. När alla är ute lagar hissteknikern hydrauliken.
 */
#include <math.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

static Strom *PA_;                       /* stream('panorama') */
void fasad_init(void) { if (!PA_) PA_ = strom("panorama"); }

#define PANO_CREW_S 14.0
#define PANO_DEFAULT_S 18.0
#define RIG_T 6.0
#define RAISE_T 8.0
#define ROPE_V 95.0
#define RETURN_T 3.0
#define CLIMB_PER_FLOOR 1.6
#define LADDER_MAX 5
#define WIND_STOP 0.45
#define TERRACE_Y K_FLOOR_Y(V_SEAM_F)

Person *nextOutPublic(Hiss *e);           /* drift.c: förtur, sedan den som suttit fast längst */
void exitOne(Hiss *e, Person *p, int pf, const char *why);

static int midFloor(Hiss *e)
{
	double fr = e->pos - floor(e->pos), lo = e->minF > V_LOBBY ? e->minF : V_LOBBY;
	return fr > 0.35 && fr < 0.75 && e->pos > lo + 0.6;
}
int panoDue(Hiss *e) { return e->panoNext && e->mode == M_NORMAL && e->state == H_MOVING && midFloor(e) && e->npass > 0; }
/* spelaren: panoramahissen fastnar nästa gång den kör med folk mellan två våningar */
int triggerPano(void)
{
	int k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->facade)
		{
			if (!panoCandidate(e) || S.pano.finns) return 0;
			e->panoNext = 1;
			logg(LOGG_ALERT, e->id, -1, "{0} hackar p\214 fasaden \320 det luktar hydraulolja\311", e->name);
			return 1;
		}
	}
	return 0;
}
int ladderReach(Hiss *e) { return e->pos <= V_LOBBY + LADDER_MAX; }
int ropeWindy(void) { return windAt() > WIND_STOP; }
static int autoHow(Hiss *e) { return !ropeWindy() || !ladderReach(e) ? PH_ROPE : PH_LADDER; }

/* korgen tvärstannar på fasaden: de instängda väntar på räddningstjänsten */
void panoStick(Hiss *e)
{
	int high;
	e->panoNext = 0; e->breakNext = 0; e->trapNext = 0;
	bounceBoarders(e);
	setMode(e, M_BROKEN); e->hold = 0; e->parkTarget = SAKNAS; e->target = SAKNAS; e->targetKind = T_INGEN; e->v = 0; e->dir = 0; e->state = H_IDLE;
	e->floor = (int)jsround(e->pos); e->ncarCalls = 0;
	memset(&e->fault, 0, sizeof(e->fault));
	e->hasFault = 1; e->fault.what = -1; e->fault.kind = -1; e->fault.t0 = S.t;
	e->fault.need = s_rand(PA_, 20, 30); e->fault.trapped = 1; e->fault.pano = 1; e->fault.n = e->npass;
	e->fault.nextTalk = S.t + s_rand(PA_, 2, 4);
	high = V_TERRACE_F >= 0 && e->pos >= V_SEAM_F;
	memset(&S.pano, 0, sizeof(S.pano));
	S.pano.finns = 1; S.pano.car = e->id; S.pano.t0 = S.t; S.pano.ph = PA_STUCK; S.pano.how = PH_INGEN;
	S.pano.crewAt = S.t + PANO_CREW_S; S.pano.n = e->npass; S.pano.toF = high ? V_TERRACE_F : V_LOBBY;
	S.stats.faults++; S.stats.panoStuck++;
	{
		int i;
		for (i = 0; i < e->npass; i++) pev(e->passengers[i], "Hiss {0} tv\212rstannade utanp\214 huset \320 vi h\212nger p\214 fasaden! (hydrauliken)", e->name);
	}
	logg(LOGG_ALERT, e->id, -1, "{0} sitter fast p\214 fasaden mellan tv\214 v\214ningar \320 {1} inst\212ngda, r\212ddningstj\212nsten larmas", e->name, taltext(e->npass));
	fx(shaftCX(e->id), K_FLOOR_Y(e->pos) - K_CAR_H - 30, "KLONK!", 0xff9f1c, 1.6, 0);
	rerouteStranded();
	rebuildPicks();
	incidentStarted(-1);
}

/* välj hur de instängda ska ut (by: 1 = chefen, 2 = räddningsledaren); 0 om det inte går */
int setPanoHow(int how, int by)
{
	Hiss *e;
	int i;
	if (!S.pano.finns || S.pano.ph == PA_DONE) return 0;
	e = &S.elevators[S.pano.car];
	if (how == PH_LADDER && !ladderReach(e)) return 0;
	if (S.pano.how == how) return 1;
	S.pano.how = how; S.pano.by = by;
	if (by == 2) logg(LOGG_ALERT, e->id, -1, "R\212ddningsledaren best\212mmer: {0}", how == PH_ROPE ? "firas ner med rep fr\214n taket" : "stegbilen fr\214n gatan");
	for (i = 0; i < S.npeople; i++) if (S.people[i]->rescue && S.people[i]->state == P_OFFICE) S.people[i]->timer = 0;
	return 1;
}

/* räddarens nästa beslut: taket för repet, gatan (entrén) för stegbilen, hem när det är klart */
void rescueNext(Person *p, Nasta *n)
{
	int want;
	if (!S.pano.finns || S.pano.ph == PA_DONE) { n->ok = 1; n->f = p->exitFloor; n->why = "Alla \212r ute \320 tillbaka till r\212ddningsbilen"; n->leaving = -1; return; }
	want = S.pano.how == PH_ROPE ? V_ROOF : V_LOBBY;
	if (inFireZone(want) || p->floor == want) { NASTA_INGEN(n); return; }
	n->ok = 1; n->f = want; n->why = S.pano.how == PH_ROPE ? "R\212ddningstj\212nsten: upp p\214 taket med repet" : "R\212ddningstj\212nsten: ut till stegbilen"; n->leaving = 0;
}

static void spawnRescuer(int i)
{
	static const char *const TASK = "R\212ddningstj\212nsten: tar ut de inst\212ngda ur panoramahissen";
	Person *p = makePerson(SORT_STAFF, V_LOBBY, -30 - i * 18, 0);
	Nasta first;
	p->role = ROLL_RADDARE; p->rescue = 1; p->fit = 1; p->exitFloor = V_LOBBY;
	p->look.shirt = 0xc81e3a; p->look.pants = 0x2b2f45; p->look.tie = 0; p->look.acc = 0; p->look.hair = 1; p->look.hairC = 0xffd23f; p->look.stripe = 1;
	p->nearX = K_INNER_X1 - 22 - i * 16;
	p->task = TASK;
	rescueNext(p, &first);
	setTrip(p, first.ok ? first.f : V_LOBBY, first.ok && first.why ? first.why : "R\212ddningstj\212nsten: vid panoramahissen", 0);
	folk_add(p);
	pev(p, "Kliver ur r\212ddningsbilen med rep och sele \341 {0}", p->why ? p->why : "");
	logg(LOGG_PERSON, -1, p->id, "{0} (r\212ddningstj\212nsten) g\214r in", pnamn(p));
}

static int crewAtFloor(int f)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->rescue && !p->dead && p->state == P_OFFICE && p->floor == f) return 1;
	}
	return 0;
}
static int anyRescuer(void)
{
	int i;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->rescue && !S.people[i]->dead) return 1;
	return 0;
}

/* framme på terrassen eller gatan: vidare dit hen skulle */
static void land(Hiss *e, Person *p)
{
	int f = p->ropeF != SAKNAS ? p->ropeF : V_LOBBY;
	p->ropeF = SAKNAS;
	S.pano.out++;
	exitOne(e, p, f, S.pano.setup == PH_ROPE ? "Nedfirad fr\214n panoramahissen" : "Nedkl\212ttrad fr\214n panoramahissen");
	p->x = f == V_LOBBY ? -30 : K_INNER_X1 - 8;
	pev(p, "{0} efter {1} s p\214 fasaden \320 {2}", S.pano.setup == PH_ROPE ? "Firad ner" : "Nere p\214 gatan", taltext(jsround(S.t - S.pano.t0)),
		s_rng(PA_) < 0.5 ? "benen skakar" : "aldrig mer panoramahiss");
	logg(LOGG_ALERT, e->id, p->id, "{0} \212r nere {1} ({2}/{3})", pnamn(p), f == V_LOBBY ? "p\214 gatan" : "p\214 takterrassen", taltext(S.pano.out), taltext(S.pano.n));
}

static void finish(Hiss *e)
{
	int i;
	S.pano.ph = PA_DONE; S.pano.t1 = S.t;
	e->fault.trapped = 0;   /* (nu kan teknikern laga hydrauliken) */
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->rescue && p->state == P_OFFICE && p->timer > 1) p->timer = 1;
	}
	{
		const char *how = S.pano.setup == PH_ROPE
			? (S.pano.n == 1 ? "r\212ddningstj\212nsten firade ner hen med rep fr\214n taket" : "r\212ddningstj\212nsten firade ner dem en i taget med rep fr\214n taket")
			: (S.pano.n == 1 ? "hen kl\212ttrade ner f\232r stegbilens stege" : "de kl\212ttrade ner f\232r stegbilens stege");
		logg(LOGG_ALERT, e->id, -1, "Alla ute ur {0} \320 {1} r\212ddade p\214 {2} s", e->name, taltext(S.pano.out), taltext(jsround(S.t - S.pano.t0)));
		incidentOverT(INC_PANO, Tx("Alla \212r ute ur {0}", e->name), Tx("{0} satt fast p\214 fasaden i {1} s \320 {2}. Hissteknikern byter hydraulventilen innan {3} g\214r igen.",
			taltext(S.pano.n), taltext(jsround(S.t - S.pano.t0)), how, e->name), -1, e->id);
	}
}

void panoTick(void)
{
	Hiss *e;
	Person *p;
	int i, toF;
	double y0, y1, dur;
	if (!S.pano.finns) return;
	e = &S.elevators[S.pano.car];
	if (S.pano.ph == PA_DONE) { if (!anyRescuer()) { S.pano.finns = 0; logg(LOGG_ALERT, -1, -1, "R\212ddningsbilen \214ker iv\212g"); } return; }
	if (S.t >= S.pano.crewAt && !S.fire.finns && !anyRescuer())
	{
		if (S.pano.crew) logg(LOGG_ALERT, e->id, -1, "R\212ddningstj\212nsten \212r tillbaka vid panoramahissen");
		else logg(LOGG_ALERT, e->id, -1, "R\212ddningstj\212nsten \212r p\214 plats vid {0}", e->name);
		S.pano.crew = 1;
		for (i = 0; i < 2; i++) spawnRescuer(i);
	}
	if (!S.pano.how && S.pano.crew && S.t >= S.pano.crewAt + PANO_DEFAULT_S) setPanoHow(autoHow(e), 2);
	if (!S.pano.how) return;
	if (S.pano.setup && S.pano.setup != S.pano.how && !S.pano.rider.finns) { S.pano.setup = PH_INGEN; S.pano.ph = PA_STUCK; }
	if (S.pano.how == PH_LADDER && !ladderReach(e)) { S.pano.how = PH_ROPE; return; }
	if (S.pano.ph == PA_STUCK)
	{
		if (S.pano.how == PH_ROPE ? !crewAtFloor(V_ROOF) : !crewAtFloor(V_LOBBY)) return;
		S.pano.ph = PA_RIG; S.pano.t = S.t + (S.pano.how == PH_ROPE ? RIG_T : RAISE_T); S.pano.setup = S.pano.how;
		if (S.pano.how == PH_ROPE) logg(LOGG_ALERT, e->id, -1, "R\212ddarna riggar ett rep p\214 taket ovanf\232r {0}", e->name);
		else logg(LOGG_ALERT, e->id, -1, "Stegbilen reser stegen upp mot {0}", e->name);
		for (i = 0; i < e->npass; i++) pev(e->passengers[i], S.pano.how == PH_ROPE ? "R\212ddningstj\212nsten \212r p\214 taket ovanf\232r oss!" : "Stegbilen kommer \320 de reser stegen mot oss!");
		return;
	}
	if (S.pano.ph == PA_RIG) { if (S.t >= S.pano.t) { S.pano.ph = PA_LOWER; S.pano.next = S.t; } return; }
	/* ---- en i taget ner ---- */
	if (S.pano.rider.finns)
	{
		p = 0;
		for (i = 0; i < S.npeople; i++) if (S.people[i]->id == S.pano.rider.id) { p = S.people[i]; break; }
		if (!p || S.t < S.pano.rider.t0 + S.pano.rider.dur) return;
		land(e, p);
		S.pano.rider.finns = 0; S.pano.next = S.t + (S.pano.setup == PH_ROPE ? RETURN_T : 1);
		return;
	}
	if (S.t < S.pano.next) return;
	p = nextOutPublic(e);
	if (!p) { finish(e); return; }
	if (S.pano.setup == PH_ROPE && ropeWindy())
	{
		if (!S.pano.noted) logg(LOGG_ALERT, e->id, -1, "F\232r bl\214sigt f\232r repet \320 r\212ddarna v\212ntar ut vinden p\214 taket");
		S.pano.noted = 1;
		return;
	}
	S.pano.noted = 0;
	toF = S.pano.setup == PH_ROPE ? S.pano.toF : V_LOBBY;
	y0 = K_FLOOR_Y(e->pos); y1 = toF == V_LOBBY ? K_GROUND_Y : TERRACE_Y;
	dur = S.pano.setup == PH_ROPE ? 1 + fabs(y1 - y0) / ROPE_V : 2 + (fabs(y1 - y0) / K_FLOOR_H) * CLIMB_PER_FLOOR;
	{
		int k = 0;
		for (i = 0; i < e->npass; i++) if (e->passengers[i] != p) e->passengers[k++] = e->passengers[i];
		e->npass = k;
	}
	p->state = P_ROPE; p->ropeF = toF;
	S.pano.rider.finns = 1; S.pano.rider.id = p->id; S.pano.rider.t0 = S.t; S.pano.rider.dur = dur;
	S.pano.rider.y0 = y0; S.pano.rider.y1 = y1; S.pano.rider.how = S.pano.setup;
	if (S.pano.setup == PH_ROPE) pev(p, "Selen p\214 \320 firas ner l\212ngs fasaden till {0}", toF == V_LOBBY ? "gatan" : "takterrassen");
	else pev(p, "Kl\212ttrar ut p\214 stegen och ner mot gatan");
	if (p->cast >= 0) say(p, REPLIK_ROPE, 0);
}

/* driftchefen: rep från taket, eller stegbilen om det blåser och den når */
void panoChiefTick(void)
{
	Hiss *e;
	int windy, reach, how;
	if (!S.pano.finns || S.pano.ph == PA_DONE || !chef_fri("pano")) return;
	e = &S.elevators[S.pano.car]; windy = ropeWindy(); reach = ladderReach(e);
	if (har_beslut("pano") && !(S.pano.how == PH_ROPE && windy && reach && !S.pano.rider.finns)) return;
	if (S.t - S.pano.t0 < 2) return;
	how = windy && reach ? PH_LADDER : PH_ROPE;
	if (!setPanoHow(how, 1)) return;
	if (how == PH_LADDER) beslut("pano", INC_PANO, e->id, Tx("Stegbilen fr\214n gatan"), Tx("{0} m/s \212r f\232r bl\214sigt f\232r repet, och stegen n\214r upp till {1}", taltext((long)windMs()), e->name), Tx("Stegbilen \320 det bl\214ser f\232r mycket f\232r rep!"));
	else if (windy) beslut("pano", INC_PANO, e->id, Tx("Firas ner \320 n\212r vinden mojnar"), Tx("stegbilen n\214r inte upp till {0}, och i {1} m/s kan r\212ddarna inte fira n\214gon \320 de v\212ntar p\214 taket", e->name, taltext((long)windMs())), Tx("Vi f\214r v\212nta ut vinden\311"));
	else beslut("pano", INC_PANO, e->id, Tx("Firas ner med rep fr\214n taket"), Tx("hydrauliken g\214r inte att veva \320 r\212ddningstj\212nsten firar ner dem en i taget {0}", oversatt(S.pano.toF == V_LOBBY ? "ner till gatan" : "in p\214 takterrassen")), Tx("Fira ner dem fr\214n taket!"));
}
/* beslutet gäller inte längre när alla är ute (chief.done i registret) */
void panoChiefDone(void) { if (!S.pano.finns || S.pano.ph == PA_DONE) { beslut_slut("pano"); } }
