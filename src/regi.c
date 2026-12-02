/*
 * Regissören (director.js): automatisk kamera som letar upp det mest sevärda i huset och klipper dit.
 * Läser bara simuleringen (S) och grafikens bild av folket (p->syn); slumpen är grafikens egen, så samma frö ger
 * samma dygn med eller utan regissör. Allt manuellt med kameran (klicka, rulla) pausar den; main.c frågar
 * regi_tillbaka() när den ska ta kameran igen.
 *
 * Tagningarna poängsätts (shots), straffas om de nyss visats (rate) och klipps när den gamla har stått HOLD
 * sekunder, när något brådskande bryter ut (urgent) eller när det nya är CUT_OVER poäng bättre.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "karna/karna.h"
#include "karna/incidenter.h"
#include "rita.h"
#include "regi.h"

int balk_regi(double *y, int *aktiv, const char **namn);   /* takskena.c */
int moveOn(void);
Person *crewPersonPublic(int i);
int atPostPublic(Person *p);
static int glesnar(void);

#define HOLD 16.0
#define MIN_HOLD 10.0
#define CUT_OVER 25.0
#define MEMORY 6
#define BORED 1.5
#define FORGET 120.0
#define GONE_HOLD 3.0
#define RESCUE_AFTER 4.0
#define AUTO_IDLE 25.0
#define MAXT 96

int regi_pa = 1;

static Tagning T[MAXT];
static int nT;
static Tagning nu;                  /* tagningen som visas (nu.nyckel[0] = 0: ingen) */
static double tid;                  /* regissörens klocka: verkliga sekunder */
static char recent[MEMORY][16];
static int nrecent;
static struct { char nyckel[16]; double v; } seen[64];
static int nseen;
static double cleanerShown = -1e9;
static long lastDay = -1;
static struct { int finns; double t0, t1, seenT; int floor; } rescues[HISSAR];   /* t1 NaN = sänks fortfarande; tiderna i speltid (S.t) */

/* grafikens slump (vrand): påverkar aldrig simuleringen */
static unsigned long vfro = 12345;
static double vrand(double a, double b)
{
	vfro = vfro * 1103515245UL + 12345UL;
	return a + (b - a) * ((vfro >> 8) & 0xFFFFFF) / 16777216.0;
}

/* ---------- hjälp ---------- */
static const char *fl(int f) { return vaning_et(f); }
static const char *name1(Person *p)
{
	static char b[4][24];
	static int i;
	char *s = b[i = (i + 1) & 3];
	int n = 0;
	while (p->name[n] && p->name[n] != ' ' && n < 23) { s[n] = p->name[n]; n++; }
	s[n] = 0;
	return s;
}
static int visible(Person *p)
{
	if (p->dead) return 0;
	if (p->state == P_RIDE || p->state == P_ROPE) return 1;
	if (!p->syn.har) return 0;
	if (p->syn.state == p->state) return p->syn.vis || p->syn.win;
	/* Regissören går före bilden i bildrutan (main.c), så grafiken har inte sett det nya läget än. Det förra
	 * gäller en bildruta till, som i landPos: i hallen syns hen fortfarande, i rummet bara vid ett fönster. Annars
	 * försvann personen varje gång hen bytte läge, och regissören klippte bort tagningen (ambulansen). */
	switch (p->state)
	{
	case P_TOQUEUE: case P_WAIT: case P_BOARDING: case P_EXITING: case P_STAIRS: case P_PLATFORM:
		return p->syn.vis || p->syn.win || p->syn.state == P_RIDE;
	case P_OFFICE:
		return p->spot && p->spot->win;
	default:
		return 0;
	}
}
static int floorWithTag(unsigned long tag)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & tag) return f;
	return -1;
}
static Person *crewByRole(int role)
{
	int i;
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->role == role && p->crewId >= 0 && !p->dead) return p; }
	return 0;
}

static void add(const char *key, double score, int sort, long id, Text why, int urgent)
{
	Tagning *t;
	if (nT >= MAXT || (sort == TG_VANING && (id < 0 || id >= V_FLOORS))) return;
	t = &T[nT++];
	strncpy(t->nyckel, key, 15); t->nyckel[15] = 0;
	t->score = score; t->sort = sort; t->id = id; t->why = why; t->urgent = urgent; t->t0 = 0;
}
static char kb[16];
static const char *K(const char *bas, long id) { sprintf(kb, "%.8s%ld", bas, id); return kb; }

/* ---------- förvarningarna (warn i incui.js) ---------- */
static void warnShots(void)
{
	int f;
	Hiss *e;
	if (!S.warn.finns) return;
	e = S.warn.car >= 0 && S.warn.car < HISSAR ? &S.elevators[S.warn.car] : 0;
	switch (S.warn.type)
	{
	case INC_FIRE: add("warn", 90, TG_VANING, S.warn.floor, Tx("Det luktar br\212nt p\214 {0}", fl(S.warn.floor)), 1); break;
	case INC_POWER: add("warn", 80, TG_VANING, V_LOBBY, Tx("Lamporna flimrar\311"), 1); break;
	case INC_STORM: add("warn", 80, TG_VANING, V_TOP, Tx("Ov\212dret drar in"), 1); break;
	case INC_FAULT: if (e) add("warn", 86, TG_HISS, e->id, Tx("{0} gnisslar", e->name), 1); break;
	case INC_HEAT: if (e) { f = e->maxF < V_TOP ? e->maxF : V_TOP; add("warn", 82, TG_VANING, f, Tx("Motorn i {0} brummar", e->name), 1); } break;
	case INC_CABLE: if (e) add("warn", 86, TG_HISS, e->id, Tx("Linorna i {0} knarrar", e->name), 1); break;
	case INC_PANO: if (e) add("warn", 86, TG_HISS, e->id, Tx("{0} hackar p\214 fasaden", e->name), 1); break;
	case INC_HEIST: add("warn", 84, TG_VANING, V_DOCK, Tx("En sk\214pbil vid lastkajen\311"), 1); break;
	case INC_GONDOLA: add("warn", 82, TG_PUTSARE, 0, Tx("Det gnisslar i gondolens vinsch"), 1); break;
	case INC_DOG: add("warn", 78, TG_VANING, floorWithTag(TAG_SPA), Tx("Det sk\212ller p\214 Vovve Spa"), 1); break;
	case INC_LEAK: add("warn", 76, TG_VANING, V_DOCK, Tx("Det knackar i r\232ren"), 1); break;
	case INC_CRASH: add("warn", 76, TG_VANING, V_CONTROL, Tx("Sk\212rmarna i driftcentralen fryser"), 1); break;
	case INC_TUNNEL: add("warn", 74, TG_VANING, V_STATION, Tx("Det gnisslar i tunneln"), 1); break;
	case INC_PANIC: add("warn", 70, TG_VANING, V_LOBBY, Tx("Tr\214ngt i hissarna"), 1); break;
	case INC_PARTY: add("warn", 66, TG_VANING, V_LOBBY, Tx("Det bl\214ses upp ballonger"), 1); break;
	case INC_RULLTRAPPA: add("warn", 72, TG_VANING, V_LOBBY, Tx("Det gnisslar i rulltrappan"), 1); break;
	}
}

/* ---------- incidenterna (shots i incui.js) ---------- */
static void fireShots(void)
{
	int i, slang = 0;
	Person *ff = 0;
	if (S.fire.finns)
	{
		for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->ff && p->state == P_OFFICE && p->floor == S.fire.floor) slang = 1; }
		add("fire", 100, TG_VANING, S.fire.floor, !DEF(S.fire.outAt) ? Tx("Brand p\214 {0}", fl(S.fire.floor))
			: slang ? Tx("Brandm\212nnen sl\212cker p\214 {0}", fl(S.fire.floor)) : Tx("Stegbilen sl\212cker {0} utifr\214n", fl(S.fire.floor)), S.t - S.fire.t0 < 2);
		if (fabs(S.fire.brigadeAt + 1.5 - S.t) < 5)
			add("engine", 104, TG_GATAN, 0, S.fire.brigade ? Tx("Brandm\212nnen springer in") : Tx("Brandbilen kommer"), !S.fire.brigade);
	}
	for (i = 0; i < S.npeople && !ff; i++) { Person *p = S.people[i]; if (p->ff && !p->dead && p->state != P_OFFICE && visible(p)) ff = p; }
	if (ff && S.fire.finns) add("ff", 92, TG_PERSON, ff->id, Tx("Brandm\212nnen g\214r in"), 0);
	else if (ff && S.brigade.finns) add("ffout", 48, TG_PERSON, ff->id, Tx("Brandm\212nnen g\214r tillbaka till bilen"), 0);
}

static void incShots(void)
{
	int i;
	/* panoramahissen fast på fasaden */
	if (S.pano.finns && S.pano.ph != PA_DONE)
	{
		Hiss *pe = &S.elevators[S.pano.car];
		Person *rider = S.pano.rider.finns ? personById(S.pano.rider.id) : 0;
		if (rider) add("pano", 94, TG_PERSON, rider->id, Tx("{0} {1} ({2}/{3})", rider->name, oversatt(S.pano.setup == PH_ROPE ? "firas ner l\212ngs fasaden" : "kl\212ttrar nerf\232r stegen"), taltext(S.pano.out + 1), taltext(S.pano.n)), S.t - S.pano.rider.t0 < 0.6);
		else add("pano", S.pano.ph == PA_STUCK ? 86 : 84, TG_HISS, pe->id, S.pano.ph == PA_RIG ? (S.pano.how == PH_ROPE ? Tx("R\212ddarna riggar repet ovanf\232r {0}", pe->name) : Tx("Stegbilen reser stegen mot {0}", pe->name))
			: Tx("{0} sitter fast p\214 fasaden \341 {1} inst\212ngda", pe->name, taltext(pe->npass)), S.t - S.pano.t0 < 2);
	}
	/* kuppen */
	if (S.heist.finns)
	{
		Person *hero = personById(S.heist.hero);
		int bank = floorWithTag(TAG_BANK);
		if (S.heist.ph == KU_IN) add("heist", 99, TG_VANING, V_DOCK, Tx("Fem m\212n i overall vid lastkajen"), S.t - S.heist.t0 < 1);
		else if (S.heist.ph == KU_HOLD && S.t - S.heist.holdT < 6) add("heist", 100, TG_VANING, V_CONTROL, Tx("R\201N! G\212nget tar driftcentralen"), S.t - S.heist.holdT < 1);
		else if (S.heist.ph == KU_FLEE) add("heist", 100, TG_VANING, S.heist.fleeF, Tx("G\212nget flyr med guldet"), S.t - S.heist.fleeT < 1);
		else if (S.heist.ph == KU_DONE && S.heist.caught) add("heist", 70, TG_VANING, V_LOBBY, Tx("G\212nget leds ut i handf\212ngsel"), 0);
		else if (S.heist.ph == KU_HOLD)
		{
			if (hero && hero->state != P_OFFICE && visible(hero)) add("hero", 94, TG_PERSON, hero->id, Tx("{0} smyger i trapporna", name1(hero)), 0);
			else if (hero && S.heist.heroStep == 4) add("hero", 92, TG_PERSON, hero->id, Tx("{0} signalerar till polisen", name1(hero)), 0);
			add("vault", 80, TG_VANING, bank, S.t < S.heist.drillOff ? Tx("Borren har tystnat!") : Tx("Borren i valvet: {0} %", taltext(jsround(S.heist.drill * 100))), 0);
			if (S.heist.police && S.heist.stormAt - S.t < 8) add("storm", 98, TG_VANING, S.heist.plan == KP_GARAGE ? V_DOCK : V_ROOF, Tx("Insatsstyrkan g\214r in!"), 1);
		}
	}
	/* fönsterputsaren i gondolen */
	if (S.gondola.finns && S.gondola.ph == GO_STUCK)
	{
		Person *h = crewByRole(ROLL_FONSTERPUTSARE);
		if (DEF(S.gondola.ropeY) && h) add("gondola", 92, TG_PERSON, h->id, Tx("{0} firas ner till takterrassen", h->name), 0);
		else add("gondola", 84, TG_PUTSARE, 0, S.gondola.how == GO_CRANK && S.t - S.gondola.t0 > 20 ? Tx("Gondolen vevas upp \320 en v\214ning i taget")
			: Tx("{0} sitter fast i gondolen", h ? h->name : "F\232nsterputsaren"), S.t - S.gondola.t0 < 2);
	}
	/* hunden */
	if (S.dog.finns && S.dog.ph == DG_LOOSE)
	{
		Person *d = personById(S.dog.dog);
		if (d) add("dog", 80, TG_PERSON, d->id, Tx("{0} springer runt i huset{1}", dogName(), S.dog.tired ? oversatt(" \320 nu ligger hon och fl\212mtar") : ""), S.t - S.dog.t0 < 2);
	}
	/* vattenläckan */
	if (S.leak.finns && S.leak.ph == LK_LEAK)
	{
		Person *jan = personById(S.leak.jan);
		int lo = V_FLOORS;
		for (i = 0; i < S.leak.nwet; i++) if (S.leak.wet[i] < lo) lo = S.leak.wet[i];
		if (S.t - S.leak.t0 < 8) add("leak", 88, TG_VANING, S.leak.src, Tx("Ett r\232r har spruckit p\214 {0}", fl(S.leak.src)), S.t - S.leak.t0 < 1);
		else if (!S.leak.shut && jan) add("leak", 80, TG_PERSON, jan->id, Tx("{0} springer till huvudkranen", jan->name), 0);
		else add("leak", 50, TG_VANING, lo < V_FLOORS ? lo : S.leak.src, Tx("Det droppar fortfarande"), 0);
	}
	/* Hiss-O-Matic */
	if (S.crash.finns)
	{
		if (S.t - S.crash.t0 < 10) add("crash", 84, TG_VANING, V_CONTROL, Tx("Hiss-O-Matic har kraschat"), S.t - S.crash.t0 < 1);
		else if (S.crash.ph == KR_BOOT) add("crash", 70, TG_VANING, V_CONTROL, Tx("Hiss-O-Matic startar om"), 0);
		else for (i = 0; i < HISSAR; i++)
		{
			Hiss *e = &S.elevators[i];
			if (e->npass > 2 && e->mode == M_NORMAL) { add("crash", 56, TG_HISS, e->id, Tx("{0} stannar p\214 varje v\214ning", e->name), 0); break; }
		}
	}
	/* tåget i tunneln */
	if (S.tunnel.finns)
	{
		if (S.tunnel.ph == TU_STUCK) add("tunnel", S.t - S.tunnel.t0 < 8 ? 82 : 58, TG_VANING, V_STATION, Tx("Perrongen fylls \320 t\214get st\214r i tunneln"), S.t - S.tunnel.t0 < 1);
		else add("tunnel", 78, TG_VANING, V_STATION, Tx("T\214get rullar in \320 \212ntligen"), 0);
	}
	/* paniken */
	if (S.panic.finns && S.panic.ph == PN_ON) add("panic", S.panic.onT < 8 ? 90 : 66, TG_HISS, S.panic.car, Tx("Panik i {0}", S.elevators[S.panic.car].name), S.panic.onT < 1);
	else if (S.panic.finns && S.panic.ph == PN_RIDE) add("panic", 60, TG_HISS, S.panic.car, Tx("{0} stannar \232verallt", S.elevators[S.panic.car].name), 0);
	/* firmafesten */
	if (S.party.finns && S.party.ph == PF_ON)
	{
		Person *cake = personById(S.party.cake);
		if (S.t - S.party.t0 < 6) add("party", 72, TG_VANING, S.party.f, Tx("Firmafest hos {0}", vaningsdata[S.party.f].namn), S.t - S.party.t0 < 1);
		else if (cake && cake->cargo.kind && (cake->state == P_RIDE || cake->state == P_WAIT)) add("party", 60, TG_PERSON, cake->id, Tx("T\214rtan \212r p\214 v\212g"), 0);
		else add("party", 50, TG_VANING, S.party.f, Tx("Fest p\214 {0}", fl(S.party.f)), 0);
	}
	/* rulltrappan */
	if (S.rulltrappa.finns && S.rulltrappa.ph == RT_STOPP)
	{
		if (S.t - S.rulltrappa.t0 < 8) add("rulltrappa", 80, TG_VANING, V_LOBBY, Tx("Rulltrappan tv\212rstannar"), S.t - S.rulltrappa.t0 < 1);
		else add("rulltrappa", S.rulltrappa.mode == RT_WALK && onEscalator(0) >= 3 ? 64 : 48, TG_VANING, V_LOBBY,
			S.rulltrappa.mode == RT_CLOSE ? Tx("Rulltrappan \212r avsp\212rrad") : Tx("Folk g\214r i rulltrappan"), 0);
	}
}

/* ---------- hissarna ---------- */
static void carShots(int lowering)
{
	int k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		int n = e->npass;
		if (rescues[k].finns && S.t - rescues[k].seenT > 1) rescues[k].finns = 0;
		if (rescues[k].finns) rescues[k].seenT = S.t;
		if (e->mode == M_RESCUE)
		{
			if (!rescues[k].finns || DEF(rescues[k].t1))
			{
				rescues[k].finns = 1; rescues[k].t0 = S.t; rescues[k].floor = e->rescueTarget; rescues[k].t1 = UNDEF; rescues[k].seenT = S.t;
			}
			add(K("rescue", k), 96, TG_HISS, k, e->rs == RS_OPEN ? Tx("D\232rrarna i {0} g\214r upp \320 {1} kliver ut", e->name, taltext(n))
				: Tx("{0} n\232ds\212nks till {1} \341 {2} inst\212ngda", e->name, fl(e->rescueTarget), taltext(n)), S.t - rescues[k].t0 < 1);
		}
		else if (rescues[k].finns)
		{
			if (!DEF(rescues[k].t1)) rescues[k].t1 = S.t;
			if (S.t - rescues[k].t1 < RESCUE_AFTER && !lowering) add(K("rescue", k), 90, TG_HISS, k, Tx("Ute ur {0} p\214 {1}", e->name, fl(rescues[k].floor)), 0);
			else rescues[k].finns = 0;
		}
		if (!S.power && n && e->mode != M_RESCUE) add(K("dark", k), 70 + n, TG_HISS, k, Tx("Fast i {0}", e->name), 0);
		if (e->snapNext && e->mode == M_NORMAL)
		{
			if (e->state == H_MOVING) add(K("snap", k), 95, TG_HISS, k, Tx("{0} k\232r \320 linorna h\214ller inte l\212nge", e->name), 1);
			else add(K("snapwait", k), 30, TG_HISS, k, Tx("Linorna i {0} fransar sig", e->name), 0);
		}
		if (e->mode == M_SNAPPED)
		{
			int ph = e->snap.ph, now = ph == SN_FALL || (ph == SN_TRAPPED && S.t - e->snap.caughtT < 2);
			add(K("snap", k), ph == SN_EVAC ? 92 : now ? 99 : 96, TG_HISS, k,
				ph == SN_EVAC ? Tx("Utrymning ur {0}", e->name) : ph == SN_FALL ? Tx("{0} faller!", e->name) : now ? Tx("F\214ngapparaten tog i {0}", e->name) : Tx("Linbrott i {0}", e->name), now);
		}
		else if (e->mode == M_BROKEN && e->hasFault && e->fault.cable && e->techId != SAKNAS) add(K("cable", k), 22, TG_HISS, k, Tx("Linbyte i {0}", e->name), 0);
		if (e->mode == M_BROKEN && n && !(e->hasFault && e->fault.pano)) add(K("broken", k), 70, TG_HISS, k, Tx("{0} har stannat", e->name), 0);
		if (e->hot) add(K("hot", k), 45, TG_HISS, k, Tx("{0} \212r \232verhettad", e->name), 0);
		if (e->overloadFlash > 1) add(K("over", k), 50, TG_HISS, k, Tx("\205verlast i {0}", e->name), 0);
		if (S.storm.finns && e->facade) add("storm", 55, TG_HISS, k, Tx("{0} i stormen", e->name), 0);
		if (moveOn() && e->freight) add("move", 35, TG_HISS, k, Tx("Flyttgubbarna"), 0);
		if (e->mode == M_SERVICE) add(K("svc", k), 12, TG_HISS, k, Tx("Service p\214 {0}", e->name), 0);
		if (n >= 4 && fabs(e->v) > 0.5) add(K("full", k), 14 + n * 1.5, TG_HISS, k, Tx("{0} med {1} pers", e->name, taltext(n)), 0);
	}
}

/* ---------- allt som är värt att titta på just nu ---------- */
int heli_lage(void);
int ambulans_regi(int *f, const char **namn);
int crew_postvaning(int crewId);
int crewAlarm(void);
int liftLoadItem(void);
int trainHere(void);
int liv_truck(double *x, int *state);
void gondol_info(double *y, int *crew, int *scrub);

/* en text med liten (gemen) respektive stor första bokstav, Mac Roman (toLowerCase och cap i JS) */
static const char *gemen(const char *s)
{
	static char b[2][96];
	static int k;
	char *d = b[k = !k];
	int i;
	for (i = 0; s && s[i] && i < 95; i++)
	{
		unsigned char c = (unsigned char)s[i];
		d[i] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c == 0x81 ? 0x8C : c == 0x80 ? 0x8A : c == 0x85 ? 0x9A : c);
	}
	d[i] = 0;
	return d;
}
static const char *mobelnamn(const char *s)
{
	static char b[64];
	int n = 0, i;
	for (i = 0; s[i] && n < 63; i++) { if (s[i] == '(' && s[i + 1] == '!' && s[i + 2] == ')') { i += 2; continue; } b[n++] = s[i]; }
	while (n > 0 && b[n - 1] == ' ') n--;
	b[n] = 0;
	if (b[0] >= 'a' && b[0] <= 'z') b[0] = (char)(b[0] - 32);
	else if ((unsigned char)b[0] == 0x8C) b[0] = (char)0x81; else if ((unsigned char)b[0] == 0x8A) b[0] = (char)0x80; else if ((unsigned char)b[0] == 0x9A) b[0] = (char)0x85;
	return b;
}
#define BUS_NAME "Stadsturen"
/* Stadsturen: bussen, guiden och gruppen på takterrassen (shots i director.js, efter chefens beslut) */
static void tourShots(void)
{
	if (S.tour.finns)
	{
		Person *gd = personById(S.tour.guide);
		if (S.tour.ph == TB_IN) add("bus", 62, TG_GATAN, 0, Tx("{0} kommer", BUS_NAME), 0);
		else if (S.tour.ph == TB_OUT)
		{
			char utan[24];
			if (S.tour.nmissed) sprintf(utan, " utan %d", S.tour.nmissed); else utan[0] = 0;
			add("bus", 56, TG_GATAN, 0, Tx("{0} \214ker{1}", BUS_NAME, utan), 0);
		}
		else if (S.tour.ph == TB_BACK && S.tour.honked)
			add("bus", 66, TG_GATAN, 0, Tx("{0} tutar \320 {1} \212r inte ombord", BUS_NAME, taltext(S.tour.n0 - S.tour.nlost - S.tour.aboard)), 0);
		if (gd && gd->guide && !gd->dead && gd->state != P_OFFICE && visible(gd)) add("guide", 46, TG_PERSON, gd->id, Tx("{0} leder {1}", name1(gd), BUS_NAME), 0);
		if (S.tour.ph == TB_AT && S.tour.si < S.tour.nstops && S.tour.stops[S.tour.si] == V_ROOF && V_ROOF >= 0)
			add("tourRoof", 36, TG_VANING, V_ROOF, Tx("{0} p\214 takterrassen", BUS_NAME), 0);
	}
}
/* ambulansen och helikoptern */
static void besokShots(void)
{
	int i, f;
	const char *namn;
	if (ambulans_regi(&f, &namn))
	{
		Person *amb = 0;
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (!p->medic || p->dead || !visible(p)) continue;
			if (p->cargo.kind == LAST_BAR || p->cargo.kind == LAST_BARP) { amb = p; break; }
			if (!amb) amb = p;
		}
		if (amb) add("medic", 90, TG_PERSON, amb->id, Tx("Ambulansen"), 0);
		else add("medicF", 80, TG_VANING, f, Tx("{0} har svimmat", namn), 0);
	}
	if (heli_lage() && V_ROOF >= 0)
	{
		if (heli_lage() == 2) add("heliP", 14, TG_VANING, V_ROOF, Tx("Helikoptern v\212ntar p\214 taket"), 0);
		else add("heli", 75, TG_VANING, V_ROOF, heli_lage() == 1 ? Tx("Helikoptern landar") : Tx("Helikoptern lyfter"), 0);
	}
}

static void shots(void)
{
	int i, k, lowering = 0, ute = 0, ko[V_FLOORS], nmov = 0, mov[HISSAR];
	nT = 0;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_RESCUE) lowering = 1;
	warnShots();
	/* driftchefen fattar ett beslut: kontrollrummet en stund (utom medan en hiss nödsänks) */
	if (S.chiefOn && chef_say.dec && S.t < chef_say.until && S.t - chef_say.t0 < 3 && !lowering)
		add("chief", 88, TG_VANING, V_CONTROL, Tx("{0}: {1}", chef_say_vem(), T_str(&chef_say.text)), S.t - chef_say.t0 < 1);
	tourShots();
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_ASSEMBLY) ute++;
	if (ute >= 4) add("assembly", 40 + (ute < 20 ? ute : 20), TG_VANING, V_LOBBY, Tx("{0} p\214 \214tersamlingsplatsen", taltext(ute)), 0);
	if (S.storm.finns && DEF(S.storm.struck) && S.t - S.storm.struck < 3) add("strike", 97, TG_VANING, V_ROOF, Tx("Blixten sl\214r ner!"), 1);
	if (DEF(S.powerBack) && S.t - S.powerBack < 4) add("relight", 66, TG_VANING, V_LOBBY, Tx("Str\232mmen \212r tillbaka"), 0);
	besokShots();
	fireShots();
	incShots();
	/* personalen: arbetsledaren från hissjouren, fikat i personalrummet */
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead) continue;
		if (p->role == ROLL_ARBETSLEDARE && visible(p)) { add(K("crew", p->id), 38, TG_PERSON, p->id, Tx("{0} fr\214n hissjouren", p->name), 0); continue; }
		if (p->crewId < 0) continue;
		{
			int moving = p->state != P_OFFICE && visible(p), pf = crew_postvaning(p->crewId);
			if (moving && p->goal == pf && crewAlarm() && personal[p->crewId].urgent) add(K("crew", p->id), 64, TG_PERSON, p->id, Tx("{0} skyndar tillbaka till kontrollrummet", p->name), 0);
			else if (moving && p->leaving) add(K("crew", p->id), 30, TG_PERSON, p->id, Tx("{0} {1} g\214r hem \320 passet \212r slut", "", p->name), 0);
			else if (moving && p->onBreak) add(K("crew", p->id), 22, TG_PERSON, p->id, Tx("{0}: {1}", p->name, gemen(p->breakWhy ? oversatt(p->breakWhy) : "")), 0);
			else if (p->state == P_OFFICE && p->onBreak && p->floor == V_BREAK && V_BREAK >= 0) add(K("brk", p->id), 24, TG_VANING, V_BREAK, Tx("{0} fikar i personalrummet", p->name), 0);
		}
	}
	if (S.techCall.finns && S.t < S.techCall.until)
	{
		Person *t = personById(S.techCall.by);
		if (t) add("call", 82, t->state == P_RIDE && t->car ? TG_HISS : TG_VANING, t->state == P_RIDE && t->car ? t->car->id : t->floor, Tx("{0} ringer hissjouren", name1(t)), 0);
	}
	carShots(lowering);
	if (trainHere() && V_STATION >= 0) add("train", 48, TG_VANING, V_STATION, Tx("T\214get kommer"), 0);
	{
		double x; int st;
		if (liv_truck(&x, &st) && V_DOCK >= 0) add("truck", 28, TG_VANING, V_DOCK, Tx("Leveransbilen"), 0);
	}
	{
		double gy; int crew, scrub;
		gondol_info(&gy, &crew, &scrub);
		if (scrub && crew && !S.fire.finns)
		{
			double since = tid - cleanerShown, s = 20 + since / 3;
			add("cleaner", (s < 60 ? s : 60) + (S.storm.finns ? 10 : 0), TG_PUTSARE, 0, S.storm.finns ? Tx("Putsaren i bl\214sten") : Tx("F\232nsterputsaren"), 0);
		}
	}
	/* hissbalken: möbeln som hänger utanför fasaden, och panoramahissen när den kör flyttlasset */
	{
		double by; int aktiv; const char *mn;
		if (moveOn() && balk_regi(&by, &aktiv, &mn)) add("hoist", 78, TG_BALK, 0, Tx("{0} i hissbalken", mn ? mobelnamn(oversatt(mn)) : "Flyttlasset"), 0);
		if (liftLoadItem() >= 0) for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_LIFT) add("liftload", 40, TG_HISS, k, Tx("Flyttlass i {0}", S.elevators[k].name), 0);
	}
	/* folket: repliker, VIP, sura, stamgäster och köer */
	memset(ko, 0, sizeof(ko));
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead) continue;
		if (p->sayText && DEF(p->sayUntil) && p->sayUntil > S.t + 1 && visible(p)) add(K("say", p->id), 52, TG_PERSON, p->id, Tx("{0}", name1(p)), 0);
		if (p->vip && p->state != P_OFFICE && visible(p)) add(K("vip", p->id), 40, TG_PERSON, p->id, Tx("{0} (VIP)", name1(p)), 0);
		if (p->state == P_WAIT)
		{
			if (p->floor >= 0 && p->floor < V_FLOORS) ko[p->floor]++;
			if (p->mood >= 2) { double s = 22 + p->waited / 4; add(K("sur", p->id), s < 45 ? s : 45, TG_PERSON, p->id, Tx("{0} har v\212ntat {1} s", name1(p), taltext(jsround(p->waited))), 0); }
		}
		if (p->cast >= 0 && p->state != P_OFFICE && visible(p)) add(K("cast", p->id), 18, TG_PERSON, p->id, Tx("{0}", name1(p)), 0);
	}
	for (i = 0; i < V_FLOORS; i++) if (ko[i] >= 5) add(K("q", i), 16 + ko[i], TG_VANING, i, Tx("{0} v\212ntar p\214 {1}", taltext(ko[i]), fl(i)), 0);
	add("lobby", 6, TG_VANING, V_LOBBY, Tx("Entr\216n"), 0);
	for (k = 0; k < HISSAR; k++) if (fabs(S.elevators[k].v) > 0.5) mov[nmov++] = k;
	if (nmov) { k = mov[(int)floor(vrand(0, nmov))]; add(K("ride", k), 8, TG_HISS, k, Tx("{0}", S.elevators[k].name), 0); }
}

/* ---------- poängen ---------- */
static double seenOf(const char *key) { int i; for (i = 0; i < nseen; i++) if (!strcmp(seen[i].nyckel, key)) return seen[i].v; return 0; }
static void seenAdd(const char *key, double v)
{
	int i;
	for (i = 0; i < nseen; i++) if (!strcmp(seen[i].nyckel, key)) { seen[i].v += v; return; }
	if (nseen < 64) { strcpy(seen[nseen].nyckel, key); seen[nseen].v = v; nseen++; }
}
static double rate(const Tagning *s, int current)
{
	int i, at = -1;
	double bored = seenOf(s->nyckel) * BORED;
	if (!current) for (i = 0; i < nrecent; i++) if (!strcmp(recent[i], s->nyckel)) { at = i; break; }
	if (bored > s->score * 0.6) bored = s->score * 0.6;
	return s->score - bored - (at < 0 ? 0 : (MEMORY - at) * 6) + vrand(0, 6);
}
static int sammaTagning(const Tagning *a, const Tagning *b) { return !strcmp(a->nyckel, b->nyckel); }
static const Tagning *hitta(const Tagning *s)
{
	int i;
	for (i = 0; i < nT; i++) if (sammaTagning(&T[i], s) && T[i].sort == s->sort && T[i].id == s->id) return &T[i];
	for (i = 0; i < nT; i++) if (sammaTagning(&T[i], s)) return &T[i];
	return 0;
}

/* var tagningen är (världens y), 0 om den inte går att visa längre */
static int shotY(const Tagning *s, double *y)
{
	if (s->sort == TG_VANING) return folj_y(-1, -1, (int)s->id, y);
	if (s->sort == TG_GATAN) { *y = K_GROUND_Y - 24; return 1; }
	if (s->sort == TG_BALK) { int aktiv; const char *n; balk_regi(y, &aktiv, &n); return aktiv; }
	if (s->sort == TG_PUTSARE) { double gy; int crew, scrub; gondol_info(&gy, &crew, &scrub); *y = gy - 30; return crew || (S.gondola.finns && S.gondola.ph == GO_STUCK); }
	if (s->sort == TG_HISS) return s->id >= 0 && s->id < HISSAR && folj_y((int)s->id, -1, -1, y);
	{
		Person *p = personById(s->id);
		if (!p || !visible(p)) return 0;
		return folj_y(-1, s->id, -1, y);
	}
}

/* ---------- varje bildruta ---------- */
static double klippT = -1e9;
void regi_borja(void) { nu.nyckel[0] = 0; }

void regi_tick(double dt, int paus)
{
	int i, urgent = 0, gone, done;
	double age, y, kf, curV = -1e300, bv = -1e300, uv = -1e300, vals[MAXT];
	const Tagning *cur = 0, *best = 0, *ub = 0;
	int harY;
	if (dt > 0.25) dt = 0.25;
	tid += dt;
	if (S.day != lastDay) { lastDay = S.day; nu.nyckel[0] = 0; memset(rescues, 0, sizeof(rescues)); }
	if (!paus)
	{
		int j = 0;
		kf = exp(-dt / FORGET);
		for (i = 0; i < nseen; i++) if (seen[i].v * kf >= 0.5) { seen[j] = seen[i]; seen[j].v *= kf; j++; }
		nseen = j;
		if (nu.nyckel[0]) seenAdd(nu.nyckel, dt);
	}
	age = nu.nyckel[0] ? tid - nu.t0 : 1e9;
	harY = nu.nyckel[0] && shotY(&nu, &y);
	if (paus) nT = 0; else shots();
	if (nu.nyckel[0]) cur = hitta(&nu);
	for (i = 0; i < nT; i++)
		if (T[i].urgent && (!nu.nyckel[0] || (!sammaTagning(&T[i], &nu) && !(cur && cur->urgent)))) urgent = 1;
	gone = nu.nyckel[0] && !cur && (nu.sort == TG_VANING || nu.sort == TG_GATAN) && age > GONE_HOLD;
	if (!paus && (!harY || age > MIN_HOLD || urgent || gone))
	{
		for (i = 0; i < nT; i++) { vals[i] = rate(&T[i], 0); if (vals[i] > bv) { bv = vals[i]; best = &T[i]; } }
		if (cur) curV = rate(cur, 1);
		done = !harY || age > HOLD || !cur;
		if (urgent && best && !best->urgent && !done && !(bv > curV + CUT_OVER))
		{
			for (i = 0; i < nT; i++) if (T[i].urgent && (!nu.nyckel[0] || !sammaTagning(&T[i], &nu)) && vals[i] > uv) { uv = vals[i]; ub = &T[i]; }
			if (ub) { best = ub; bv = uv; }
		}
		if (best && (!nu.nyckel[0] || !sammaTagning(best, &nu)) && (done || (urgent && best->urgent) || bv > curV + CUT_OVER))
		{
			if (!strcmp(nu.nyckel, "cleaner")) cleanerShown = tid;
			nu = *best; nu.t0 = tid; klippT = tid;
			for (i = (nrecent < MEMORY ? nrecent : MEMORY - 1); i > 0; i--) strcpy(recent[i], recent[i - 1]);
			strcpy(recent[0], best->nyckel);
			if (nrecent < MEMORY) nrecent++;
			cur = best;
		}
	}
	/* tagningen följer med: texten och var det händer */
	if (nu.nyckel[0] && cur && cur != &nu) { double t0 = nu.t0; nu = *cur; nu.t0 = t0; }
	if (glesnar() >= 0) nu.why = Tx("{0} med {1} pers", S.elevators[nu.id].name, taltext(S.elevators[nu.id].npass));
}

int regi_y(double *y) { return nu.nyckel[0] && shotY(&nu, y); }
const Tagning *regi_tagning(void) { return nu.nyckel[0] ? &nu : 0; }
/* tagningens text som den visas: utan mellanslaget först, där JS har en ikon (C har inga emoji) */
const char *regi_visar(const Tagning *t)
{
	const char *s = T_str(&t->why);
	while (*s == ' ') s++;
	return s;
}
int regi_klipp(void) { return tid - klippT < 1.2; }

/* de brådskande tagningarna när regissören senast vilade (resume i director.js) */
static char calm[16][16];
static int ncalm = -1;
static double calmAt;
int regi_tillbaka(double fri, int foljer, int paus)
{
	int i, j, ny = 0, was = ncalm;
	char now[16][16];
	int nnow = 0;
	if (!regi_pa) return 0;
	if (foljer) { ncalm = -1; return 0; }
	if (paus) return 0;
	if (fri >= AUTO_IDLE) { ncalm = -1; return 1; }
	if (tid < calmAt) return 0;
	calmAt = tid + 0.25;
	shots();
	for (i = 0; i < nT && nnow < 16; i++) if (T[i].urgent) strcpy(now[nnow++], T[i].nyckel);
	for (i = 0; i < nnow && was >= 0; i++)
	{
		int fanns = 0;
		for (j = 0; j < was; j++) if (!strcmp(calm[j], now[i])) fanns = 1;
		if (!fanns) ny = 1;
	}
	memcpy(calm, now, sizeof(now)); ncalm = nnow;
	if (was >= 0 && fri > 2 && ny) { ncalm = -1; return 1; }
	return 0;
}

/* ---------- slowmotion (slowmo i director.js) ----------
 * I de dramatiska ögonblicken – fritt fall, fångapparaten, blixten, branden bryter ut – går uppspelningen
 * långsammare en kort stund. Bara uppspelningen: samma dygn, samma steg. */
#define SLOW_IN 4.0
#define SLOW_OUT 1.2
static double slow = 1;
static double slowTarget(int paus)
{
	double m = 1;
	int k;
	if (paus) return 1;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		if (e->mode != M_SNAPPED) continue;
		if (e->snap.ph == SN_FALL) { if (m > 0.25) m = 0.25; }
		else if (e->snap.ph == SN_TRAPPED && S.t - e->snap.caughtT < 0.6) { if (m > 0.35) m = 0.35; }
	}
	if (S.storm.finns && DEF(S.storm.struck) && S.t - S.storm.struck < 1.5 && m > 0.3) m = 0.3;
	if (S.fire.finns && S.t - S.fire.t0 < 2.5 && m > 0.4) m = 0.4;
	return m;
}
double regi_slowmo(double dt, int paus)
{
	double want = slowTarget(paus), rate = want < slow ? SLOW_IN : SLOW_OUT, d = want - slow, steg = rate * dt;
	slow += d > 0 ? (d < steg ? d : steg) : (-d < steg ? d : -steg);
	return slow;
}

/* ---------- bildproducenten (crewNow i director.js) ---------- */
/* bevakaren som har passet (crewOnDuty): byter skift med driftchefen, men vid skiftbytet är det den som faktiskt
 * sitter vid skärmen */
static int producent(void)
{
	int i, n = 0, p[2] = { -1, -1 }, sched;
	for (i = 0; i < PERSONAL && n < 2; i++) if (personal[i].post == POST_PRODUCER) p[n++] = i;
	if (n < 2) return p[0];
	sched = hour() >= personal[p[1]].from ? p[1] : p[0];
	if (atPostPublic(crewPersonPublic(sched))) return sched;
	for (i = 0; i < 2; i++) if (atPostPublic(crewPersonPublic(p[i]))) return p[i];
	return sched;
}
const char *regi_vem(void) { int i = producent(); return i >= 0 ? personal[i].namn : "Ludde"; }
/* är bevakaren borta från skärmen (rast, på väg)? då sköter kameran sig själv (awayFromDesk) */
static Person *borta(void)
{
	int i = producent();
	Person *p = i >= 0 ? crewPersonPublic(i) : 0;
	return p && !atPostPublic(p) ? p : 0;
}
/* den fullsatta hissen som glesnar medan kameran följer den: antalet, eller -1 om tagningen inte är en sådan */
static int glesnar(void) { return !strncmp(nu.nyckel, "full", 4) && nu.sort == TG_HISS ? S.elevators[nu.id].npass : -1; }

static const struct { const char *nyckel; const char *t[4]; } THOUGHTS[] = {
	{ "warn", { "N\214got \212r p\214 g\214ng \320 b\212st att vara d\212r f\232rst.", "Den d\212r siffran gillar jag inte\311", "Kaffet f\214r v\212nta." } },
	{ "chief", { "Chefen best\212mmer \320 jag visar varf\232r.", "Nu blir det beslut i kontrollrummet.", "Chefen har den d\212r blicken igen." } },
	{ "fire", { "Brand! Alla sk\212rmar p\214 det h\212r.", "H\214ll kameran stilla, h\214ll kameran stilla\311", "Det h\212r ska med i kv\212llsnyheterna." } },
	{ "ff", { "D\212r kommer brandk\214ren \320 snyggt jobbat.", "F\232ljer brandm\212nnen hela v\212gen upp." } },
	{ "assembly", { "Alla ute? R\212knar huvuden\311", "Fullt p\214 \214tersamlingsplatsen." } },
	{ "strike", { "Oj! Det sm\212llde i hela huset.", "Blixten \320 s\214g ni det?!" } },
	{ "relight", { "Ljuset \212r tillbaka. Puh.", "V\214ning f\232r v\214ning t\212nds det igen." } },
	{ "medic", { "Ambulansen \320 fri v\212g, tack.", "H\214ller VIP-l\214set under uppsikt." } },
	{ "medicF", { "N\214gon har svimmat \320 ambulansen \212r larmad.", "Hj\212lpen \212r p\214 v\212g." } },
	{ "heli", { "Helikoptern! Alltid lika m\212ktigt.", "Vem kommer med helikopter en vardag?" } },
	{ "heliP", { "Helikoptern st\214r och v\212ntar p\214 sin VIP.", "Piloten l\212ser tidningen i cockpit." } },
	{ "crew", { "Kollegorna i farten.", "D\212r g\214r en av v\214ra egna." } },
	{ "brk", { "Fika i personalrummet \320 det unnar jag dem.", "N\214gon har tagit sista kanelbullen." } },
	{ "call", { "Teknikern ringer jouren \320 det blir en l\214ng dag.", "Hissjouren igen\311" } },
	{ "dark", { "De sitter i m\232rkret. Stackars dem.", "Kommer reservkraften snart?" } },
	{ "rescue", { "Krypfart p\214 reservkraft \320 sakta men s\212kert.", "Snart ute nu, h\214ll ut!", "D\212r g\214r d\232rrarna upp. Puh." } },
	{ "snap", { "Linbrott! F\214ngapparaten m\214ste h\214lla\311", "Jag v\214gar knappt titta.", "Ut genom takluckan \320 f\232rsiktigt nu." } },
	{ "snapwait", { "Det knarrar i linorna\311 jag h\214ller ett \232ga p\214 den.", "Den d\212r hissen skulle jag inte \214ka med just nu." } },
	{ "cable", { "Linbyte. Det h\212r tar timmar.", "Teknikern har det tungt i schaktet." } },
	{ "broken", { "Hissen st\214r still \320 folk sitter fast.", "Kom igen, teknikern\311" } },
	{ "hot", { "Motorn \212r het. Chefen borde kolla fl\212kten.", "Det luktar br\212nd broms h\212rifr\214n." } },
	{ "leak", { "Det forsar! Var \212r Bosse?", "Halt som en skridskobana d\212r nere.", "N\214gon borde ta fram hinkarna." } },
	{ "dog", { "Pudeln \212r snabbare \212n alla vi andra.", "VOFF! D\212r \214kte hon igen.", "N\214gon borde ta med en korv." } },
	{ "gondola", { "Hasse h\212nger kvar d\212r uppe\311 han vinkar!", "Det d\212r \212r ingen plats att fastna p\214.", "Veva, Bosse, veva!" } },
	{ "pano", { "Fast p\214 fasaden \320 med utsikt, i alla fall.", "Firas ner? Jag skulle aldrig v\214ga.", "Sakta, sakta\311", "Det h\212r blir tv." } },
	{ "over", { "\205verlast! N\214gon f\214r ta n\212sta.", "Summern tjuter \320 det \212r alltid n\214gon med en kartong." } },
	{ "storm", { "Panoramahissen svajar i bl\214sten.", "Inte f\232r de h\232jdr\212dda i dag." } },
	{ "move", { "Flyttgubbarna \320 bara de inte repar d\232rren.", "Soffan g\214r aldrig in. Den g\214r aldrig in." } },
	{ "svc", { "Nattservice. Lugnt och sk\232nt.", "Teknikern sm\232rjer och skruvar." } },
	{ "full", { "Fullsatt hiss \320 tr\214ngt d\212r inne.", "Sardinburk p\214 v\212g {dir}." } },
	{ "train", { "Nu v\212ller de in fr\214n perrongen.", "Tunnelbanan i tid, f\232r en g\214ngs skull." } },
	{ "truck", { "Leveransbilen vid lastkajen.", "Paket till hela huset igen." } },
	{ "cleaner", { "F\232nsterputsaren \320 han \212r min favorit.", "Lite lugn och ro d\212r ute p\214 fasaden." } },
	{ "hoist", { "M\232beln dinglar utanf\232r fasaden\311", "F\232rsiktigt med balken nu!" } },
	{ "liftload", { "Flyttlasset \214ker panoramahissen.", "Lastl\212ge \320 inga turister i den hissen nu." } },
	{ "say", { "Vad s\212ger hen nu d\214?", "Den h\212r vill jag h\232ra.", "Stamg\212sterna \212r b\212st." } },
	{ "vip", { "VIP p\214 v\212g \320 l\214set \212r p\214.", "N\214gon viktig. Se upptagen ut." } },
	{ "sur", { "Den d\212r har v\212ntat l\212nge. Inte bra.", "Sur min. Smart borde skicka en hiss." } },
	{ "cast", { "D\212r \212r ju en stamg\212st!", "K\212nner igen den d\212r." } },
	{ "q", { "K\232! Var \212r hissarna?", "Det klumpar ihop sig h\212r." } },
	{ "lobby", { "Lugnt i entr\216n.", "Inget s\212rskilt h\212nder \320 fint." } },
	{ "ride", { "Jag f\232ljer en hiss en stund.", "Bara rutin." } },
	{ 0, { 0 } }
};
static char tankeKey[24];
static const char *tankeNu = "";
const char *regi_tanke(void)
{
	char key[24], bas[16];
	int i, n;
	static char b[120];
	Person *bo;
	if (!nu.nyckel[0]) return oversatt("Sk\212rmarna, sk\212rmarna\311");
	n = glesnar();
	if (n >= 0 && n < 4) return oversatt(n == 0 ? "Tom nu \320 alla klev av." : n == 1 ? "Nu \212r det bara en kvar d\212r inne." : "Det glesnade fort.");
	if ((bo = borta()) != 0)
	{
		if (bo->onBreak && bo->breakWhy) { snprintf(b, sizeof(b), "(%s)", oversatt(bo->breakWhy)); return b; }
		return oversatt("(p\214 v\212g tillbaka till sk\212rmen)");
	}
	sprintf(key, "%.15s|%ld", nu.nyckel, (long)(nu.t0 * 10));
	if (strcmp(key, tankeKey))
	{
		strcpy(tankeKey, key);
		strcpy(bas, nu.nyckel);
		for (n = (int)strlen(bas); n > 0 && bas[n - 1] >= '0' && bas[n - 1] <= '9'; n--) bas[n - 1] = 0;
		tankeNu = "Hm, vad \212r det d\212r?";
		for (i = 0; THOUGHTS[i].nyckel; i++)
			if (!strcmp(THOUGHTS[i].nyckel, bas))
			{
				int m = 0;
				while (m < 4 && THOUGHTS[i].t[m]) m++;
				tankeNu = THOUGHTS[i].t[(int)floor(vrand(0, m))];
				break;
			}
	}
	{
		const char *s = oversatt(tankeNu), *d = strstr(s, "{dir}");
		if (d && nu.sort == TG_HISS)
		{
			snprintf(b, sizeof(b), "%.*s%s%s", (int)(d - s), s, oversatt(S.elevators[nu.id].dir < 0 ? "ned\214t" : "upp\214t"), d + 5);
			return b;
		}
		return s;
	}
}
const char *regi_gor(void)
{
	static Text t;
	Person *bo;
	if (!nu.nyckel[0]) return oversatt("Letar efter n\214got att visa");
	if (glesnar() < 0 || glesnar() >= 4)
		if ((bo = borta()) != 0) return oversatt(bo->onBreak ? "p\214 rast \320 kameran sk\232ter sig sj\212lv" : "borta fr\214n sk\212rmen \320 kameran sk\232ter sig sj\212lv");
	if (nu.sort == TG_HISS) t = Tx("F\232ljer hiss {0}", S.elevators[nu.id].name);
	else if (nu.sort == TG_PERSON) { Person *p = personById(nu.id); t = Tx("F\232ljer {0}", p ? name1(p) : "n\214gon"); }
	else if (nu.sort == TG_VANING) t = Tx("Visar v\214ning {0}", fl((int)nu.id));
	else if (nu.sort == TG_PUTSARE) t = Tx("Zoomar in p\214 fasaden");
	else if (nu.sort == TG_BALK) t = Tx("F\232ljer hissbalken");
	else t = Tx("Visar v\214ning {0}", fl(V_LOBBY));
	return T_str(&t);
}
