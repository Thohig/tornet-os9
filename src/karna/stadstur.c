/*
 * Stadsturen (tour.js): en turistbuss stannar vid hållplatsen, guiden med flaggan leder fjorton turister till
 * takterrassen och Sky Café (det som har öppet hela besöket) och tillbaka. Den som inte hinner med blir kvar;
 * vid avgång tutar bussen och går efter en stund utan dem som inte är ombord. Spelaren skickar bussen
 * (act('bus') och Murphys lag). Egen slumpström "turistbuss".
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "karna.h"
#include "drift.h"
#include "incidenter.h"

static Strom *TB_;                        /* stream('turistbuss') */
void stadstur_init(void) { if (!TB_) TB_ = strom("turistbuss"); }

#define FIRST_LEG_S 100.0
#define LEG_S 55.0
#define WAIT_S 150.0
#define GRACE_S 40.0
#define BUS_FROM (1198 + 520.0)
#define BUS_V 90.0
#define BX1_ 1198.0

static double hAfter(double h, double s) { int i; for (i = 0; i < s; i++) h += time_scale(h) / 3600; return h; }
static int stopKind(int f) { return f == V_ROOF ? 0 : f == V_CAFE ? 1 : 2; }   /* takterrassen, Sky Café, bussen */
static const double STAY[3] = { 30, 40, 0 };
static const char *const WHY[3] = { "Stadsturen: Utsikten fr\214n takterrassen", "Stadsturen: Fika i Sky Caf\216", "Stadsturen: Tillbaka till bussen" };
static const char *const PLACE[3] = { "takterrassen", "Sky Caf\216", "bussen" };
static const char *place(int f) { return PLACE[stopKind(f)]; }

/* dagens rutt: takterrassen och Sky Café om de har öppet hela besöket */
static int plan(double h, int *stops)
{
	static const int FS[2] = { V_ROOF, V_CAFE };
	int n = 0, i;
	for (i = 0; i < 2; i++)
	{
		int f = FS[i];
		double end;
		if (f < 0) continue;
		end = hAfter(h, FIRST_LEG_S + LEG_S * (n + 1)) + STAY[stopKind(f)] * room_scale(h) / 3600;
		if (floorOpen(f, h) && floorOpen(f, end)) stops[n++] = f;
	}
	return n;
}
static double departure(double h, const int *stops, int n)
{
	int i;
	for (i = 0; i < n; i++) { h = hAfter(h, i ? LEG_S : FIRST_LEG_S); h += STAY[stopKind(stops[i])] * room_scale(h) / 3600; }
	h = hAfter(h, LEG_S);
	return ceil(h * 4) / 4;
}
static const char *route(void)
{
	if (S.tour.nstops <= 2) return place(S.tour.stops[0]);
	{
		static char s[48];   /* (route i tour.js: platserna ihop med " och ") */
		snprintf(s, sizeof(s), "%s och %s", place(S.tour.stops[0]), place(S.tour.stops[1]));
		return s;
	}
}

/* första kvarten från h då bussen har något att visa; -1 = inte mer i dag */
double busFrom(double h)
{
	double q;
	int s[3];
	for (q = h; q < K_END_H; q = floor(q * 4 + 1) / 4) if (plan(q, s)) return q;
	return -1;
}

/* spelaren skickar en turistbuss: antalet som kommer (0 = inget att se nu, -1 = en buss står redan här) */
int spawnBus(void)
{
	double h = hour();
	int n;
	if (S.tour.finns) return -1;
	if (S.fire.finns) return 0;
	memset(&S.tour, 0, sizeof(S.tour));
	n = plan(h, S.tour.stops);
	if (!n) return 0;
	S.tour.stops[n] = V_LOBBY; S.tour.nstops = n + 1;
	S.tour.finns = 1; S.tour.ph = TB_IN; S.tour.x = BUS_FROM; S.tour.si = -1; S.tour.guide = -1;
	S.tour.departH = departure(h, S.tour.stops, n); S.tour.t0 = S.t; S.tour.arriveH = h;
	logg(LOGG_SYS, -1, -1, "{0} sv\212nger in mot h\214llplatsen \320 en guidad tur med {1} turister", "Stadsturen", taltext(TOUR_N));
	return TOUR_N + 1;
}

static Person *byId(long id) { return personById(id); }
/* gruppens medlemmar som fortfarande är med */
static int crew(Person **ut)
{
	int i, n = 0;
	for (i = 0; i < S.tour.nmem; i++) { Person *p = byId(S.tour.members[i]); if (p && p->tour) ut[n++] = p; }
	return n;
}
static Person *guideOf(Person **live, int n) { int i; for (i = 0; i < n; i++) if (live[i]->id == S.tour.guide && live[i]->guide) return live[i]; return 0; }
static int there(Person *p, int f) { return p->floor == f && p->state == P_OFFICE && !p->evac; }

static void arrive(void)
{
	Person *all[TOUR_N + 1], *g = makePerson(SORT_VIS, V_LOBBY, -30, 0);
	int i;
	g->guide = 1; g->tour = 1; g->polite = 1; g->space = 9; g->title = "Guide p\214 Stadsturen";
	g->look.shirt = 0xff8c42; g->look.tie = 0;
	all[0] = g;
	folk_add(g);
	for (i = 0; i < TOUR_N; i++)
	{
		Person *p = makePerson(SORT_VIS, V_LOBBY, -54 - i * 22, 0);
		folk_add(p);
		p->tour = 1; p->space = 9;
		if (s_rng(TB_) < 0.3) { p->cargo.kind = LAST_RYGGSACK; p->cargo.kg = 8; }
		all[i + 1] = p;
	}
	for (i = 0; i <= TOUR_N; i++)
	{
		Person *p = all[i];
		setTripDefault(p, S.tour.stops[0], WHY[stopKind(S.tour.stops[0])]);
		if (p->guide) pev(p, "Kliver av bussen med flaggan i h\232gsta hugg \341 guidar {0} turister", taltext(TOUR_N));
		else pev(p, "Kliver av turistbussen \341 {0}", p->why ? p->why : "");
		S.tour.members[S.tour.nmem++] = p->id;
	}
	S.tour.guide = g->id; S.tour.n0 = TOUR_N + 1; S.tour.si = 0; S.tour.ph = TB_GO;
	speak_v(g, "V\212lkomna till Tornet! F\232lj flaggan \320 f\232rst {0}!", place(S.tour.stops[0]));
	notis(NOTIS_INFO, Tx("Stadsturen"), Tx("{0} turister och guiden {1} ska se {2}. Bussen g\214r {3}.", taltext(TOUR_N), g->name, route(), klocka(S.tour.departH)), V_LOBBY, -1);
	logg(LOGG_SYS, -1, -1, "{0} st\214r vid h\214llplatsen: guiden {1} och {2} turister ska se {3} \320 bussen g\214r {4}", "Stadsturen", g->name, taltext(TOUR_N), route(), klocka(S.tour.departH));
}

static void gathered(Person **live, int n)
{
	int f = S.tour.stops[S.tour.si];
	Person *g = guideOf(live, n);
	char a[16], b[16];
	S.tour.ph = TB_AT; S.tour.waitT = 0;
	S.tour.stay = STAY[stopKind(f)];
	if (g)
	{
		int k = (int)s_pick(TB_, 2);
		sprintf(a, "%d", n - 1); sprintf(b, "%d", n);
		if (f == V_ROOF)
		{
			if (k == 0) speak_v2(g, "\311{0}, {1}! Alla h\212r. D\212r borta ser ni hela stan!", a, b);
			else speak_v(g, "{0}! Ingen kvar i hissen? Titta, d\212r \212r tunnelbanebron!", b);
		}
		else
		{
			if (k == 0) speak_v(g, "{0}, alla h\212r! Tjugo minuter fika \320 sedan samlas vi vid hissarna.", b);
			else speak_v(g, "\311och {0}! Kanelbullarna h\212r \212r k\212nda i hela stan.", b);
		}
	}
	logg(LOGG_PERSON, -1, S.tour.guide, "{0}: alla {1} framme p\214 {2} ({3})", "Stadsturen", taltext(n), place(f), vaning_et(f));
}
static void tourMoveOn(Person **live, int n, int rush)
{
	int from = S.tour.stops[S.tour.si], to, last, i;
	Person *g = guideOf(live, n);
	S.tour.si = rush ? S.tour.nstops - 1 : S.tour.si + 1;
	to = S.tour.stops[S.tour.si]; last = to == V_LOBBY;
	for (i = 0; i < n; i++)
	{
		Person *p = live[i];
		if (p->floor != from || p->state != P_OFFICE) continue;
		p->x = p->spot ? p->spot->x : p->x;
		releaseSpot(p);
		setTrip(p, to, WHY[stopKind(to)], last);
	}
	if (g)
	{
		if (rush) speak(g, "Nu f\214r vi skynda oss \320 bussen g\214r snart!");
		else if (last) speak(g, "Dags att g\214 tillbaka till bussen, f\232lj flaggan!");
		else speak_v(g, "F\232lj flaggan \320 nu {0}!", place(to));
	}
	S.tour.ph = last ? TB_BACK : TB_GO;
	if (last) S.tour.backH = hour();
}
static int leaveBehind(Person **live, int n)
{
	int f = S.tour.stops[S.tour.si], i, k = 0, left = 0, len = 0;
	Person *g = guideOf(live, n), *first = 0;
	char namn[64];
	namn[0] = 0;
	for (i = 0; i < n; i++)
	{
		Person *p = live[i];
		if (there(p, f)) { live[k++] = p; continue; }
		p->tour = 0; S.tour.nlost++; left++;
		if (!first) first = p;
		len += snprintf(namn + len, len < 64 ? 64 - len : 0, "%s%s", left > 1 ? " och " : "", p->name);
		if (len > 63) len = 63;
		pev(p, "Tappade bort {0} \320 f\214r klara sig sj\212lv", "Stadsturen");
	}
	if (g && left)
	{
		if (left > 1) speak_v(g, "Vi kan inte v\212nta l\212ngre \320 {0} f\214r hitta bussen sj\212lva.", namn);
		else speak_v(g, "Vi kan inte v\212nta l\212ngre \320 {0} f\214r hitta bussen sj\212lv.", first->name);
	}
	if (left) logg(LOGG_PERSON, -1, S.tour.guide, "{0} g\214r vidare utan {1} som inte kom fram till {2}", "Stadsturen", taltext(left), place(f));
	return k;
}
static void honk(Person **live, int n)
{
	int i;
	fx(BUS_STOP_X + 20, K_GROUND_Y - 44, "TUUT!", 0xffd23f, 1.4, 18);
	if (!S.tour.honked)
	{
		S.tour.honked = 1;
		logg(LOGG_SYS, -1, -1, "{0} tutar \320 det \212r avg\214ng och {1} \212r inte ombord \212n", "Stadsturen", taltext(n));
	}
	for (i = 0; i < n; i++) if (!live[i]->hurry) { live[i]->hurry = 1; live[i]->speedMul *= 1.6; pev(live[i], "Bussen tutar \320 springer!"); }
}
static void depart(Person **live, int n)
{
	int i;
	long late = jsround((hour() - S.tour.departH) * 60);
	const char *when, *miss, *lost;
	for (i = 0; i < n; i++) { live[i]->tour = 0; S.tour.nmissed++; pev(live[i], "Missade bussen \320 {0} gick utan hen", "Stadsturen"); }
	S.tour.ph = TB_OUT;
	when = late > 2 ? T_in(Tx("{0} min sent", taltext(late))) : "i tid";
	miss = S.tour.nmissed ? T_in(Tx(" \320 {0} missade bussen", taltext(S.tour.nmissed))) : "";
	lost = S.tour.nlost ? T_in(Tx(", {0} tappades bort p\214 v\212gen", taltext(S.tour.nlost))) : "";
	logg(LOGG_SYS, -1, -1, "{0} g\214r {1} med {2} av {3} ombord{4}", "Stadsturen", when, taltext(S.tour.aboard), taltext(S.tour.n0), miss);
	dag_handelse(NOTIS_INFO, Tx("Stadsturen"), Tx("{0} turister och guiden s\214g {1}. Bussen gick {2} med {3} av {4} ombord{5}{6}.", taltext(S.tour.n0 - 1), route(), when,
		taltext(S.tour.aboard), taltext(S.tour.n0), miss, lost));
}

void tourTick(double dt)
{
	Person *live[TOUR_N + 1];
	int n, f, late;
	double h;
	if (!S.tour.finns) return;
	if (S.tour.ph == TB_IN)
	{
		double k = (S.tour.x - BUS_STOP_X) / 60 + 0.25, nx = S.tour.x - BUS_V * dt * (k < 1 ? k : 1);
		S.tour.x = nx > BUS_STOP_X ? nx : BUS_STOP_X;
		if (S.tour.x <= BUS_STOP_X + 0.5) { if (S.fire.finns) return; arrive(); }
		return;
	}
	if (S.tour.ph == TB_OUT) { S.tour.x -= BUS_V * dt; if (S.tour.x < BX1_ - BUS_LEN - 20) S.tour.finns = 0; return; }
	if (S.heist.finns && S.heist.ph != KU_DONE) return;
	n = crew(live);
	if (S.tour.ph == TB_BACK) S.tour.aboard = S.tour.n0 - S.tour.nlost - n;
	h = hour(); late = h >= S.tour.departH;
	if (S.tour.ph == TB_BACK && !n) { depart(live, n); return; }
	if (late && !S.fire.finns && (S.tour.ph == TB_BACK || S.tour.ph == TB_AT))
	{
		S.tour.honkT -= dt;
		if (S.tour.honkT <= 0) { S.tour.honkT = s_rand(TB_, 3, 5); honk(live, S.tour.ph == TB_BACK ? n : 0); }
	}
	if (S.tour.ph == TB_BACK)
	{
		if (late && !S.fire.finns) S.tour.graceT += dt;
		if (S.tour.graceT > GRACE_S) depart(live, n);
		return;
	}
	f = S.tour.stops[S.tour.si];
	if (S.tour.ph == TB_GO)
	{
		int i, framme = 0;
		for (i = 0; i < n; i++) if (there(live[i], f)) framme++;
		if (n && framme == n) { gathered(live, n); return; }
		if (framme * 2 >= n && S.power && !S.fire.finns) S.tour.waitT += dt;
		if (S.tour.waitT > WAIT_S) { n = leaveBehind(live, n); if (n) gathered(live, n); else S.tour.ph = TB_BACK; }
		return;
	}
	if (S.fire.finns) return;
	S.tour.stay -= dt * activity_rate(h);
	if (hAfter(h, LEG_S) >= S.tour.departH && !S.tour.hurried) { S.tour.hurried = 1; tourMoveOn(live, n, 1); return; }
	if (S.tour.stay <= 0) tourMoveOn(live, n, 0);
}

/* på takterrassen står gruppen ute och syns (tourSpot): guiden närmast korridoren, turisterna runt hen */
int tourSpotX(Person *p, int f, double *x, int *face, const char **desc)
{
	static const char *const DESC[4] = { "Tittar p\214 utsikten", "Fotograferar stan", "Lyssnar p\214 guiden", "Pekar ut tunnelbanebron" };
	if (f != V_ROOF || !S.tour.finns) return 0;
	if (p->guide) { *x = K_DOOR_X + 18; *face = 1; *desc = T_in(Tx("Ber\212ttar om utsikten f\232r {0}", "Stadsturen")); return 1; }
	*x = K_DOOR_X + s_rand(TB_, 36, 290);
	*face = s_rng(TB_) < 0.6 ? -1 : 1;
	*desc = DESC[s_pick(TB_, 4)];
	return 1;
}
void tourReset(void) { S.tour.finns = 0; }
