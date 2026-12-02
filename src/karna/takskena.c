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
void hissbalk_reset(void);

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
	hissbalk_reset();
}

int cleanerParked(void) { return C.parked; }
double *cleanerYp(void) { return &C.y; }
void cleanerNoScrub(void) { C.scrub = 0; }
void cleanerRecall(void) { C.recall = 1; }
int gondolaBusy(void) { return balkFas != 0 || moveNeedsRail(); }
void satt_balkfas(int fas) { balkFas = fas; }
int hoistHalt(void);
int hoistWorking(void) { return balkFas != 0 && !hoistHalt(); }   /* (husmusikens tubatema) */
/* varför balken står still just nu (hoistHalt): 0 = den kan köra, 1 = strömavbrott, 2 = brand, 3 = blåst */
#define WIND_STOP_ 0.45
int hoistHalt(void) { return !S.power ? 1 : S.fire.finns ? 2 : windAt() > WIND_STOP_ ? 3 : 0; }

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
	if (S.power && !gondolaStuck()) C.y = approach(C.y, target, CLEAN_V * dt);   /* (vinschen har kärvat: gondol.c) */
	C.crew = aboard;
	C.parked = fabs(C.y - PARK_Y) < 1e-6;
	C.scrub = aboard && !gondolaStuck() && !C.recall && scrub && !needRail && fabs(C.y - plan) < 1;
	if (needRail && aboard && !C.waiting) C.waiting = 1;
	if (!needRail && C.waiting) C.waiting = 0;
	balkTick(dt, work, C.parked);
	liftTick();
}

/* ---------- hissbalken ---------- */
enum { BA_IDLE, BA_RIG, BA_FETCH, BA_HOOK, BA_LOWER, BA_UNRIG };
#define RIG_T 4.0
#define HOOK_T 3.0
#define LOAD_TT 4.0
#define UNLOAD_T 3.0
#define HOOK_V 90.0
#define HOIST_V 38.0

int moveItemAt(int st);
int moveFloor(void);
void moveSetSt(int i, int st);
void moveHoisted(int i);
int moveStHatch(void);
int moveStHoist(void);
int moveStTerrace(void);
int moveStLift(void);
int moveOn(void);
double moveItemKg(int i);

static struct { double y, t; int item; } B = { 0, 0, -1 };
static int liftLage, liftItem = -1;
static double liftT;
enum { LI_INGEN, LI_CLOSEE, LI_UP, LI_OPENT, LI_LOAD, LI_CLOSET, LI_DOWN, LI_OPENE, LI_UNLOAD, LI_ABORT };
#define WIND_STOP 0.45

int liftLoadItem(void) { return liftItem; }
double liftLoadKg(void) { return liftItem >= 0 ? moveItemKg(liftItem) : 0; }
const char *moveItemNamn(int i);
int moveItemAt(int st);
int moveStHatch(void);
/* hissbalken för regissören: 1 = ett lass sänks eller hakas på (lower/hook), med namnet (0 = okänt);
 * y = balken, *aktiv = den jobbar (phase !== 'idle') */
int balk_regi(double *y, int *aktiv, const char **namn)
{
	int it = B.item >= 0 ? B.item : moveItemAt(moveStHatch());
	*y = B.y - 10; *aktiv = balkFas != BA_IDLE; *namn = it >= 0 ? moveItemNamn(it) : 0;
	return balkFas == BA_LOWER || balkFas == BA_HOOK;
}

void hissbalk_reset(void) { B.y = PARK_Y; B.t = 0; B.item = -1; liftLage = LI_INGEN; liftItem = -1; liftT = 0; }

void balkTick(double dt, int work, int parked)
{
	if (balkFas == BA_IDLE)
	{
		if (work && parked) { balkFas = BA_RIG; B.t = 0; }
		return;
	}
	if (!S.power || S.fire.finns || windAt() > WIND_STOP) return;   /* (står still – lasten hänger kvar där den är) */
	if (balkFas == BA_RIG) { B.t += dt; if (B.t >= RIG_T) balkFas = BA_FETCH; return; }
	if (balkFas == BA_FETCH)
	{
		double y;
		if (moveItemAt(moveStHatch()) < 0) { balkFas = BA_UNRIG; B.t = 0; return; }
		y = K_FLOOR_Y(moveFloor()) - 22;
		B.y = approach(B.y, y, HOOK_V * dt);
		if (B.y == y) { balkFas = BA_HOOK; B.t = 0; }
		return;
	}
	if (balkFas == BA_HOOK)
	{
		int next;
		B.t += dt;
		if (B.t < HOOK_T) return;
		next = moveItemAt(moveStHatch());
		if (next < 0) { balkFas = BA_FETCH; return; }
		moveSetSt(next, moveStHoist()); B.item = next; balkFas = BA_LOWER;
		fx(966 + 16, B.y - 20,   /* (TOWER_X1[TOP] i config.js) */ "H\201LL I!", 0xffd23f, 1.4, 0);
		return;
	}
	if (balkFas == BA_LOWER)
	{
		double ty = K_FLOOR_Y(V_SEAM_F);
		B.y = approach(B.y, ty, HOIST_V * dt);
		if (B.y == ty) { moveSetSt(B.item, moveStTerrace()); B.item = -1; balkFas = BA_FETCH; }
		return;
	}
	if (balkFas == BA_UNRIG)
	{
		B.y = approach(B.y, PARK_Y, HOOK_V * dt);
		if (B.y != PARK_Y) return;
		B.t += dt;
		if (B.t >= RIG_T) balkFas = BA_IDLE;
	}
}

/* ---------- panoramahissen i lastläge ---------- */
static Hiss *liftCar(void)
{
	int k;
	for (k = 0; k < HISSAR; k++) if (hissdata[k].terraceF >= 0) return &S.elevators[k];
	return 0;
}

void liftTick(void)
{
	Hiss *P = liftCar();
	int waiting;
	if (!P) return;
	waiting = moveItemAt(moveStTerrace()) >= 0;
	if (P->mode == M_LIFT)
	{
		/* brand: lasset får vänta på terrassen, hissen går tillbaka till brandläget (dörrarna stängs först) */
		if (S.fire.finns && liftLage != LI_ABORT)
		{
			if (liftItem >= 0) moveSetSt(liftItem, moveStTerrace());
			liftItem = -1; liftLage = LI_ABORT;
		}
		return;
	}
	P->liftWant = waiting && P->mode == M_NORMAL && !S.fire.finns;
	if (!P->liftWant || P->npass || P->reserved || P->state == H_MOVING) return;
	if (P->state == H_DOORS && P->doorPhase != D_OPEN && P->doorPhase != D_CLOSING) return;
	setMode(P, M_LIFT);
	P->liftWant = 0; P->parkTarget = SAKNAS; P->sleep = 0; P->target = SAKNAS;
	liftLage = P->door > 0 ? LI_CLOSEE : LI_UP; liftT = 0;
}

static int oppna(Hiss *e, double dt)
{
	e->state = H_DOORS; e->doorPhase = D_OPENING;
	e->door = e->door + dt / K_DOOR_T < 1 ? e->door + dt / K_DOOR_T : 1;
	if (e->door >= 1) e->doorPhase = D_OPEN;
	return e->door >= 1;
}
static int stang(Hiss *e, double dt)
{
	e->state = H_DOORS; e->doorPhase = D_CLOSING;
	e->door = e->door - dt / K_DOOR_T > 0 ? e->door - dt / K_DOOR_T : 0;
	return e->door <= 0;
}

void liftStep(Hiss *e, double dt)
{
	switch (liftLage)
	{
	case LI_CLOSEE: if (stang(e, dt)) liftLage = LI_UP; return;
	case LI_ABORT: if (stang(e, dt)) { liftLage = LI_INGEN; restoreElevator(e); } return;
	case LI_UP:
		e->state = H_MOVING; e->target = e->terraceF; e->targetKind = T_INGEN;
		if (moveTo(e, e->terraceF, vmaxOfPublic(e), dt)) { e->floor = e->terraceF; liftLage = LI_OPENT; }
		return;
	case LI_OPENT: if (oppna(e, dt)) { liftLage = LI_LOAD; liftT = 0; } return;
	case LI_LOAD:
	{
		int x;
		liftT += dt;
		if (liftT < LOAD_TT) return;
		x = moveItemAt(moveStTerrace());
		if (x >= 0) { moveSetSt(x, moveStLift()); liftItem = x; liftLage = LI_CLOSET; return; }
		if ((moveItemAt(moveStHoist()) >= 0 || moveItemAt(moveStHatch()) >= 0) && liftT < 40) return;
		liftLage = LI_CLOSET;
		return;
	}
	case LI_CLOSET: if (stang(e, dt)) liftLage = LI_DOWN; return;
	case LI_DOWN:
		e->state = H_MOVING; e->target = V_LOBBY; e->targetKind = T_INGEN;
		if (moveTo(e, V_LOBBY, vmaxOfPublic(e), dt)) { e->floor = V_LOBBY; liftLage = LI_OPENE; liftT = 0; }
		return;
	case LI_OPENE: if (oppna(e, dt)) { liftLage = LI_UNLOAD; liftT = 0; } return;
	case LI_UNLOAD:
		liftT += dt;
		if (liftT < UNLOAD_T) return;
		if (liftItem >= 0) moveHoisted(liftItem);
		liftItem = -1;
		if (moveItemAt(moveStTerrace()) >= 0 || moveItemAt(moveStHoist()) >= 0) { liftLage = LI_CLOSEE; return; }
		liftLage = LI_INGEN;
		restoreElevator(e);
		return;
	}
}

/* för grafiken: gondolen och hissbalken */
void gondol_info(double *y, int *crew, int *scrub) { *y = C.y; *crew = C.crew; *scrub = C.scrub; }
int balk_info(double *y, double *t, int *item) { *y = B.y; *t = B.t; *item = B.item; return balkFas; }
