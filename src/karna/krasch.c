/*
 * Hiss-O-Matic 3000 kraschar (crash.js): styrsystemet ligger nere och hissarna går i nödläge – de pendlar och
 * stannar på varje våning, och man kliver på den första som öppnar åt rätt håll. Driftchefen väljer att vänta ut
 * supporten (nod) eller starta om (boot: alla hissar står still en stund, och omstarten lyckas inte alltid).
 */
#include <math.h>
#include <string.h>

#include "karna.h"

static Strom *KR_;                        /* stream('krasch') */
void krasch_init(void) { if (!KR_) KR_ = strom("krasch"); }

#define BOOT_S 22.0
#define BOOT_OK 0.65
static const double SUPPORT_DT[4] = { 4, 16, 30, 30 };   /* (supportsamtalets repliker, bara loggen) */

int crashPossible(void) { return !S.crash.finns && S.power && !S.fire.finns; }
int crashed(void) { return S.crash.finns; }
int crashRun(Hiss *e) { return S.crash.finns && S.crash.ph == KR_NOD && e->mode == M_NORMAL && !e->indep && !e->vipLock && !e->hijack && !outReason(e); }
static int stopOk(Hiss *e, int g) { return g >= 0 && g < V_FLOORS && ((e->stops >> g) & 1) && allowedPos(e, g); }
static int more(Hiss *e, int f, int dd)
{
	int g;
	for (g = 0; g < V_FLOORS; g++) if ((g - f) * dd > 0 && stopOk(e, g)) return 1;
	return 0;
}
/* nödlägets riktning från våningen f: samma håll som förut, och vänd vid schaktets ände */
int sweepDir(Hiss *e, int f)
{
	int d = e->dir ? e->dir : (f > (e->minF + e->maxF) / 2.0 ? -1 : 1);
	return more(e, f, d) ? d : more(e, f, -d) ? -d : 0;
}
int sweepStop(Hiss *e, int g) { return stopOk(e, g) && !(g == e->floor && fabs(g - e->pos) < 0.001); }
void crashStop(void) { if (S.crash.finns) S.crash.stops++; }

static void dropAll(void)
{
	int i;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) S.people[i]->assigned = SAKNAS;
	for (i = 0; i < HISSAR; i++) S.elevators[i].parkTarget = SAKNAS;
	callsDrop();
	rebuildPicks();
}

int startCrash(void)
{
	if (!crashPossible()) return 0;
	memset(&S.crash, 0, sizeof(S.crash));
	S.crash.finns = 1; S.crash.t0 = S.t; S.crash.ph = KR_NOD; S.crash.mode = KR_INGEN;
	S.crash.until = S.t + s_rand(KR_, 110, 160); S.crash.nextLine = S.t + SUPPORT_DT[0];
	dropAll();
	logg(LOGG_ALERT, -1, -1, "Hiss-O-Matic 3000 har kraschat! Hissarna g\214r i n\232dl\212ge och stannar p\214 varje v\214ning");
	fx(380, 0, "FATAL ERROR", 0x3f7cff, 2, 0);
	incidentStarted(-1);
	return 1;
}

static void boot(void)
{
	int k;
	S.crash.ph = KR_BOOT; S.crash.bootEnd = S.t + BOOT_S; S.crash.boots++;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_NORMAL) S.elevators[k].restartAt = S.crash.bootEnd + k * 0.7;
	logg(LOGG_ALERT, -1, -1, "Hiss-O-Matic startas om \320 alla hissar st\214r still i {0} s", taltext(jsround(BOOT_S)));
}
int setCrashMode(int mode)
{
	if (!S.crash.finns || S.crash.ph != KR_NOD) return 0;
	S.crash.mode = mode;
	if (mode == KR_BOOTMODE) boot();
	else logg(LOGG_ALERT, -1, -1, "Hissarna g\214r i n\232dl\212ge tills supporten har hittat felet");
	return 1;
}

static void finish(void)
{
	int k;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_NORMAL) S.elevators[k].restartAt = S.t + 0.5 + k * 0.5;
	S.crash.finns = 0;
	rebuildPicks();
	logg(LOGG_ALERT, -1, -1, "Hiss-O-Matic 3000 \212r ig\214ng igen \320 hissarna styrs som vanligt");
	incidentOverT(INC_CRASH, Tx("Hiss-O-Matic \212r ig\214ng igen"), Tx("Styrsystemet l\214g nere i {0} s. {1} Hissarna stannade {2} g\214nger i n\232dl\212ge.", taltext(jsround(S.t - S.crash.t0)),
		S.crash.boots && !S.crash.failed ? "En omstart l\232ste det."
		: S.crash.failed ? T_in(Tx("Omstarten misslyckades {0} innan systemet kom upp.", S.crash.failed == 1 ? "en g\214ng" : T_in(Tx("{0} g\214nger", taltext(S.crash.failed)))))
		: "Hissarna gick i n\232dl\212ge tills supporten hade hittat felet.", taltext(S.crash.stops)), -1, -1);
}

void crashTick(double dt)
{
	(void)dt;
	if (!S.crash.finns) return;
	if (S.crash.line < 4 && S.t >= S.crash.nextLine)
	{
		static const char *const SUPPORT[4] = { "Driftcentralen ringer Hiss-O-Matics support: \042Ni st\214r i k\232. Ni \212r nummer fjorton.\042",
			"Supporten: \042Har ni testat att starta om?\042", "Supporten: \042Vi ser felet i loggen. Det \212r en minnesl\212cka i hallanropen.\042",
			"Supporten: \042Vi skickar en r\212ttning p\214 diskett med bud.\042" };
		logg(LOGG_CHIEF, -1, -1, SUPPORT[S.crash.line]);
		S.crash.line++;
		if (S.crash.line < 4) S.crash.nextLine = S.t + SUPPORT_DT[S.crash.line];
	}
	if (!S.power) return;
	if (S.crash.ph == KR_BOOT && S.t >= S.crash.bootEnd)
	{
		int k;
		double u;
		/* den andra omstarten lyckas alltid (rng dras ändå först) */
		if (s_rng(KR_) < BOOT_OK || S.crash.boots >= 2) { finish(); return; }
		S.crash.ph = KR_NOD; S.crash.failed++; S.crash.mode = KR_INGEN;
		fx(380, 0, "BL\205 SK\200RM", 0x3f7cff, 2, 0);
		u = S.t + s_rand(KR_, 40, 70);
		if (u > S.crash.until) S.crash.until = u;
		for (k = 0; k < HISSAR; k++) S.elevators[k].restartAt = 0;
		dropAll();
		logg(LOGG_ALERT, -1, -1, "BL\201 SK\200RM! Omstarten misslyckades \320 hissarna g\214r i n\232dl\212ge igen");
		return;
	}
	if (S.crash.ph == KR_NOD && S.t >= S.crash.until) finish();
}
void crashReset(void) { S.crash.finns = 0; }

/* driftchefen: i rusningen chansar chefen på en omstart, annars nödläge tills supporten hittat felet */
#define CRASH_BUSY 12
void crashChiefTick(int on)
{
	int waiting = 0, i;
	if (!S.crash.finns) { beslut_slut("crash"); }
	if (!on || !chef_fri("crash") || !S.crash.finns || S.crash.ph != KR_NOD || S.t - S.crash.t0 < 3) return;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) waiting++;
	if (!har_beslut("crash"))
	{
		if (waiting >= CRASH_BUSY && setCrashMode(KR_BOOTMODE))
		{
			beslut("crash", INC_CRASH, -1, Tx("Hiss-O-Matic startas om"), Tx("{0} v\212ntar p\214 hiss \320 n\232dl\212get \212r f\232r l\214ngsamt, vi chansar p\214 en omstart", taltext(waiting)), Tx("Har vi testat att starta om? Nu g\232r vi det."));
		}
		else if (setCrashMode(KR_NODMODE))
		{
			beslut("crash", INC_CRASH, -1, Tx("Hissarna g\214r i n\232dl\212ge tills supporten hittat felet"), Tx("det \212r lugnt i huset \320 en omstart stoppar alla hissar en stund och lyckas inte alltid"), Tx("L\214t dem g\214 i n\232dl\212ge."));
		}
		return;
	}
	if (S.crash.failed && S.crash.mode == KR_INGEN && setCrashMode(KR_NODMODE))
		beslut("crash", INC_CRASH, -1, Tx("N\232dl\212ge tills supporten hittat felet"), Tx("omstarten gav bl\214 sk\212rm \320 vi provar inte igen"), Tx("Bl\214 sk\212rm\311 N\232dl\212ge, d\214."));
}
