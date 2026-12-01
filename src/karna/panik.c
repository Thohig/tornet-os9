/*
 * Panik i en fullsatt hiss som tvärstannar (panic.js): korgen stannar mellan två våningar (trapNext i drift.c),
 * den som står ut minst med trängsel får panik, ringer larmet och trycker på alla knappar. Driftchefen pratar med
 * dem i nödtelefonen (talk) eller låter teknikern veva ner korgen (crank). Lagas hissen med dem i stannar den
 * sedan på alla våningar som trycktes.
 */
#include <string.h>

#include "karna.h"
#include "drift.h"

static Strom *PN_;                        /* stream('panik') */
void panik_init(void) { if (!PN_) PN_ = strom("panik"); }

#define PANIC_MIN 3
#define CALM 0.03
#define GROW 0.012

static int candidate(Hiss *e)
{
	return e->mode == M_NORMAL && !e->facade && !e->trapNext && e->state == H_MOVING && e->npass >= PANIC_MIN && !e->indep && !e->vipLock;
}
int panicPossible(void)
{
	int k;
	if (S.panic.finns || !S.power || S.fire.finns) return 0;
	for (k = 0; k < HISSAR; k++) if (candidate(&S.elevators[k])) return 1;
	return 0;
}
static int trapped(Hiss *e) { return e->mode == M_BROKEN && e->hasFault && e->fault.trapped && e->npass > 0; }

/* slumpen: den fullaste korgen på väg tvärstannar snart */
int startPanic(void)
{
	Hiss *e = 0;
	int k;
	if (!panicPossible()) return 0;
	for (k = 0; k < HISSAR; k++) { Hiss *c = &S.elevators[k]; if (candidate(c) && (!e || c->npass > e->npass)) e = c; }
	e->trapNext = 1;
	memset(&S.panic, 0, sizeof(S.panic));
	S.panic.finns = 1; S.panic.t0 = S.t; S.panic.car = e->id; S.panic.ph = PN_WAIT; S.panic.who = -1; S.panic.mode = PN_INGEN; S.panic.level = 0.5;
	return 1;
}
int setPanicMode(int mode)
{
	if (!S.panic.finns || S.panic.ph != PN_ON) return 0;
	S.panic.mode = mode;
	return 1;
}
static const char *const SHOUTS[5] = { "Sl\212pp ut mig!", "Jag f\214r ingen luft!", "V\212ggarna kommer n\212rmare!", "Hall\214?! HALL\201!", "Varf\232r h\212nder inget?!" };
static const char *const CALMED[3] = { "Okej\311 jag andas.", "Tack. Det k\212nns lite b\212ttre.", "S\212g att det snart \212r klart." };
static void shout(Person *p, int n) { const char *t = (n == 5 ? SHOUTS : CALMED)[s_pick(PN_, n)]; speak(p, t); p->sayUntil = S.t + 4; }

static Person *techOf(Hiss *e)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role == ROLL_HISSTEKNIKER && !p->dead && !p->offDuty && p->job == e->id
			&& !(p->state == P_RIDE && p->car && (p->car->mode == M_SNAPPED || (p->car->mode == M_BROKEN && p->car->hasFault && p->car->fault.trapped)))) return p;
	}
	return 0;
}

static void finish(void) { S.panic.finns = 0; incidentOver(INC_PANIC); }

static void begin(Hiss *e)
{
	Person *who = 0;
	int i;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		if (p->dog || p->medic) continue;
		if (!who || p->space < who->space || (p->space == who->space && p->id < who->id)) who = p;
	}
	if (!who) { S.panic.finns = 0; return; }
	S.panic.ph = PN_ON; S.panic.who = who->id; S.panic.n = e->npass; S.panic.nextAlarm = S.t + 1.5; S.panic.level = 0.55;
	speak(who, "Sl\212pp ut mig! SL\200PP UT MIG!"); who->sayUntil = S.t + 4;
	incidentStarted();
}

static void out(Hiss *e, Person *who)
{
	int i;
	if (who && who->car == e && e->mode == M_NORMAL)
	{
		for (i = 0; i < S.panic.npressed; i++) if ((e->stops >> S.panic.pressed[i]) & 1) carCallsAdd(e, S.panic.pressed[i]);
		S.panic.ph = PN_RIDE;
		return;
	}
	finish();
}

void panicTick(double dt)
{
	Hiss *e;
	Person *who;
	int i;
	if (!S.panic.finns) return;
	e = &S.elevators[S.panic.car];
	if (S.panic.ph == PN_WAIT)
	{
		if (trapped(e)) begin(e);
		else if (S.t - S.panic.t0 > 60 || (!e->trapNext && e->mode == M_NORMAL)) { e->trapNext = 0; S.panic.finns = 0; }
		return;
	}
	who = personById(S.panic.who);
	if (S.panic.ph == PN_ON)
	{
		double lv;
		if (!trapped(e) || !who || who->car != e) { out(e, who); return; }
		S.panic.onT += dt;
		lv = S.panic.level + (S.panic.mode == PN_TALK ? -CALM : GROW) * dt;
		S.panic.level = lv < 0 ? 0 : lv > 1 ? 1 : lv;
		for (i = 0; i < e->npass; i++) { int m = S.panic.level > 0.6 ? 2 : 1; if (e->passengers[i]->mood < m) e->passengers[i]->mood = m; }
		if (S.t >= S.panic.nextAlarm && S.panic.level > 0.15)
		{
			int fr[V_FLOORS], nf = 0, f, j, has;
			S.panic.alarms++;
			S.panic.nextAlarm = S.t + s_rand(PN_, 5, 9) / (0.5 + S.panic.level);
			for (f = 0; f < V_FLOORS; f++)
			{
				if (!((e->stops >> f) & 1) || !allowedPos(e, f)) continue;
				for (j = 0, has = 0; j < S.panic.npressed; j++) if (S.panic.pressed[j] == f) has = 1;
				if (!has) fr[nf++] = f;
			}
			if (nf) S.panic.pressed[S.panic.npressed++] = fr[s_pick(PN_, nf)];
			shout(who, 5);
		}
		if (S.panic.mode == PN_TALK && S.panic.level <= 0.15 && S.panic.level + CALM * dt > 0.15) shout(who, 3);
		if (S.panic.mode == PN_CRANK) { Person *t = techOf(e); if (t) crankDown(t, 0); }
		return;
	}
	if (e->mode != M_NORMAL || !who || who->car != e) finish();
}
void panicReset(void) { S.panic.finns = 0; }

/* driftchefen: veva ner direkt när korgen är full, annars prata i nödtelefonen (och veva om det blir värre) */
#define PANIC_MANY 6
void panicChiefTick(int on)
{
	Hiss *e;
	if (!S.panic.finns || S.panic.ph != PN_ON) { beslut_slut("panic"); }
	if (!on || !chef_fri("panic") || !S.panic.finns || S.panic.ph != PN_ON || S.t - S.panic.t0 < 2) return;
	e = &S.elevators[S.panic.car];
	if (!har_beslut("panic"))
	{
		if (e->npass >= PANIC_MANY && setPanicMode(PN_CRANK))
		{
			beslut("panic", INC_PANIC, e->id, Tx("Teknikern vevar ner korgen direkt"), Tx("{0} sitter fast i {1} och en har panik \320 lagningen f\214r v\212nta tills de \212r ute", taltext(e->npass), e->name), Tx("Veva ner dem \320 nu!"));
		}
		else if (setPanicMode(PN_TALK))
		{
			beslut("panic", INC_PANIC, e->id, Tx("Vi pratar med dem i n\232dtelefonen"), Tx("{0} i {1} \320 en lugn r\232st hj\212lper mest tills teknikern har lagat hissen", taltext(e->npass), e->name), Tx("Hall\214 d\212r inne \320 andas lugnt, hj\212lpen \212r p\214 v\212g."));
		}
		return;
	}
	if (S.panic.mode == PN_TALK && S.panic.level > 0.85 && setPanicMode(PN_CRANK))
		beslut("panic", INC_PANIC, e->id, Tx("Nu vevar teknikern ner korgen"), Tx("paniken sprider sig i korgen \320 de m\214ste ut"), Tx("Det g\214r inte \320 veva ner dem!"));
}
