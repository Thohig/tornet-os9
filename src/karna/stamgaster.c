/*
 * Stamgästerna (cast.js): Gunnar, Doris, Kurt, Fia, Majken, Lill-Olle och Pizza-Pelle med sina egenheter.
 * Replikerna väljs med pick() som i JS, så att slumpströmmen 'repliker' håller takten; texten sparas till
 * steg 5, då den visas.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "drift.h"

static Strom *RE_;                        /* stream('repliker') */

void stamgaster_init(void) { if (!RE_) RE_ = strom("repliker"); }

static const Repliker *rader(int stamgast, int nyckel)
{
	int i;
	for (i = 0; i < REPLIKLISTOR; i++)
		if (repliker[i].stamgast == stamgast && repliker[i].nyckel == nyckel) return &repliker[i];
	return 0;
}

/* speak: pratbubblan syns i 8 s; v = värdet för {n} eller {who} i repliken */
/* repliken ifylld (på svenska) till dagboken och loggen: {…} byts mot värdena (åtskilda av \037) */
static void fyll(char *ut, int max, const char *mall, const char *v)
{
	int k = 0;
	const char *m;
	for (m = mall; *m && k < max - 1; m++)
	{
		const char *e = *m == '{' ? strchr(m, '}') : 0;
		if (e)
		{
			int nr = m[1] >= '0' && m[1] <= '9' ? m[1] - '0' : 0;
			const char *q = v ? v : "";
			while (nr > 0 && *q) { if (*q++ == '\037') nr--; }
			while (*q && *q != '\037' && k < max - 1) ut[k++] = *q++;
			m = e;
			continue;
		}
		ut[k++] = *m;
	}
	ut[k] = 0;
}
void speak_v(Person *p, const char *text, const char *v)
{
	p->sayText = text; p->sayUntil = S.t + 8;
	strncpy(p->sayV, v ? v : "", sizeof(p->sayV) - 1); p->sayV[sizeof(p->sayV) - 1] = 0;
	if (text)
	{
		char s[160];
		fyll(s, sizeof(s), text, p->sayV);
		pev(p, "S\212ger: \042{0}\042", s);
		logg(LOGG_PERSON, -1, p->id, "{0}: \042{1}\042", p->name, s);
	}
}
void speak(Person *p, const char *text) { speak_v(p, text, 0); }
/* två värden ({0} och {1}), åtskilda av \037 i sayV */
void speak_v2(Person *p, const char *text, const char *a, const char *b)
{
	char v[64];
	snprintf(v, sizeof(v), "%s\037%s", a, b);
	speak_v(p, text, v);
}
static const char *const TALK_FIRE[4] = { "S\214g du brandbilarna?", "Jag luktar fortfarande r\232k.", "Tur att larmet tog ner hissarna.", "Vi stod ute i en evighet!" };
static const char *const TALK_POWER[3] = { "Satt du ocks\214 fast i m\232rkret?", "Jag trodde aldrig att str\232mmen skulle komma tillbaka!", "Hela huset blev svart!" };
static const char *const TALK_STORM[3] = { "K\212nde du hur huset svajade?", "Panoramahissen \212r inget f\232r mig i bl\214st.", "Vilket ov\212der!" };
static const char *const TALK_HEAT[2] = { "Det luktade br\212nt motor f\232rut.", "Hissen var varm som en bastu!" };
static const char *const TALK_CABLE[2] = { "H\232rde du om linbrottet?! Jag tar trappan i morgon.", "De fick kl\212ttra ut genom taket!" };
static const char *const TALK_FAULT[2] = { "Den d\212r hissen kr\214nglade f\232rut \320 jag satt fast!", "Teknikern fick b\212nda upp d\232rrarna." };
static const char *const TALK_PANO[3] = { "S\214g du? De firade ner folk fr\214n panoramahissen!", "Jag tar trappan i en vecka nu.", "H\212ngde de verkligen i rep utanp\214 huset?" };
static const char *const *const TALK[7] = { TALK_FIRE, TALK_POWER, TALK_FAULT, TALK_STORM, TALK_HEAT, TALK_CABLE, TALK_PANO };
static const char *const TRAPPED[5] = { "Hall\214?! H\232r n\214gon oss?", "Vi sitter fast!", "Andas lugnt, det ordnar sig.", "Har n\214gon t\212ckning?", "Knacka i v\212ggen!" };

static const char *sayVarde;   /* (värdet till nästa say: {who} eller {n}) */
void say(Person *p, int nyckel, int later)
{
	const Repliker *r;
	const char *text;
	if (p->cast < 0) { sayVarde = 0; return; }
	r = rader(p->cast, nyckel);
	if (!r) { sayVarde = 0; return; }
	text = r->rad[s_pick(RE_, r->n)];
	if (later) { p->sayLater = text; strncpy(p->sayV, sayVarde ? sayVarde : "", sizeof(p->sayV) - 1); sayVarde = 0; return; }
	speak_v(p, text, sayVarde);
	sayVarde = 0;
}

void flushSay(Person *p) { if (p->sayLater) { char v[24]; strcpy(v, p->sayV); speak_v(p, p->sayLater, v); p->sayLater = 0; } }

/* namnen på stamgästerna (delarna i "Pizza-Pelle", "Lill-Olle") och personalen får ingen annan bära */
int namnUpptaget(const char *namn)
{
	int i;
	for (i = 0; i < STAMGASTER; i++)
	{
		const char *s = stamgaster[i].namn;
		size_t n = strlen(namn);
		while (*s)
		{
			size_t k = strcspn(s, "- ");
			if (k == n && strncmp(s, namn, n) == 0) return 1;
			s += k;
			if (*s) s++;
		}
	}
	for (i = 0; i < PERSONAL; i++) if (strcmp(personal[i].namn, namn) == 0) return 1;
	return 0;
}

static void castify(Person *p, int c)
{
	const Stamgast *s = &stamgaster[c];
	p->name = s->namn; p->cast = c; p->quirk = s->quirk; p->title = s->titel;
	p->look = s->look;
	if (s->speed != 1 && s->speed) p->speedMul = s->speed;
}

static int harLevande(int c)
{
	int i;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->cast == c && !S.people[i]->dead) return 1;
	return 0;
}

static int arKontor(int f) { return (vaningsdata[f].tags & TAG_OFFICE) != 0; }

void spawnCast(int c)
{
	const Stamgast *s = &stamgaster[c];
	const Platslista *pl;
	Person *p;
	int i;
	if (harLevande(c)) return;
	p = makePerson(SORT_EMP, V_LOBBY, -30, 0);
	castify(p, c);
	p->home = s->home;
	if (p->home < 0 || !arKontor(p->home)) return;   /* (JS skapar personen men lägger aldrig in den) */
	pl = &platser[p->home];
	p->homeSpot = SAKNAS;
	for (i = 0; i < pl->n; i++) if (pl->p[i].staff) { p->homeSpot = i; break; }
	p->leaveAt = s->leaveAt; p->lunchAt = s->lunchAt; p->lunched = 0; p->cups = 0;
	if (p->look.acc == 1) { p->cargo.kind = LAST_PORTFOLJ; p->cargo.kg = 3; }
	{ Text t = Tx("Till jobbet \320 {0}", p->title ? p->title : ""); setTripDefault(p, p->home, T_str(&t)); }
	S.people[S.npeople++] = p;
	pev(p, "Kliver in i entr\216n som vanligt \341 {0}", p->title ? p->title : "");
	{
		char kort[64];
		const char *t = p->title ? p->title : "", *d = strstr(t, " \320");
		snprintf(kort, sizeof(kort), "%.*s", d ? (int)(d - t) : (int)strlen(t), t);
		logg(LOGG_PERSON, -1, p->id, "* {0} kommer till jobbet ({1})", p->name, kort);
	}
}

void castSchedule(void)
{
	int i;
	for (i = 0; i < STAMGASTER; i++)
		if (stamgaster[i].kind == SORT_EMP)
		{
			Schemapost *e = &S.sched[S.nsched++];
			e->at = stamgaster[i].at; e->vad = SK_STAMGAST; e->arg = i; e->done = 0;
		}
}

void castResident(Person *p)
{
	int i;
	for (i = 0; i < STAMGASTER; i++)
	{
		int k, finns = 0;
		if (!p->rtype || strcmp(stamgaster[i].resident, p->rtype) != 0) continue;
		for (k = 0; k < S.npeople; k++) if (S.people[k]->cast == i) finns = 1;
		if (finns) continue;
		castify(p, i);
		return;
	}
}

void castPizza(Person *p)
{
	int i;
	if (!p) return;
	for (i = 0; i < STAMGASTER; i++)
		if (stamgaster[i].quirk == EGEN_PIZZA) { castify(p, i); say(p, REPLIK_ARRIVE, 1); return; }
}

static const double GRIPE_AT[3] = { 15, 35, 60 };
void castWaitTick(Person *p)
{
	int n;
	if (p->quirk != EGEN_GNALL) return;
	n = p->gripes;
	if (n < 3 && p->waited > GRIPE_AT[n])
	{
		p->gripes = n + 1; S.stats.gripes++;
		say(p, REPLIK_WAIT, 0);
		if (n == 2) p->mood = 2;
	}
}

void castBoard(Person *p, Hiss *e)
{
	if (p->quirk == EGEN_GNALL && p->gripes > 0) say(p, REPLIK_BOARD, 0);
	p->gripes = 0;
	if (p->quirk == EGEN_PRATIG)
	{
		Person *others[64];
		int n = 0, i;
		for (i = 0; i < e->npass; i++) if (e->passengers[i] != p) others[n++] = e->passengers[i];
		if (!n || s_rng(RE_) > 0.7) return;
		{
			Person *who = others[s_pick(RE_, n)];
			sayVarde = who->name;
			S.stats.chats++;
			say(p, REPLIK_CHAT, 0);
			pev(who, "Majken pratar med mig i hissen");
		}
	}
	if (p->quirk == EGEN_BUS && s_rng(RE_) < 0.4) say(p, REPLIK_RIDE, 0);
}

int alwaysStairs(Person *p) { return p->quirk == EGEN_TRAPPA; }

int castNext(Person *p, double h, int *mal)
{
	if (p->quirk != EGEN_KAFFE || p->floor != p->home || h >= 17.5 || !floorOpen(V_CAFE, h) || !floorOpen(V_CAFE, h + 1.2)
		|| s_rng(RE_) > 0.55) return 0;
	p->cups++; S.stats.cups++;
	sayVarde = taltext(p->cups);
	say(p, REPLIK_COFFEE, 1);
	*mal = V_CAFE;
	return 1;
}

double doorHold(Hiss *e, int f)
{
	Person *doris = 0;
	int i, nagon = 0;
	if (e->heldTrip == e->trips || (!e->npass && !e->reserved)) return 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->quirk == EGEN_DORR && p->car == e && (p->state == P_RIDE || p->state == P_BOARDING)) { doris = p; break; }
	}
	if (!doris) return 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *q = S.people[i];
		if (q->state == P_TOQUEUE && q->floor == f && q != doris) { nagon = 1; break; }
	}
	if (!nagon) return 0;
	e->heldTrip = e->trips; S.stats.holds++;
	say(doris, REPLIK_HOLD, 0);
	return 2.5;
}

double politeHold(Hiss *e, int f)
{
	Person *p = 0;
	int i, nagon = 0;
	double cx;
	if (e->heldTrip == e->trips || e->politeTrip == e->trips || !e->npass) return 0;
	for (i = 0; i < e->npass; i++)
	{
		Person *q = e->passengers[i];
		if (q->polite && q->state == P_RIDE && q->cast < 0) { p = q; break; }
	}
	cx = shaftCX(e->id);
	if (p)
		for (i = 0; i < S.npeople; i++)
		{
			Person *q = S.people[i];
			if (q->state == P_TOQUEUE && q->floor == f && fabs(q->x - cx) < 220) { nagon = 1; break; }
		}
	if (!p || !nagon) return 0;
	e->politeTrip = e->trips;
	if (s_rng(RE_) > 0.5) return 0;
	e->heldTrip = e->trips; S.stats.holds++;
	{
		static const char *const HOLD_LINES[3] = { "V\212nta, jag h\214ller d\232rren!", "Spring, vi v\212ntar!", "Det finns plats!" };
		speak(p, HOLD_LINES[s_pick(RE_, 3)]);
	}
	return 1.5;
}

/* någon i korgen pratar om den senaste incidenten (en gång per person och incident) */
#define TALK_S 150
void incidentTalk(Person *p, Hiss *e)
{
	static const int TALK_N[INC_ANTAL] = { 4, 3, 2, 3, 2, 2, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2 };   /* (TALK i cast.js; annars TALK.fault) */
	int i, key, n;
	const Repliker *r = 0;
	if (!S.lastInc.finns || S.t - S.lastInc.t > TALK_S || p->talkedInc == (double)S.lastInc.id || e->npass < 2 || p->medic || p->ff) return;
	for (i = 0; i < e->npass; i++) if (DEF(e->passengers[i]->sayUntil) && e->passengers[i]->sayUntil > S.t) return;
	p->talkedInc = (double)S.lastInc.id;
	if (s_rng(RE_) > (p->cast >= 0 ? 0.6 : 0.15)) return;
	key = S.lastInc.type == INC_FIRE ? REPLIK_AFTER_FIRE : S.lastInc.type == INC_POWER ? REPLIK_AFTER_POWER
		: S.lastInc.type == INC_STORM ? REPLIK_AFTER_STORM : S.lastInc.type == INC_CABLE ? REPLIK_AFTER_CABLE
		: S.lastInc.type == INC_PANO ? REPLIK_AFTER_PANO : REPLIK_INGEN;
	if (p->cast >= 0 && key != REPLIK_INGEN) r = rader(p->cast, key);
	n = r ? r->n : TALK_N[S.lastInc.type < INC_ANTAL ? S.lastInc.type : INC_FAULT];   /* (Murphys lag: TALK.fault) */
	i = (int)s_pick(RE_, n);
	speak(p, r ? r->rad[i] : TALK[S.lastInc.type <= INC_PANO ? S.lastInc.type : INC_FAULT][i]);
}

/* en av de instängda säger något (stamgästerna med egna repliker) */
void trappedTalk(Hiss *e)
{
	int i, k;
	Person *p;
	const Repliker *r;
	if (!e->npass) return;
	for (i = 0; i < e->npass; i++) if (DEF(e->passengers[i]->sayUntil) && e->passengers[i]->sayUntil > S.t) return;
	p = e->passengers[s_pick(RE_, e->npass)];
	r = p->cast >= 0 ? rader(p->cast, REPLIK_TRAPPED) : 0;
	k = (int)s_pick(RE_, r ? r->n : 5);
	speak(p, r ? r->rad[k] : TRAPPED[k]);
}
