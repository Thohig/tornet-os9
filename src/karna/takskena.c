/*
 * Takskenan (hoist.js): fönsterputsarens gondol, som åker ner längs det smala tornet och putsar en våning i
 * taget. Hissbalken som hissar flyttlass ner till terrassen kommer med flyttdagen (besok.c).
 */
#include <math.h>

#include "karna.h"

#define CLEAN_H0 8.0
#define CLEAN_H1 16.0
#define CLEAN_UP 17.5
#define CLEAN_V 70.0

static double stops[V_FLOORS + 1];
static int nstops;
static struct { double y; int scrub, crew, parked, waiting, recall; } C;
static int balkFas;                 /* hissbalken: 0 = idle (besok.c sätter den) */

int moveNeedsRail(void);            /* besok.c: ett lass står vid lastluckan eller i balken */
void balkTick(double dt, int work, int parked);
void liftTick(void);

#define PARK_Y (K_FLOOR_Y(V_TOP) + 34)

void takskena_init(void)
{
	int f;
	nstops = 0;
	stops[nstops++] = PARK_Y;
	for (f = V_TOP - 1; f >= V_SEAM_F; f--) stops[nstops++] = K_FLOOR_Y(f) - 18;
}

static double lerp(double a, double b, double k) { return a + (b - a) * k; }
static double smooth(double k) { return k * k * (3 - 2 * k); }

/* var gondolen ska vara klockan h, och om putsaren skrubbar där */
static double cleanerPlan(double h, int *scrub)
{
	int n = nstops - 1, i;
	double park = stops[0], seg, k;
	*scrub = 0;
	if (h < CLEAN_H0 || h >= CLEAN_UP || !HAS_TOWER) return park;
	if (h >= CLEAN_H1) return lerp(stops[n], park, smooth((h - CLEAN_H1) / (CLEAN_UP - CLEAN_H1)));
	seg = ((h - CLEAN_H0) / (CLEAN_H1 - CLEAN_H0)) * n;
	i = (int)floor(seg);
	if (i > n - 1) i = n - 1;
	k = seg - i;
	if (k < 0.25) return lerp(stops[i], stops[i + 1], smooth(k / 0.25));
	*scrub = 1;
	return stops[i + 1];
}

void hoistReset(void)
{
	C.y = PARK_Y; C.scrub = 0; C.crew = 0; C.parked = 1; C.waiting = 0; C.recall = 0;
	balkFas = 0;
}

int cleanerParked(void) { return C.parked; }
void cleanerRecall(void) { C.recall = 1; }
int gondolaBusy(void) { return balkFas != 0 || moveNeedsRail(); }
void satt_balkfas(int fas) { balkFas = fas; }

static double approach(double y, double target, double v)
{
	return fabs(target - y) <= v ? target : y + sgn(target - y) * v;
}

void hoistTick(double dt)
{
	int work, needRail, aboard = 0, scrub, i;
	double plan, target;
	if (!HAS_TOWER) return;
	work = moveNeedsRail();
	needRail = work || balkFas != 0;
	plan = cleanerPlan(hour(), &scrub);
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role == ROLL_FONSTERPUTSARE && !p->dead && p->state == P_OFFICE && p->spot && p->spot->post == POST_GONDOLA) { aboard = 1; break; }
	}
	if (!aboard) C.recall = 0;
	target = needRail || !aboard || C.recall ? PARK_Y : plan;
	if (S.power) C.y = approach(C.y, target, CLEAN_V * dt);   /* (vinschen som kärvat: STEG 4) */
	C.crew = aboard;
	C.parked = fabs(C.y - PARK_Y) < 1e-6;
	C.scrub = aboard && !C.recall && scrub && !needRail && fabs(C.y - plan) < 1;
	if (needRail && aboard && !C.waiting) C.waiting = 1;
	if (!needRail && C.waiting) C.waiting = 0;
	balkTick(dt, work, C.parked);
	liftTick();
}
