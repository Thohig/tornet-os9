/*
 * Tunnelbanan under huset (train.js): tidtabellen, tåget vid perrongen, de som kliver av i klump och de som
 * åker hem med tåget. Sista tåget går 00.30; sedan går de som tänkt åka tåg ut genom entrén.
 */
#include <math.h>
#include <string.h>

#include "karna.h"

static Strom *TA_, *BOARD_, *TU_;         /* stream('tåg'), stream('påstigning'), stream('tunnel') */

void tag_init(void) { if (!TA_) { TA_ = strom("t\345g"); BOARD_ = strom("p\345stigning"); TU_ = strom("tunnel"); } }

#define FIRST_H 6.05
#define LAST_H 24.5
#define TRAIN_SHARE 0.5
#define DWELL_T 6.5
#define OPEN_AT 0.7
#define VMAX_T 300.0

static const double TRAIN_DOORS[3] = { 0.18, 0.5, 0.82 };

enum { TR_IN, TR_STOP, TR_OUT };
static struct { int finns; double x, v; int state; double t; int off, spawned, n, emp; double nextOff; } T;
static double trainNext, trainLast;
static int harTrainLast, trainDone;

double arrivalRate(double h);
double trainShare(void) { return TRAIN_SHARE; }

static double headway(double h)
{
	if ((h >= 6.5 && h < 9.5) || (h >= 15.5 && h < 18.5)) return 18;
	if (h < 20) return 24;
	return 30;
}
static int trainsRunning(double h) { return V_STATION >= 0 && h >= FIRST_H - 0.3 && h < LAST_H; }

void trainReset(void) { T.finns = 0; trainNext = 0; trainDone = 0; harTrainLast = 0; }

static void arrive(double h)
{
	double since, emp;
	int vis, max;
	T.state = TR_STOP; T.t = 0; T.v = 0;
	S.stats.trains++;
	since = harTrainLast ? S.t - trainLast : headway(h);
	trainLast = S.t; harTrainLast = 1; trainNext = S.t + headway(h);
	if (S.fire.finns) { T.n = 0; logg(LOGG_ALERT, -1, -1, "T\214get stannar men ingen kliver av \320 brandlarm i huset"); return; }   /* brandlarm: ingen kliver av */
	emp = arrivalRate(h) * TRAIN_SHARE * since * s_rand(TA_, 0.7, 1.3);
	vis = h >= 9 && h < 19 ? (int)s_randi(TA_, 0, 3) : h >= 19 && h < 23 ? (int)s_randi(TA_, 0, 1) : 0;
	T.emp = (int)jsround(emp); T.n = T.emp + vis;
	max = (int)K_MAXP - S.npeople;
	if (T.n > max) T.n = max;
	if (T.n < 0) T.n = 0;
	if (T.emp > T.n) T.emp = T.n;
	if (T.n > 0) logg(LOGG_SYS, -1, -1, "T\214get stannar p\214 {0} \320 {1} kliver av", vaning_et(V_STATION), taltext(T.n));
}

static void alight(void)
{
	double door = TRAIN_DOORS[s_randi(TA_, 0, 2)];
	double x = T.x + door * K_TRAIN_LEN + s_rand(TA_, -6, 6);
	Person *p;
	if (T.off < T.emp) p = spawnEmployee(x);
	else
	{
		double h = hour();
		int dest = h >= 11 && h < 13.5 && floorOpen(V_CAFE, h) && s_rng(TA_) < 0.4 ? V_CAFE : SAKNAS;
		p = spawnVisitor(V_STATION, x, dest, 0);
		if (p)
		{
			if (p->goal != V_LOBBY) p->exitFloor = V_STATION;
			else { strcpy(p->whyBuf, "Genv\212g fr\214n tunnelbanan upp till gatan"); p->why = p->whyBuf; }
			pev(p, "Kliver av t\214get \341 {0}", p->why ? p->why : "");
		}
	}
	T.off++;
	if (p) { p->fromTrain = 1; S.stats.trainIn++; }
}

static void board(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state != P_PLATFORM || p->dead) continue;
		if (!DEF(p->boardAt)) { p->boardAt = S.t + s_rand(BOARD_, 0, 1.8); continue; }
		if (S.t < p->boardAt) continue;
		p->dead = 1; p->state = P_GONE;
		S.stats.trainOut++;
		pev(p, "Kliver p\214 t\214get \320 hejd\214!");
		logg(LOGG_PERSON, -1, p->id, "{0} tar t\214get hem", pnamn(p));
	}
}

static void depart(void)
{
	int i;
	T.state = TR_OUT; T.t = 0; T.v = 20;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead) continue;
		if (p->state == P_PLATFORM && DEF(p->boardAt)) { p->boardAt = UNDEF; continue; }
		if (p->toTrain && p->state == P_EXITING && p->floor == V_STATION && fabs(p->tx - p->x) < 140)
		{
			if (p->mood < 1) p->mood = 1;
			pev(p, "Missade t\214get med en h\214rsm\214n \320 v\212ntar p\214 n\212sta");
		}
	}
}

void toStreet(Person *p, const char *why)
{
	p->exitFloor = V_LOBBY;
	if (p->state == P_PLATFORM) { p->toTrain = 0; p->boardAt = UNDEF; setTrip(p, V_LOBBY, why, 1); }
	else if (p->leaving && p->goal == V_STATION && (p->state == P_WAIT || p->state == P_TOQUEUE)) setTrip(p, V_LOBBY, why, 1);
	else if (p->toTrain && p->state == P_EXITING) { p->toTrain = 0; setTrip(p, V_LOBBY, why, 1); }
	pev(p, why);
}

static void lastTrainGone(void)
{
	int i, n = 0;
	trainDone = 1;
	for (i = 0; i < S.npeople; i++) if (!S.people[i]->dead && S.people[i]->exitFloor == V_STATION) { toStreet(S.people[i], "Sista t\214get har g\214tt \320 tar sig ut genom entr\216n"); n++; }
	if (n) logg(LOGG_SYS, -1, -1, "Sista t\214get har g\214tt{0}", T_in(Tx(" \320 {0} f\214r ta sig ut genom entr\216n", taltext(n))));
	else logg(LOGG_SYS, -1, -1, "Sista t\214get har g\214tt{0}", "");
}

int trainIsDone(void) { return trainDone; }
int trainsRunningNow(void) { return trainsRunning(hour()); }
/* tågstörning (delayTrain i train.js): nästa tåg blir försenat */
int delayTrainPublic(void)
{
	double d;
	if (V_STATION < 0 || !trainsRunning(hour()) || trainDone || (T.finns && T.state != TR_OUT)) return 0;
	d = s_rand(TA_, 30, 45);
	trainNext = (trainNext > S.t ? trainNext : S.t) + d;
	notis(NOTIS_INFO, Tx("T\214gst\232rning"), Tx("Signalfel i tunneln: n\212sta t\214g \212r {0} s f\232rsenat. Folk samlas p\214 stationerna l\212ngs linjen \320 n\212r t\214get v\212l kommer kliver dubbelt s\214 m\214nga av p\214 perrongen.", taltext(jsround(d))), V_STATION, -1);
	logg(LOGG_ALERT, -1, -1, "T\214gst\232rning: signalfel i tunneln \320 n\212sta t\214g \212r f\232rsenat");
	return 1;
}
/* Rusning (dispatch.js): står ett tåg inne eller är det strax här? */
int trainNear(void) { return V_STATION >= 0 && !trainDone && (T.finns ? T.state != TR_OUT : trainNext > 0 && trainNext - S.t < 4); }
/* tåget står vid perrongen och folk kliver fortfarande av */
int trainAlighting(void) { return T.finns && T.state == TR_STOP && T.spawned < T.n; }
/* finns ett tåg (i tunneln eller vid perrongen), och sekunder till nästa */
int trainHere(void) { return T.finns; }
double trainNextIn(void) { return trainNext - S.t; }
/* tunnel.js: tåget kan bli stående i tunneln (tågen går, sista har inte gått, inget tåg inne) */
int trainTunnelOk(void) { return trainsRunning(hour()) && !trainDone && (!T.finns || T.state == TR_OUT); }

void trainTick(double dt)
{
	double h;
	if (V_STATION < 0) return;
	h = hour();
	if (!trainDone && h >= LAST_H) lastTrainGone();
	if (!T.finns)
	{
		if (!trainsRunning(h) || h < FIRST_H) return;
		if (S.t < trainNext || (S.tunnel.finns && S.tunnel.ph == TU_STUCK)) return;   /* (tåget står i tunneln) */
		T.finns = 1; T.x = K_TRAIN_X0 - K_TRAIN_LEN; T.v = VMAX_T; T.state = TR_IN; T.t = 0; T.off = 0; T.spawned = 0; T.n = 0; T.emp = 0;
		T.nextOff = UNDEF;
		return;
	}
	T.t += dt;
	if (T.state == TR_IN)
	{
		double left = K_TRAIN_X0 - T.x, v = left * 2.2;
		if (v > VMAX_T) v = VMAX_T;
		if (v < 18) v = 18;
		T.v = v;
		T.x = T.x + T.v * dt < K_TRAIN_X0 ? T.x + T.v * dt : K_TRAIN_X0;
		if (T.x >= K_TRAIN_X0) arrive(h);
	}
	else if (T.state == TR_STOP)
	{
		if (T.t >= OPEN_AT && T.spawned < T.n && S.t >= (DEF(T.nextOff) ? T.nextOff : 0))
		{
			T.spawned++; T.nextOff = S.t + s_rand(TA_, 0.15, 0.4);
			alight();
		}
		if (T.t >= OPEN_AT + 0.6) board();
		if (T.t >= DWELL_T) depart();
	}
	else if (T.state == TR_OUT)
	{
		T.v = T.v + 160 * dt < VMAX_T ? T.v + 160 * dt : VMAX_T;
		T.x += T.v * dt;
		if (T.x >= K_TRAIN_X1) T.finns = 0;
	}
}

/* ---------- tåget står i tunneln (tunnel.js) ---------- */
static int onPlatform(Person **ut)
{
	int i, n = 0;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_PLATFORM && !S.people[i]->dead) ut[n++] = S.people[i];
	return n;
}
int tunnelOnPlatform(void) { Person *u[MAXFOLK]; return onPlatform(u); }
static int toTrainP(Person *p) { return !p->dead && p->state != P_PLATFORM && p->exitFloor == V_STATION && p->leaving; }
int tunnelPossible(void) { return !S.tunnel.finns && V_STATION >= 0 && trainsRunning(hour()) && !trainDone && !S.fire.finns && (!T.finns || T.state == TR_OUT); }

int startTunnel(void)
{
	if (!tunnelPossible()) return 0;
	memset(&S.tunnel, 0, sizeof(S.tunnel));
	S.tunnel.finns = 1; S.tunnel.t0 = S.t; S.tunnel.ph = TU_STUCK; S.tunnel.mode = TU_INGEN; S.tunnel.until = S.t + s_rand(TU_, 110, 170);
	logg(LOGG_ALERT, -1, -1, "Signalfel! T\214get har stannat i tunneln f\232re {0} \320 ingen vet hur l\212nge", vaning_et(V_STATION));
	incidentStarted(V_STATION);
	return 1;
}
int setTunnelMode(int mode)
{
	if (!S.tunnel.finns || S.tunnel.ph != TU_STUCK) return 0;
	if (S.tunnel.mode == mode) return 1;
	S.tunnel.mode = mode;
	logg(LOGG_ALERT, -1, -1, mode == TU_BUS ? "Ers\212ttningsbussar p\214 gatan \320 alla som ska med t\214get g\214r upp genom huset till entr\216n" : "Vi v\212ntar p\214 t\214get \320 folk st\214r kvar p\214 perrongen");
	return 1;
}
static double *giveOf(long id)
{
	int i;
	for (i = 0; i < S.tunnel.ngive; i++) if (S.tunnel.give[i].id == id) return &S.tunnel.give[i].at;
	if (S.tunnel.ngive >= 128) return 0;
	S.tunnel.give[S.tunnel.ngive].id = id; S.tunnel.give[S.tunnel.ngive].at = s_rand(TU_, 45, 90) + S.t;
	return &S.tunnel.give[S.tunnel.ngive++].at;
}
void tunnelTick(double dt)
{
	Person *plat[MAXFOLK];
	int n, i;
	(void)dt;
	if (!S.tunnel.finns) return;
	if (S.tunnel.ph == TU_STUCK)
	{
		n = onPlatform(plat);
		if (n > S.tunnel.peak) S.tunnel.peak = n;
		if (S.tunnel.mode == TU_BUS)
		{
			for (i = 0; i < n; i++) { toStreet(plat[i], "Ers\212ttningsbuss fr\214n gatan \320 g\214r upp genom huset"); S.tunnel.bussed++; }
			for (i = 0; i < S.npeople; i++) if (toTrainP(S.people[i])) { toStreet(S.people[i], "T\214get st\214r i tunneln \320 tar ers\212ttningsbussen fr\214n gatan"); S.tunnel.bussed++; }
		}
		else
			for (i = 0; i < n; i++)
			{
				double *at = giveOf(plat[i]->id);
				if (at && S.t >= *at) { toStreet(plat[i], "Tr\232ttnar p\214 att v\212nta \320 g\214r upp till gatan och tar bussen"); S.tunnel.gaveUp++; }
			}
		if (S.t >= S.tunnel.until) { S.tunnel.ph = TU_COMING; trainNext = S.t; logg(LOGG_ALERT, -1, -1, "Signalfelet \212r \214tg\212rdat \320 t\214get rullar in mot perrongen"); }
		return;
	}
	if ((T.finns && T.state == TR_STOP) || !trainsRunning(hour()) || trainDone)
	{
		int n = T.finns && T.state == TR_STOP ? T.n : 0;
		S.tunnel.finns = 0;
		incidentOverT(INC_TUNNEL, Tx("T\214get har kommit fram"), Tx("T\214get stod i tunneln i {0} s. Som mest v\212ntade {1} p\214 perrongen. {2} {3} klev av n\212r det v\212l kom.",
			taltext(jsround(S.t - S.tunnel.t0)), taltext(S.tunnel.peak),
			S.tunnel.mode == TU_BUS ? T_in(Tx("Ers\212ttningsbussarna tog {0} upp genom huset.", taltext(S.tunnel.bussed)))
			: S.tunnel.gaveUp ? T_in(Tx("{0} tr\232ttnade p\214 perrongen och gick upp till gatan.", taltext(S.tunnel.gaveUp))) : "Alla v\212ntade p\214 perrongen.", taltext(n)), V_STATION, -1);
	}
}
void tunnelReset(void) { S.tunnel.finns = 0; }

/* driftchefen: ersättningsbussar i rusningen eller när perrongen är full, annars vänta */
void tunnelChiefTick(int on)
{
	double h;
	int n, rush;
	if (!S.tunnel.finns || S.tunnel.ph != TU_STUCK) { beslut_slut("tunnel"); }
	if (!on || !chef_fri("tunnel") || !S.tunnel.finns || S.tunnel.ph != TU_STUCK || S.t - S.tunnel.t0 < 4) return;
	n = tunnelOnPlatform(); h = hour(); rush = (h >= 15.5 && h < 18.5) || (h >= 7 && h < 9.5);
	if (!har_beslut("tunnel"))
	{
		if ((n >= 10 || rush) && setTunnelMode(TU_BUS))
		{
			beslut("tunnel", INC_TUNNEL, -1, Tx("Ers\212ttningsbussar p\214 gatan"), rush ? Tx("det \212r rusning \320 perrongen blir full p\214 nolltid") : Tx("{0} v\212ntar redan p\214 perrongen", taltext(n)),
				Tx("Best\212ll ers\212ttningsbussar!"));
		}
		else if (setTunnelMode(TU_WAIT))
		{
			beslut("tunnel", INC_TUNNEL, -1, Tx("Vi v\212ntar p\214 t\214get"), Tx("bara {0} p\214 perrongen \320 signalfel brukar g\214 fort att laga", taltext(n)), Tx("Vi v\212ntar ut det."));
		}
		return;
	}
	if (S.tunnel.mode == TU_WAIT && n >= 18 && setTunnelMode(TU_BUS))
		beslut("tunnel", INC_TUNNEL, -1, Tx("Nu kommer ers\212ttningsbussarna"), Tx("perrongen \212r proppfull \320 {0} v\212ntar", taltext(n)), Tx("Bussar! Nu!"));
}

/* för grafiken (pixhall.js): tåget, dörrarna och minuter till nästa tåg (-1 = inga fler i dag) */
int tag_info(double *x, int *state, double *doors)
{
	double a, b, d;
	if (!T.finns) return 0;
	*x = T.x; *state = T.state;
	a = (T.t - OPEN_AT + 0.4) / 0.4; b = (DWELL_T - 1.2 + 0.4 - T.t) / 0.4;
	d = a < b ? a : b;
	if (d > 1) d = 1;
	if (d < 0 || T.state != TR_STOP) d = 0;
	*doors = d;
	return 1;
}
int nextTrainMin(void)
{
	double h = hour(), first, v;
	if (T.finns) return 0;
	if (!trainsRunning(h)) return -1;
	first = (FIRST_H - h) * 3600 / time_scale(h);
	if (first < 0) first = 0;
	v = trainNext - S.t;
	if (first > v) v = first;
	v = v * time_scale(h) / 60;
	return v < 0 ? 0 : (int)jsround(v);
}
