/*
 * Murphys lag (chaos.js): kaosknappen (en gång per dygn) startar en kedja av allt som kan gå fel, ett steg i
 * taget. Ett steg som inte kan börja väntar en stund och hoppas sedan över. När alla steg är gjorda väntar
 * kedjan på att det lugnar sig och sammanfattar. Egen slumpström "kaos". Stadsturens buss finns inte i
 * C-versionen än, så den hoppas alltid över.
 */
#include <stdio.h>
#include <string.h>

#include "karna.h"
#include "drift.h"
#include "incidenter.h"

static Strom *KA_;                        /* stream('kaos') */
void kaos_init(void) { if (!KA_) KA_ = strom("kaos"); }

enum { K_HEATWAVE, K_MEDICAL, K_TRAIN, K_VIP, K_STORM, K_HEAT, K_FAULT, K_CABLE, K_PANO, K_GONDOLA, K_LEAK, K_CRASH, K_PANIC,
	K_BUS, K_DOG, K_TUNNEL, K_PARTY, K_RULLTRAPPA, K_FIRE, K_HEIST, K_MOVE, K_ANTAL };
static const char *const NAMN[K_ANTAL] = { "v\212rmeb\232lja", "ambulans", "t\214gst\232rning", "VIP", "storm och blixt", "het motor", "hissfel",
	"linbrott", "fast p\214 fasaden", "f\232nsterputsaren fast", "vattenl\212cka", "Hiss-O-Matic kraschar", "panik i hissen", "turistbuss",
	"l\232s hund", "t\214get i tunneln", "firmafest", "rulltrappan stannar", "brand", "kupp", "flytt" };

static struct { int finns, i, ph, ndid, nmissed; double t0, at, waitT, tailT; int did[K_ANTAL], missed[K_ANTAL]; } C;
static long chaosDay;
#define TAIL_MAX 900.0
#define NSTEG 9

static void did(int k) { if (C.ndid < K_ANTAL) C.did[C.ndid++] = k; }
static void missed(int k) { if (C.nmissed < K_ANTAL) C.missed[C.nmissed++] = k; }
static void got(int ok, int k) { if (ok) did(k); else missed(k); }

static int powered(void) { return S.power && !S.outage.finns && (!S.storm.finns || !DEF(S.storm.strikeAt) || DEF(S.storm.struck)); }
static int anyNormal(void) { int k; for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_NORMAL) return 1; return 0; }
static int anyIncident(void)
{
	int k;
	if (S.fire.finns || S.outage.finns || S.storm.finns || S.pano.finns || S.heist.finns || S.gondola.finns || S.dog.finns || S.leak.finns
		|| S.crash.finns || S.tunnel.finns || S.panic.finns || S.party.finns || S.rulltrappa.finns) return 1;
	for (k = 0; k < HISSAR; k++) { Hiss *e = &S.elevators[k]; if (e->hot || e->mode == M_BROKEN || e->mode == M_SNAPPED) return 1; }
	return 0;
}
static int calm(void)
{
	int k;
	if (anyIncident()) return 0;
	for (k = 0; k < HISSAR; k++) { Hiss *e = &S.elevators[k]; if (e->npass && (e->mode == M_SNAPPED || e->mode == M_BROKEN)) return 0; }
	return 1;
}

/* stegen: 0 larmet, 1 start, 2 storm, 3 värme, 4 hissarna, 5 besökarna, 6 brand, 7 kupp, 8 flytt */
static int ready(int i)
{
	switch (i)
	{
	case 2: return !S.storm.finns || !DEF(S.storm.struck);
	case 3: case 4: return powered() && anyNormal();
	case 5: case 6: return !S.fire.finns;
	case 7: return heistPossible();
	case 8: return moveReady();
	}
	return 1;
}
static double waitOf(int i) { static const double W[NSTEG] = { 0, 0, 60, 150, 90, 90, 120, 300, 60 }; return W[i]; }
static void skip(int i)
{
	switch (i)
	{
	case 1: missed(K_HEATWAVE); missed(K_MEDICAL); missed(K_TRAIN); missed(K_VIP); break;
	case 2: missed(K_STORM); break;
	case 3: missed(K_HEAT); break;
	case 4: missed(K_FAULT); missed(K_CABLE); missed(K_PANO); missed(K_GONDOLA); missed(K_LEAK); missed(K_CRASH); missed(K_PANIC); break;
	case 5: missed(K_BUS); missed(K_DOG); missed(K_TUNNEL); missed(K_PARTY); missed(K_RULLTRAPPA); break;
	case 6: missed(K_FIRE); break;
	case 7: missed(K_HEIST); break;
	case 8: missed(K_MOVE); break;
	}
}
static void run(int i)
{
	switch (i)
	{
	case 0:
		logg(LOGG_ALERT, -1, -1, "MURPHYS LAG! Alla larm i huset g\214r p\214 en g\214ng \320 allt som kan g\214 fel kommer att g\214 fel");
		notis(NOTIS_INFO, Tx("Murphys lag!"), Tx("N\214gon har tryckt p\214 den r\232da knappen. Allt som kan g\214 fel g\214r fel \320 det ena efter det andra. Driftchefen f\214r klara det s\214 gott det g\214r."), -1, -1);
		if (S.chiefOn) beslut_info("chaos", -1, -1, Tx("\311vad i hela friden?"), Tx("alla larm i huset g\214r samtidigt"), Tx("\311vad i hela friden?"));
		break;
	case 1: got(setWeather(0), K_HEATWAVE); got(medicalNow(), K_MEDICAL); got(delayTrainPublic(), K_TRAIN); got(vipNow(), K_VIP); break;
	case 2: got(strikeNow(), K_STORM); break;
	case 3: got(triggerHeat(0), K_HEAT); break;
	case 4:   /* (registrets ordning, systems.js) */
		got(triggerFault(0), K_FAULT); got(triggerCable(0), K_CABLE); got(triggerPano(), K_PANO); got(triggerGondola(), K_GONDOLA);
		got(startLeak(), K_LEAK); got(startCrash(), K_CRASH); got(startPanic(), K_PANIC);
		break;
	case 5: got(spawnBus() > 0, K_BUS); got(startDog(), K_DOG); got(startTunnel(), K_TUNNEL); got(startParty(), K_PARTY); got(startRulltrappa(), K_RULLTRAPPA); break;
	case 6:
	{
		int off[V_FLOORS], no = officeFloors(off);
		startFire(off[1 + s_pick(KA_, no - 1)]);   /* pick(FIRE_FLOORS) */
		did(K_FIRE);
		break;
	}
	case 7: if (startHeist(0)) { S.heistDay = (int)S.day; did(K_HEIST); } else missed(K_HEIST); break;
	case 8: got(moveNow(), K_MOVE); break;
	}
}

int chaosReady(void) { return chaosDay != S.day && !C.finns; }
int chaosOn(void) { return C.finns; }   /* kedjan pågår (knappen i panelen) */
double chaos_t0(void) { return C.finns ? C.t0 : -1; }   /* (husmusikens jingel: S.chaos.t0) */
int startChaos(void)
{
	if (!chaosReady()) return 0;
	chaosDay = S.day;
	memset(&C, 0, sizeof(C));
	C.finns = 1; C.t0 = S.t; C.at = S.t;
	return 1;
}
/* namnen som en text: varje namn översätts för sig (inbäddade texter, så att ett värde aldrig blir för långt) */
static const char *lista(const int *k, int n)
{
	char a[TEXT_VARDE], b[TEXT_VARDE];   /* (kopiorna: T_in skriver i roterande buffertar) */
	if (n <= 0) return "";
	if (n == 1) return NAMN[k[0]];
	strncpy(a, lista(k, n / 2), TEXT_VARDE - 1); a[TEXT_VARDE - 1] = 0;
	strncpy(b, lista(k + n / 2, n - n / 2), TEXT_VARDE - 1); b[TEXT_VARDE - 1] = 0;
	return T_in(Tx("{0} \341 {1}", a, b));
}
static void endChaos(void)
{
	const char *a = lista(C.did, C.ndid), *b = lista(C.missed, C.nmissed);
	long min = jsround((S.t - C.t0) / 60);
	if (min < 1) min = 1;
	logg(LOGG_ALERT, -1, -1, "Murphys lag \212r \232ver \320 huset klarade {0} saker som gick fel", taltext(C.ndid));
	incidentOverT(INC_ANTAL, Tx("Murphys lag \212r \232ver"), Tx("{0}{1}", T_in(Tx("{0} saker gick fel p\214 {1} min: {2}.", taltext(C.ndid), taltext(min), a)),
		C.nmissed ? T_in(Tx(" Det h\212r hann aldrig h\212nda: {0}.", b)) : ""), -1, -1);
	C.finns = 0;
}
void chaosTick(double dt)
{
	if (!C.finns) return;
	if (C.ph)
	{
		C.tailT += dt;
		if (calm() || C.tailT > TAIL_MAX) endChaos();
		return;
	}
	if (S.t < C.at) return;
	if (!ready(C.i))
	{
		C.waitT += dt;
		if (C.waitT < waitOf(C.i)) return;
		skip(C.i);
	}
	else run(C.i);
	C.i++; C.waitT = 0; C.at = S.t + (C.i == 1 ? 4 : s_rand(KA_, 6, 12));
	if (C.i >= NSTEG) C.ph = 1;
}
void chaosReset(void) { C.finns = 0; chaosDay = 0; }
