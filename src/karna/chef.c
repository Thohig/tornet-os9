/*
 * Driftchefen (chief.js) en lugn dag: väcker personalen på rast när ett larm går, startar extrafläkten när en
 * motor går varm och beställer service för en sliten hiss när det är lugnt. Besluten skrivs till loggen i
 * steg 5; incidenternas beslut kommer i steg 4.
 */
#include "karna.h"
#include <string.h>

#include "drift.h"

#define SVC_WEAR 0.62
#define SVC_MAX 2
#define WARM_AT 0.8

static struct { int alarmed, svcN; double svcT, stormT, fireT0, rushT; char decStorm, decFire, decPower, stratByChief; } C;

int crewAlarm(void);
void startFan(Hiss *e);
void orderService(Hiss *e);

void chiefReset(void) { memset(&C, 0, sizeof(C)); C.stormT = -99; C.fireT0 = UNDEF; }

static void lookUpOnBreak(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->crewId >= 0 && p->state == P_OFFICE && p->onBreak) p->timer = 0;
	}
}

/* stormen: full fart tills det blåser upp, svajläge när linorna börjar slå, normal drift när det mojnar */
#define SWAY_AT 0.5
#define CALM_AT 0.38
static void stormChief(void)
{
	double w, u;
	if (!S.storm.finns) return;
	w = windAt(); u = (S.t - S.storm.t0) / S.storm.len;
	if (S.storm.mode == SM_NONE && w > SWAY_AT && u < 0.75 && S.t - C.stormT > 6) { C.stormT = S.t; setStormMode(SM_SWAY); C.decStorm = 1; }
	else if (S.storm.mode == SM_SWAY && w < CALM_AT && u > 0.5 && S.t - C.stormT > 6) { C.stormT = S.t; setStormMode(SM_NONE); C.decStorm = 1; }
	else if (!C.decStorm) C.decStorm = 1;
}

/* brand: larmet återkallar hissarna; ligger branden högt kör hissarna under brandzonen folk ut */
static void fireTick_(void)
{
	if (!S.fire.finns || C.decFire) return;
	if (!DEF(C.fireT0)) C.fireT0 = S.t;
	if (S.t - C.fireT0 < 3) return;
	if (S.fire.floor - 2 - V_LOBBY >= 3 && S.fire.mode != FM_ZONE) setFireMode(FM_ZONE);
	C.decFire = 1;
}

/* strömavbrott: reservkraften och auto-räddningen (ambulansen först, sedan fullaste hissen) */
static void powerTick(void)
{
	int trapped = 0, k;
	if (!S.outage.finns) return;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_NORMAL || S.elevators[k].mode == M_RECALL) trapped += S.elevators[k].npass;
	if (!DEF(S.outage.genAt) && S.t - S.outage.t0 > 3)
	{
		if (trapped) { startGenerator(); C.decPower = 1; }
		else if (!C.decPower) C.decPower = 1;
	}
	if (S.outage.gen && !S.outage.autoR) { toggleAutoRescue(1); C.decPower = 1; }
}

static void heatTick(void)
{
	double h = hour();
	int rush = (h >= 7 && h < 10.3) || (h >= 15.8 && h < 18.6), k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->fan || e->mode == M_DEAD) continue;
		if (e->hot) startFan(e);
		else if (rush && e->heat >= WARM_AT + 0.12 && e->mode == M_NORMAL) startFan(e);
	}
}

static int calm(double h) { return (h >= 10.3 && h < 11.2) || (h >= 13.6 && h < 15.6) || (h >= 19.5 && h < 21.5); }

static void serviceTick_(double dt)
{
	int k;
	Hiss *best = 0;
	C.svcT -= dt;
	if (C.svcT > 0) return;
	C.svcT = 5;
	if (C.svcN >= SVC_MAX || !calm(hour()) || S.fire.finns || !S.power || S.storm.finns) return;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].serviceAsap) return;
	for (k = 0; k < HISSAR; k++)   /* (sort på slitage, högst först: den första med högst) */
	{
		Hiss *x = &S.elevators[k];
		if (x->mode == M_NORMAL && !x->hold && !x->indep && !x->serviceAsap && x->wear >= SVC_WEAR && (!best || x->wear > best->wear)) best = x;
	}
	if (!best) return;
	C.svcN++;
	orderService(best);
}

/* Rusningsläge: Smart → Rusning när kön växer i en rusning, tillbaka när den är över */
#define RUSH_WAIT 22
#define RUSH_HOLD 12
static void strategyTick(double dt)
{
	double h = hour();
	int rush = (h >= 7 && h < 10.3) || (h >= 15.8 && h < 18.6);
	if (!S.chiefStrat) return;
	if (S.strategy == STRAT_SMART && rush)
	{
		int i, n = 0;
		double sum = 0, avg;
		for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) { n++; sum += S.t - S.people[i]->waitStart; }
		avg = n >= 6 ? sum / n : 0;
		C.rushT = avg > RUSH_WAIT ? C.rushT + dt : 0;
		if (C.rushT > RUSH_HOLD) { C.rushT = 0; C.stratByChief = 1; changeStrategy(STRAT_PEAK); }
	}
	else if (S.strategy == STRAT_PEAK && C.stratByChief && !rush) { C.stratByChief = 0; changeStrategy(STRAT_SMART); }
}

void chiefTick(double dt)
{
	int a = crewAlarm();
	if (a && !C.alarmed) lookUpOnBreak();
	C.alarmed = a;
	/* när incidenten är över gäller inte chefens beslut längre */
	if (!S.storm.finns) C.decStorm = 0;
	if (!S.fire.finns) { C.decFire = 0; C.fireT0 = UNDEF; }
	if (!S.outage.finns) C.decPower = 0;
	panoChiefDone();
	/* kuppen: polisens insatsledare bestämmer (standardvalen: vänta och gå in via garaget) och chefen sitter bunden;
	 * på rast tar chefen inga beslut – registrets beslut rensas ändå när incidenten är över */
	if (heistTied() || !S.chiefOn) { gondolaChiefTick(0); dogChiefTick(0); leakChiefTick(0); crashChiefTick(0); tunnelChiefTick(0); panicChiefTick(0); partyChiefTick(0); rulltrappaChiefTick(0); return; }
	stormChief();
	fireTick_();
	powerTick();
	heatTick();
	serviceTick_(dt);
	strategyTick(dt);
	moveWindChief();
	panoChiefTick();   /* (registrets chief.tick i registrets ordning) */
	gondolaChiefTick(1);
	dogChiefTick(1);
	leakChiefTick(1);
	crashChiefTick(1);
	tunnelChiefTick(1);
	panicChiefTick(1);
	partyChiefTick(1);
	rulltrappaChiefTick(1);
}
