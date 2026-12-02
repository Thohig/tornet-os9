/*
 * Styrlogiken KNAPPAR (buttons.js): hallknappar ▲/▼ per hissgrupp och våning, våningsknappar i korgen. Styrningen
 * ser aldrig vart folk ska (p.dest) – bara anropen i hallen, ett per våning och riktning. Folk trycker ibland fel
 * (S.mistakes), barn trycker på alla knappar, och antinuisance rensar korgens knappar när de är för många.
 *
 * Anropen sparas i insättningsordning (som nycklarna i S.calls i JS): rebuildPicks lägger hämtningarna i den
 * ordningen, och hämtningarnas ordning styr hissarna.
 */
#include <string.h>

#include "karna.h"
#include "drift.h"
#include "incidenter.h"

static Strom *KN_;                        /* stream('knappar') */
void knappar_init(void) { if (!KN_) KN_ = strom("knappar"); }

#define MAXANROP 160
typedef struct { int g, f, d; double t; int car; } Anrop;   /* car SAKNAS = ingen korg har det */
static Anrop anrop[MAXANROP];
static int nanrop;

int buttonsMode(void) { return S.strategy == STRAT_BUTTONS; }
static double mistakeRate(double base) { return base * (S.mistakes == 0 ? 0 : S.mistakes == 2 ? 3 : 1); }
static int har(unsigned long mask, int f) { return f >= 0 && f < 32 && ((mask >> f) & 1); }
static const char *gruppNamn(int g)
{
	static const char *const N[7] = { "", "l\214ga zonen", "stationsexpressen", "expressen", "h\232ga zonen", "varuhissen", "panoramahissen" };
	return g >= 0 && g < 7 ? N[g] : "";
}
static const char *pil(int d) { return d > 0 ? "^" : "v"; }

static int hitta(int g, int f, int d)
{
	int i;
	for (i = 0; i < nanrop; i++) if (anrop[i].g == g && anrop[i].f == f && anrop[i].d == d) return i;
	return -1;
}
static void ta_bort(int i) { memmove(anrop + i, anrop + i + 1, (nanrop - i - 1) * sizeof(Anrop)); nanrop--; }
void knappar_tom(void) { nanrop = 0; }
int hallLit(int g, int f, int d) { return hitta(g, f, d) >= 0; }
void clearCall(int g, int f, int d) { int i = hitta(g, f, d); if (i >= 0) ta_bort(i); }

/* grupperna som tar p från våningen till delmålet – helst de där någon hiss går (i hissarnas ordning) */
static int banksFor(Person *p, int *ut)
{
	int all[HISSAR], na = 0, n = 0, k, i, j;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *x = &S.elevators[k];
		int fanns = 0;
		if (!elevatorAllows(x->def, p) || !legsCoverPublic(x, p->floor, p->dest)) continue;
		for (i = 0; i < na; i++) if (all[i] == x->group) fanns = 1;
		if (!fanns) all[na++] = x->group;
	}
	for (i = 0; i < na; i++)
		for (j = 0; j < HISSAR; j++) if (S.elevators[j].group == all[i] && !outLong(&S.elevators[j])) { ut[n++] = all[i]; break; }
	if (n) return n;
	memcpy(ut, all, na * sizeof(int));
	return na;
}
static int openHere(int g, Person *p, int closing)
{
	int k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->group == g && operational(e) && e->state == H_DOORS && e->floor == posOf(e, p->floor) && (!closing || e->doorPhase != D_CLOSING)
			&& (e->dir == p->dir || e->dir == 0)) return 1;
	}
	return 0;
}
int bankFor(Person *p)
{
	int g[HISSAR], n = banksFor(p, g), i;
	if (n <= 1) return n ? g[0] : SAKNAS;
	for (i = 0; i < n; i++) if (openHere(g[i], p, 0)) return g[i];
	return g[(int)(s_rng(KN_) * n)];
}
/* finns det en knapp åt det hållet på våningen (går gruppen vidare åt det hållet)? */
static int legHas(unsigned long leg, int f, int d)
{
	int h;
	if (!har(leg, f)) return 0;
	for (h = 0; h < V_FLOORS; h++) if (har(leg, h) && (h - f) * d > 0) return 1;
	return 0;
}
static int hasButton(int g, int f, int d)
{
	int k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *x = &S.elevators[k];
		if (x->group != g) continue;
		if (legHas(x->stops, f, d) || (x->deck2 && legHas(x->upper, f, d))) return 1;
	}
	return 0;
}
static int press(int g, int f, int d)
{
	if (hitta(g, f, d) >= 0 || nanrop >= MAXANROP) return 0;
	anrop[nanrop].g = g; anrop[nanrop].f = f; anrop[nanrop].d = d; anrop[nanrop].t = S.t; anrop[nanrop].car = SAKNAS;
	nanrop++;
	return 1;
}

/* personen kommer fram till hissarna och trycker (ibland fel) */
void pressHallButton(Person *p)
{
	int g = bankFor(p), fresh;
	const char *name;
	p->bank = g; p->assigned = SAKNAS; p->fixAt = 0;
	if (g == SAKNAS) return;
	name = gruppNamn(g);
	if (!allowed(p->floor) || !allowed(p->dest)) return;   /* (brand: sköts i buttonWaitTick) */
	if (openHere(g, p, 1)) { pev(p, "Hiss \214t r\212tt h\214ll st\214r redan \232ppen vid {0} \320 kliver in", name); return; }
	if (s_rng(KN_) < mistakeRate(0.03) && hasButton(g, p->floor, -p->dir))
	{
		press(g, p->floor, -p->dir);
		p->fixAt = S.t + s_rand(KN_, 2, 6);
		S.stats.wrongPress++;
		pev(p, "Trycker {0} vid {1}\311 oj, fel knapp!", pil(-p->dir), name);
		logg(LOGG_BUTTON, -1, p->id, "{0} tryckte {1} i st\212llet f\232r {2} p\214 {3}", pnamn(p), pil(-p->dir), pil(p->dir), vaning_et(p->floor));
		return;
	}
	fresh = press(g, p->floor, p->dir);
	if (fresh) pev(p, "Trycker p\214 {0} vid {1}", pil(p->dir), name);
	if (fresh) logg(LOGG_BUTTON, -1, p->id, "{0} {1} trycker p\214 {2} ({3})", pil(p->dir), pnamn(p), vaning_et(p->floor), name);
	else pev(p, "Knappen {0} vid {1} lyser redan \320 v\212ntar", pil(p->dir), name);
	if (s_rng(KN_) < mistakeRate(0.06) && hasButton(g, p->floor, -p->dir) && press(g, p->floor, -p->dir))
	{
		S.stats.wrongPress++;
		pev(p, "Trycker p\214 b\214da knapparna \320 f\232r s\212kerhets skull");
		logg(LOGG_BUTTON, -1, p->id, "{0} trycker p\214 b\214da knapparna p\214 {1}", pnamn(p), vaning_et(p->floor));
	}
}

/* varje steg för den som väntar (ersätter tilldelningen i de andra lägena) */
void buttonWaitTick(Person *p, double dt)
{
	int i, k;
	if (!allowed(p->floor) || !allowed(p->dest)) { toStairs(p, S.fire.finns && S.fire.mode == FM_RECALL ? "Brand\214terkallning \320 alla hissar avst\212ngda, tar trapporna" : "Hissarna k\232r inte hit pga branden \320 tar trapporna"); return; }
	if (p->bank <= 0) { pressHallButton(p); return; }   /* (0 = GRUPP_INGEN: ingen grupp än) */
	{
		int live = 0;
		for (k = 0; k < HISSAR; k++) if (S.elevators[k].group == p->bank && !outLong(&S.elevators[k])) live = 1;
		if (!live)
		{
			int g[HISSAR], n = banksFor(p, g), alt = SAKNAS;
			for (i = 0; i < n && alt == SAKNAS; i++) if (g[i] != p->bank) alt = g[i];
			if (alt != SAKNAS)
			{
				int altLive = 0;
				for (k = 0; k < HISSAR; k++) if (S.elevators[k].group == alt && !outLong(&S.elevators[k])) altLive = 1;
				if (altLive)
				{
					pev(p, "{0} \212r ur funktion \320 g\214r till {1} i st\212llet", gruppNamn(p->bank), gruppNamn(alt));
					pressHallButton(p);
					return;
				}
			}
		}
	}
	if (p->fixAt > 0 && S.t >= p->fixAt)
	{
		p->fixAt = 0;
		press(p->bank, p->floor, p->dir);
		pev(p, "Trycker p\214 r\212tt knapp: {0}", pil(p->dir));
	}
	if (hitta(p->bank, p->floor, p->dir) < 0 && !(p->fixAt > 0))
	{
		int here = 0;
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			if (e->group == p->bank && operational(e) && e->state == H_DOORS && e->floor == posOf(e, p->floor)) here = 1;
		}
		if (!here) { press(p->bank, p->floor, p->dir); pev(p, "Trycker p\214 {0} igen", pil(p->dir)); }
	}
	i = hitta(p->bank, p->floor, p->dir);
	p->assigned = i >= 0 ? anrop[i].car : SAKNAS;
	if (p->waited > 25 && s_rng(KN_) < mistakeRate(0.06) * dt)
	{
		pev(p, "Trycker p\214 {0} igen\311 och igen\311 (det hj\212lper inte)", pil(p->dir));
		fx(p->x, K_FLOOR_Y(p->floor) - 70, "TRYCK!", 0xffe14d, 0.9, 14);
	}
}

/* antinuisance: fler våningsknappar än rimligt för så få passagerare – alla rensas och trycks igen */
static void antiNuisance(Hiss *e)
{
	int i, n;
	if (e->ncarCalls < e->npass + 3) return;
	n = e->ncarCalls;
	e->ncarCalls = 0;
	{
		for (i = 0; i < e->npass; i++) carCallsAdd(e, posOf(e, e->passengers[i]->dest));
		S.stats.nuisance++;
		logg(LOGG_BUTTON, e->id, -1, "{0}: {1} knappar men bara {2} ombord \320 rensar och l\214ter alla trycka igen", e->name, taltext(n), taltext(e->npass));
	}
}
/* efter påstigning: rätt knapp trycks alltid – ibland också fel, och barn trycker på allt */
void carButtonMistakes(Person *p, Hiss *e)
{
	int f, i;
#define AHEAD(f) (har(e->stops, f) && (f) != e->floor && (e->dir == 0 || ((f) - e->floor) * e->dir > 0))
	if (p->child && s_rng(KN_) < mistakeRate(p->quirk == EGEN_BUS ? 0.6 : 0.15))
	{
		if (p->quirk == EGEN_BUS) say(p, REPLIK_BUTTONS, 0);
		for (f = 0; f < V_FLOORS; f++) if (AHEAD(f)) carCallsAdd(e, f);
		S.stats.kidPresses++;
		pev(p, "Trycker p\214 ALLA knappar! Hihi!");
		logg(LOGG_BUTTON, e->id, p->id, "{0} trycker p\214 alla knappar i {1}", pnamn(p), e->name);
		fx(shaftCX(e->id), K_FLOOR_Y(e->pos) - K_CAR_H - 24, "PIP PIP PIP!", 0xffe14d, 1.4, 16);
		for (i = 0; i < e->npass; i++) { Person *q = e->passengers[i]; if (q != p && !q->child && q->mood < 1) q->mood = 1; }
	}
	else if (s_rng(KN_) < mistakeRate(0.04))
	{
		int near[2], nn = 0;
		if (AHEAD(p->dest + 1) && p->dest + 1 != p->dest) near[nn++] = p->dest + 1;
		if (AHEAD(p->dest - 1) && p->dest - 1 != p->dest) near[nn++] = p->dest - 1;
		if (nn)
		{
			carCallsAdd(e, near[0]);
			S.stats.wrongPress++;
			pev(p, "Kom \214t {0} ocks\214 \320 oj", vaning_et(near[0]));
			logg(LOGG_BUTTON, e->id, p->id, "{0} kom \214t fel knapp i {1} ({2})", pnamn(p), e->name, vaning_et(near[0]));
		}
	}
#undef AHEAD
	antiNuisance(e);
}

/* anropens fördelning: tid till våningen + lite för last och fullt */
static double callCost(Hiss *e, const Anrop *c) { return eta(e, c->f, c->d) + e->npass * 0.3 + (isFull(e) ? 60 : 0); }
static int assignCalls(int reopt)
{
	int changed = 0, i, k;
	for (i = 0; i < nanrop; i++)
	{
		Anrop *c = &anrop[i];
		Hiss *cars[HISSAR], *cur, *best;
		int nc = 0, curIn = 0;
		double bc = 1e300;
		if (!allowed(c->f)) { if (c->car != SAKNAS) { c->car = SAKNAS; changed = 1; } continue; }
		for (k = 0; k < HISSAR; k++)
		{
			Hiss *e = &S.elevators[k];
			if (e->group == c->g && operational(e) && !e->indep && har(e->serves, c->f) && !e->vipLock) cars[nc++] = e;
		}
		cur = c->car != SAKNAS ? &S.elevators[c->car] : 0;
		if (!nc) { if (c->car != SAKNAS) { c->car = SAKNAS; changed = 1; } continue; }
		for (k = 0; k < nc; k++) if (cars[k] == cur) curIn = 1;
		if (cur && curIn && !reopt) continue;
		best = cars[0];
		for (k = 0; k < nc; k++) { double x = callCost(cars[k], c); if (x < bc) { bc = x; best = cars[k]; } }
		if (cur && curIn)
		{
			double cc = callCost(cur, c);
			if (!(bc < cc * 0.6 && cc - bc > 6)) continue;
			logg(LOGG_REOPT, best->id, -1, "Anropet {0} p\214 {1} flyttas {2}->{3}", c->d > 0 ? "^" : c->d < 0 ? "v" : "\245", vaning_et(c->f), cur->name, best->name);
		}
		else logg(LOGG_ASSIGN, best->id, -1, "{0} tar anropet {1} p\214 {2} (~{3}s)", best->name, c->d > 0 ? "^" : c->d < 0 ? "v" : "\245", vaning_et(c->f), taltext(jsround(bc)));
		c->car = best->id; best->parkTarget = SAKNAS; changed = 1;
	}
	return changed;
}
void dispatchCalls(int reopt) { if (assignCalls(reopt)) rebuildPicks(); }

/* hissen öppnar på våning f: den besvarar anropet åt sitt håll (eller ett av dem om den är ledig) */
void answerCalls(Hiss *e, int f)
{
	int fs[2], nf = 1, d = e->dir, i, j;
	fs[0] = f;
	if (e->deck2 && har(e->upper, f + 1)) fs[nf++] = f + 1;
#define LIT(dd) (hitta(e->group, fs[0], dd) >= 0 || (nf > 1 && hitta(e->group, fs[1], dd) >= 0))
	if (d == 0) d = LIT(1) ? 1 : LIT(-1) ? -1 : 0;
	if (!d || !LIT(d)) return;
#undef LIT
	for (j = 0; j < nf; j++) { i = hitta(e->group, fs[j], d); if (i >= 0) ta_bort(i); }
	e->dir = d;
	rebuildPicks();
}

/* rebuildPicks: hämtningarna ur anropen (hissen vet bara om anropen, inte hur många som väntar) */
void callPicks(void (*lagg)(Hiss *e, int f, int d))
{
	int i;
	for (i = 0; i < nanrop; i++)
		if (anrop[i].car != SAKNAS)
		{
			Hiss *e = &S.elevators[anrop[i].car];
			if (e->deck2 && e->deckFull[deckOf(e, anrop[i].f)]) continue;
			lagg(e, posOf(e, anrop[i].f), anrop[i].d);
		}
}
/* releaseCalls: anropen hissen hade tagit går tillbaka till gruppen */
int releaseCarCalls(Hiss *e)
{
	int i, n = 0;
	for (i = 0; i < nanrop; i++) if (anrop[i].car == e->id) { anrop[i].car = SAKNAS; n++; }
	return n;
}
/* Hiss-O-Matic kraschar: ingen korg har något anrop längre */
void callsDrop(void) { int i; for (i = 0; i < nanrop; i++) anrop[i].car = SAKNAS; }
/* anropet nummer i (för bilden och proven): 0 om det inte finns */
int knappar_anrop(int i, int *g, int *f, int *d, int *car)
{
	if (i < 0 || i >= nanrop) return 0;
	*g = anrop[i].g; *f = anrop[i].f; *d = anrop[i].d; *car = anrop[i].car;
	return 1;
}
