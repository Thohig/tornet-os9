/*
 * Driftchefen (chief.js) en lugn dag: väcker personalen på rast när ett larm går, startar extrafläkten när en
 * motor går varm och beställer service för en sliten hiss när det är lugnt. Besluten skrivs till loggen i
 * steg 5; incidenternas beslut kommer i steg 4.
 */
#include "karna.h"
#include "drift.h"

#define SVC_WEAR 0.62
#define SVC_MAX 2
#define WARM_AT 0.8

static struct { int alarmed, svcN; double svcT; } C;

int crewAlarm(void);
void startFan(Hiss *e);
void orderService(Hiss *e);

void chiefReset(void) { C.alarmed = 0; C.svcN = 0; C.svcT = 0; }

static void lookUpOnBreak(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->crewId >= 0 && p->state == P_OFFICE && p->onBreak) p->timer = 0;
	}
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
	if (C.svcN >= SVC_MAX || !calm(hour()) || !S.power) return;   /* (brand, storm: STEG 4) */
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

void chiefTick(double dt)
{
	int a = crewAlarm();
	if (a && !C.alarmed) lookUpOnBreak();
	C.alarmed = a;
	if (!S.chiefOn) return;
	heatTick();
	serviceTick_(dt);
	/* (byta till Rusning: chiefStrat är av en lugn dag; flyttens vägval i blåst: STEG 4) */
}
