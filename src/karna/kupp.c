/*
 * Kuppen på 5:an (heist.js): ett rånargäng backar in vid lastkajen, tar driftcentralen och kapar hissarna (alla
 * utom varuhissen, som gänget själva åker), borrar i valvet och håller gisslan i Sky Café. Den som blev över (en
 * boende, en tekniker …) smyger i trapporna, slår av strömmen till borren och signalerar till polisen från taket.
 * Polisens insatsledare väntar ut dem och går in via garaget. Gänget flyr den väg som inte är spärrad eller grips.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

static Strom *KU_;                        /* stream('kuppen') */
void kupp_init(void) { if (!KU_) KU_ = strom("kuppen"); }

#define POLICE_S 30.0
#define STORM_S 190.0
#define DRILL_S 270.0
#define DRILL_PAUSE 75.0
#define SIGNAL_S 55.0
#define HEIST_MAX 720.0
#define FLEE_MAX 240.0
#define HERO_WORK 10.0
#define GOLD 412

enum { J_LEDARE, J_BORR, J_VAKT, J_BIL };
static const struct { const char *name; int job; const char *task; } GANG[5] = {
	{ "Ronny", J_LEDARE, "H\214ller driftcentralen \320 \042ingen r\232r hissarna!\042" }, { "Roger", J_BORR, "Borrar i valvet" },
	{ "Tompa", J_BORR, "H\214ller i borren och svettas" }, { "Benke", J_VAKT, "Vaktar gisslan i Sky Caf\216" }, { "Jojje", J_BIL, "Sitter i sk\214pbilen med motorn ig\214ng" } };
static const unsigned long SKIN[5] = { 0xf6c48f, 0xffdbb8, 0xd9a066, 0xe0ac7a, 0xffe4c8 };
enum { R_VAN, R_HELI, R_TRAIN };

static int floorWithTag(unsigned long tag)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & tag) return f;
	return -1;
}
#define BANK floorWithTag(TAG_BANK)
static int elecFloor(void) { return BANK - 1 > V_LOBBY ? BANK - 1 : BANK + 1; }
static int routeFloor(int r) { return r == R_VAN ? V_DOCK : r == R_HELI ? (V_ROOF >= 0 ? V_ROOF : V_TOP) : V_STATION; }

static void sag(Person *p, const char *t) { if (p) speak(p, t); }
Person *crewPersonPublic(int i);
static const char *const ROUTE_NAMN[3] = { "sk\214pbilen vid lastkajen", "en helikopter p\214 taket", "tunnelbanan" };
static const char *utfall;   /* hur det slutade (caught/escaped), till sammanfattningen */
int heistOn(void) { return S.heist.finns && S.heist.ph != KU_DONE; }
int heistTied(void) { return S.heist.finns && S.heist.tied; }
int heistVanAtDock(void) { return S.heist.finns && S.heist.van != KV_GONE; }

static int gangList(Person **ut)
{
	int i, n = 0;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->robber && !S.people[i]->dead) ut[n++] = S.people[i];
	return n;
}
static int gangIndex(Person *p)
{
	int i;
	for (i = 0; i < 5; i++) if (strcmp(GANG[i].name, p->name) == 0) return i;
	return -1;
}
static int jobOf(Person *p) { int i = gangIndex(p); return GANG[i < 0 ? 0 : i].job; }
static Person *robber(int job)
{
	Person *g[16];
	int n = gangList(g), i;
	for (i = 0; i < n; i++) { int k = gangIndex(g[i]); if (g[i]->task && k >= 0 && GANG[k].job == job) return g[i]; }
	return 0;
}
static int there(Person *p, int f) { return p->floor == f && p->state == P_OFFICE; }
static int postOf(int job) { return job == J_LEDARE ? V_CONTROL : job == J_BORR ? BANK : job == J_VAKT ? V_CAFE : V_DOCK; }

int heistPossible(void)
{
	double x; int st;
	return BANK >= 0 && V_DOCK >= 0 && V_CAFE >= 0 && V_CONTROL >= 0 && !S.heist.finns && !S.fire.finns && S.power && !liv_truck(&x, &st) && !moveOn();
}

/* framkallad men lastkajen var upptagen: gänget väntar runt hörnet sedan S.t (S.heistWait; -1 = null) */
static double vantar = -1;
int heist_vantar(void) { return vantar >= 0 && !S.heist.finns; }
/* vad gänget väntar på när kuppen är framkallad men inte kan börja ("" = den kan börja) – hela bisatser (heistBlock) */
const char *heistBlock(void)
{
	double x; int st;
	if (S.fire.finns) return "tills branden \212r sl\212ckt";
	if (!S.power) return "tills str\232mmen \212r tillbaka";
	if (liv_truck(&x, &st)) return "tills leveransbilen har k\232rt fr\214n lastkajen";
	if (moveOn()) return "tills flyttbilen har k\232rt fr\214n lastkajen";
	return "";
}
int startHeist(int warned);
/* spelaren framkallar kuppen: börjar direkt, eller väntar gänget runt hörnet tills lastkajen är ledig (orderHeist) */
int orderHeist(void)
{
	if (S.heist.finns || vantar >= 0) return 0;
	if (startHeist(0)) return 1;
	if (!heistBlock()[0]) return 0;
	vantar = S.t;
	logg(LOGG_ALERT, -1, -1, "En sk\214pbil fr\214n {0} k\232r runt kvarteret \320 g\212nget v\212ntar {1}", "Fasad & F\232nster AB", heistBlock());
	return 1;
}
int startHeist(int warned)
{
	if (!heistPossible()) return 0;
	vantar = -1;
	memset(&S.heist, 0, sizeof(S.heist)); utfall = 0;
	S.heist.finns = 1; S.heist.ph = KU_IN; S.heist.t0 = S.t; S.heist.van = KV_IN; S.heist.vanX = warned ? 70 : -260;
	S.heist.hero = -1; S.heist.gold = GOLD; S.heist.route = -1; S.heist.fleeF = -1; S.heist.idFrom = S.nextId;
	S.heist.plan = KP_GARAGE; S.heist.trainStop = 0;
	logg(LOGG_ALERT, -1, -1, "En sk\214pbil fr\214n {0} backar in vid lastkajen \320 fem m\212n i overall kliver ur", "Fasad & F\232nster AB");
	incidentStarted(V_DOCK);
	return 1;
}

static void spawnGang(void)
{
	int i;
	for (i = 0; i < 5; i++)
	{
		Person *p = makePersonBlank(SORT_STAFF, V_DOCK, 150 + i * 16);
		p->name = GANG[i].name; p->kg = 88; p->fit = 0.6; p->speedMul = 1.05; p->walkPhase = i * 1.7; p->depth = -2 - i;
		p->patience = 10; p->space = 9; p->polite = 0;
		memset(&p->look, 0, sizeof(p->look));
		p->look.skin = SKIN[i]; p->look.shirt = p->look.pants = 0x5b6b3a; p->look.hairC = 0x1b1033; p->look.tieC = 0xffe14d;
		p->look.stripe = 1; p->look.acc = 4;
		p->role = ROLL_RANARE; p->robber = 1; p->exitFloor = V_DOCK; p->task = GANG[i].task;
		p->title = GANG[i].job == J_LEDARE ? "R\214nare (ledaren)" : GANG[i].job == J_BORR ? "R\214nare (borrar)" : GANG[i].job == J_VAKT ? "R\214nare (vaktar gisslan)" : "R\214nare (chauff\232r)";
		if (GANG[i].job == J_BORR) { p->cargo.kind = LAST_VERKTYGSLADA; p->cargo.kg = 14; last_namn(p, "borrmaskin"); }
		folk_add(p);
		S.heist.gang[S.heist.ngang++] = p->id;
		setTrip(p, postOf(GANG[i].job), GANG[i].task, 0);
		pev(p, "Kliver ur sk\214pbilen vid lastkajen \341 {0}", GANG[i].task);
	}
	sag(robber(J_LEDARE), "Okej grabbar \320 precis som vi \232vade. Varuhissen!");
}

/* vad en rånare bestämmer i ett rum: heistTick flyttar gänget, här står man kvar */
void robberNext(Person *p, Nasta *n)
{
	NASTA_INGEN(n);
	if (!S.heist.finns || S.heist.ph == KU_DONE)
	{
		n->ok = 1; n->why = p->caught ? "Gripen \320 leds ut till polisbilen" : "H\212rifr\214n \320 fort!"; n->leaving = 1;
		n->f = p->caught ? V_LOBBY : p->exitFloor;
	}
}
const Plats *heistSpot(Person *p, int f)
{
	int j = jobOf(p), i = gangIndex(p);
	double x = K_DOOR_X + (j == J_BORR && f == BANK ? 22 + i * 22 : j == J_LEDARE && f == V_CONTROL ? 70 : j == J_VAKT && f == V_CAFE ? 30
		: j == J_BIL && f == V_DOCK ? 120 : 40 + i * 18);
	folk_egen(p, x, PLATS_STAND, j == J_BORR ? -1 : 1, SYNS_HALL);
	return folk_desc(p, p->caught ? "Gripen \320 v\212ntar p\214 polisen" : f == postOf(j) ? GANG[i < 0 ? 0 : i].task : "Smyger med bytet");
}

static void hijack(int on) { int k; for (k = 0; k < HISSAR; k++) if (!S.elevators[k].freight) S.elevators[k].hijack = (char)on; }
static int eligible(Person *p)
{
	return !p->dead && (p->kind == SORT_EMP || p->kind == SORT_VIS) && !p->role && !p->vip && !p->guest && !p->touring && !p->robber && !p->hero
		&& !p->leaving && p->state != P_AWAY && p->state != P_INCAR && p->state != P_PLATFORM && p->state != P_ASSEMBLY;
}
static void roundUp(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		double t;
		if (!eligible(p) || p->hostage) continue;
		p->hostage = 1; S.heist.hostages++;
		pev(p, "R\201N! R\214narna samlar alla i Sky Caf\216");
		t = 0.3 + (p->id % 9) * 0.2;
		if (p->state == P_OFFICE && t < p->timer) p->timer = t;
	}
}
/* gisslan: till Sky Café och stanna där (0 = som vanligt) */
int hostageNext(Person *p, Nasta *n)
{
	if (!heistOn()) { p->hostage = 0; return 0; }
	NASTA_INGEN(n);
	if (p->floor == V_CAFE) return 1;
	n->ok = 1; n->f = V_CAFE; n->why = "R\214narna samlar alla i Sky Caf\216"; n->leaving = 0;
	return 1;
}
static void newcomers(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->id < S.heist.idFrom || p->hostage || !eligible(p) || p->trips > 0) continue;
		if (!S.heist.police) { p->hostage = 1; S.heist.hostages++; pev(p, "R\201N! R\214narna samlar alla i Sky Caf\216"); continue; }
		if (p->state != P_TOQUEUE && p->state != P_WAIT) continue;
		setTrip(p, p->exitFloor, "Polisen har sp\212rrat av huset \320 v\212nder", 1);
		pev(p, "Polisen har sp\212rrat av \320 kommer tillbaka en annan dag");
	}
}

/* ---------- hjälten: den som rånarna missade ---------- */
static Person *pickHero(void)
{
	int i;
	Person *best = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->kind == SORT_RES && p->state == P_OFFICE && p->floor == p->home && !p->sleeping && !p->dead) return p;
	}
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role == ROLL_HISSTEKNIKER && p->job == SAKNAS && p->state == P_OFFICE && !p->dead) return p;
	}
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role == ROLL_VAKTARE && p->state == P_OFFICE && !p->dead) return p;
	}
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (!eligible(p) || p->state != P_OFFICE || p->floor == V_CAFE || p->floor == BANK || p->floor == V_CONTROL) continue;
		if (!best || p->floor > best->floor || (p->floor == best->floor && p->id < best->id)) best = p;
	}
	return best;
}
/* hjälten (och gästen, på rundvisningen) går dit – bara trapporna, hissarna är kapade */
#define STEPS 18
static void heroGo(Person *p, int f, const char *why)
{
	Person *mates[2];
	int n = 1, i;
	if (inFireZone(f)) return;
	mates[0] = p;
	if (visning_host() == p->id) { Person *g = personById(visning_guest()); if (g) mates[n++] = g; }
	for (i = 0; i < n; i++)
	{
		Person *q = mates[i];
		if (q->state != P_OFFICE || q->floor == f) continue;
		if (q == p) S.heist.steps += abs(f - q->floor) * STEPS;
		q->x = q->spot ? q->spot->x : q->x;
		releaseSpot(q);
		setTrip(q, f, why, 0);
		if (q->state == P_TOQUEUE) toStairs(q, why);
	}
}
static void heroTick(void)
{
	Person *p = personById(S.heist.hero);
	const char *winded;
	if (!p) return;
	winded = S.heist.steps > 300 ? " (fl\214sar)" : "";
	if (S.heist.heroStep == 1)
	{
		heroGo(p, elecFloor(), "Smyger i trappan till elcentralen");
		if (there(p, elecFloor())) { S.heist.heroStep = 2; S.heist.heroT = S.t + HERO_WORK; speak_v(p, "Puh{0}\311 h\212r \212r elcentralen. Vilken s\212kring \212r borren?", winded); }
	}
	else if (S.heist.heroStep == 2 && S.t >= S.heist.heroT)
	{
		S.heist.drillOff = S.t + DRILL_PAUSE; S.heist.heroStep = 3; sag(p, "S\212kring 5B \320 borta! Nu f\214r de v\212nta.");
		visning_tell(p->id, Tx("S\212kring 5B \320 d\212r! Nu tystnar borren p\214 {0}:an en stund. N\212sta: upp p\214 taket, s\214 polisen ser oss.", vaning_et(BANK)));
		logg(LOGG_ALERT, -1, p->id, "{0} sl\214r av str\232mmen till borren i elcentralen p\214 {1} \320 borren tystnar", pnamn(p), vaning_et(elecFloor()));
	}
	else if (S.heist.heroStep == 3)
	{
		int top = V_ROOF >= 0 ? V_ROOF : V_TOP;
		heroGo(p, top, "Smyger upp till taket \320 ska signalera till polisen");
		if (there(p, top)) { S.heist.heroStep = 4; S.heist.heroT = S.t + HERO_WORK; speak_v2(p, "{0} trappsteg{1}\311 Ficklampan \320 kort, kort, kort, l\214ng!", taltext(S.heist.steps), winded); }
	}
	else if (S.heist.heroStep == 4 && S.t >= S.heist.heroT)
	{
		S.heist.heroStep = 5; S.heist.signal = 1;
		if (S.heist.police) S.heist.stormAt = S.t + 15 > S.heist.stormAt - SIGNAL_S ? S.t + 15 : S.heist.stormAt - SIGNAL_S;
		sag(p, "De blinkar tillbaka! De har sett oss!");
		visning_tell(p->id, Tx("De blinkar tillbaka fr\214n gatan \320 polisen vet var r\214narna \212r. Nu v\212ntar vi h\212r uppe, d\212r ingen letar."));
		logg(LOGG_ALERT, -1, p->id, "{0} signalerar med ficklampan fr\214n taket \320 insatsstyrkan vet var g\212nget \212r", pnamn(p));
	}
}

/* ---------- förloppet ---------- */
static void hold(void)
{
	Person *h;
	S.heist.ph = KU_HOLD; S.heist.holdT = S.t; S.heist.tied = 1;
	hijack(1);
	h = pickHero();
	if (h) h->hero = 1;
	roundUp();
	logg(LOGG_ALERT, -1, -1, "R\201N! G\212nget har tagit driftcentralen \320 hissarna \212r kapade, alla samlas i Sky Caf\216");
	notis(INC_HEIST, Tx("R\214n i Tornet"), Tx("Ett g\212ng fr\214n {0} har tagit driftcentralen och kapat hissarna. Alla som jobbar och \212r p\214 bes\232k samlas som gisslan i Sky Caf\216; de boende l\214ser in sig. Tv\214 av dem borrar i valvet p\214 {1}:an.",
		"Fasad & F\232nster AB", vaning_et(BANK)), BANK, -1);
	sag(robber(J_LEDARE), "Ingen r\232r sig \320 och ingen r\232r hissarna!");
	if (h)
	{
		S.heist.hero = h->id; S.heist.heroStep = 1;
		strncpy(S.heist.heroWho, h->name, sizeof(S.heist.heroWho) - 1); S.heist.heroWho[sizeof(S.heist.heroWho) - 1] = 0;
		if (visning_host() == h->id)
		{
			int k;
			visning_tell(h->id, Tx("Psst \320 r\214nare! De har tagit driftcentralen och kapat hissarna. Men mig har de missat, och dig. F\232lj med \320 jag kan trapporna i det h\212r huset utan och innan."));
			for (k = 0; k < PERSONAL; k++)
				if (!strcmp(personal[k].id, "kicki"))
				{
					Person *kk = crewPersonPublic(k);
					if (kk) speak_v(kk, "{0}?! Det \212r r\214nare h\212r! \311 Ja, jag sitter under disken.", h->name);
				}
		}
		else sag(h, "Vad var det d\212r? \311 R\214nare?! Inte i mitt hus.");
		logg(LOGG_ALERT, -1, h->id, "{0} blev \232ver \320 r\214narna missade hen", pnamn(h));
	}
}
static int blocked(int r)
{
	if (r == R_VAN) return S.heist.police && S.heist.plan == KP_GARAGE;
	if (r == R_HELI) return (S.heist.police && S.heist.plan == KP_TAK) || S.storm.finns;
	if (r == R_TRAIN) return S.heist.trainStop || !trainsRunningNow() || V_STATION < 0;
	return 1;
}
static void end(void);
static void caught(const char *how)
{
	Person *g[16];
	int n, i;
	if (S.heist.ph == KU_DONE) return;
	S.heist.caught = 1;
	n = gangList(g);
	for (i = 0; i < n; i++) { g[i]->caught = 1; g[i]->exitFloor = V_LOBBY; g[i]->cargo.kind = LAST_INGEN; g[i]->cargo.kg = 0; }
	S.heist.gold = GOLD;
	utfall = T_in(Tx("{0} Alla fem \212r gripna.", how));
	end();
}
static void flee(void)
{
	int open[3], no = 0, r, i, n;
	Person *g[16];
	S.heist.ph = KU_FLEE; S.heist.fleeT = S.t;
	for (r = 0; r < 3; r++) if (!blocked(r) && routeFloor(r) >= 0) open[no++] = r;
	if (!no) { caught("Valvet var \232ppet, men alla v\212gar ut var sp\212rrade \320 g\212nget gav upp."); return; }
	S.heist.route = no == 1 ? open[0] : open[s_pick(KU_, no)];
	S.heist.fleeF = routeFloor(S.heist.route);
	S.heist.gold = 0;
	{ Person *L = robber(J_LEDARE); if (L) speak_v(L, "Valvet \212r \232ppet! Ta guldet \320 vi drar med {0}!", ROUTE_NAMN[S.heist.route]); }
	logg(LOGG_ALERT, -1, -1, "Valvet \212r \232ppet! G\212nget tar {0} guldtackor och flyr mot {1} ({2})", taltext(GOLD), ROUTE_NAMN[S.heist.route], vaning_et(S.heist.fleeF));
	n = gangList(g);
	for (i = 0; i < n; i++) if (jobOf(g[i]) == J_BORR) { g[i]->cargo.kind = LAST_GULD; g[i]->cargo.kg = 14; }   /* (guldtackorna ur valvet) */
}
static void escaped(void)
{
	Person *g[16];
	int n = gangList(g), i;
	for (i = 0; i < n; i++)
	{
		releaseSpot(g[i]);
		pev(g[i], "{0} \320 borta med guldet", S.heist.route == R_VAN ? "Hoppar in i sk\214pbilen" : S.heist.route == R_HELI ? "Kl\212ttrar in i helikoptern" : "Kliver p\214 tunnelbanan");
		g[i]->dead = 1;
	}
	if (S.heist.route == R_VAN) S.heist.van = KV_OUT;
	utfall = T_in(Tx("G\212nget kom undan med {0} och {1} guldtackor.", ROUTE_NAMN[S.heist.route], taltext(GOLD)));
	end();
}
static void end(void)
{
	Person *g[16];
	int n, i;
	S.heist.ph = KU_DONE; S.heist.tied = 0;
	hijack(0);
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->hostage) { double t = 0.5 + (p->id % 11) * 0.3; p->hostage = 0; if (p->state == P_OFFICE && t < p->timer) p->timer = t; }
		if (p->hero) p->hero = 0;
	}
	n = gangList(g);
	for (i = 0; i < n; i++)
		if (g[i]->state == P_OFFICE)
		{
			Nasta r;
			releaseSpot(g[i]);
			robberNext(g[i], &r);
			if (r.ok) setTrip(g[i], r.f, 0, r.leaving);
		}
	logg(LOGG_ALERT, -1, -1, S.heist.caught ? "Kuppen \212r \232ver \320 g\212nget \212r gripet" : "Kuppen \212r \232ver \320 g\212nget kom undan");
	incidentOverT(INC_HEIST, Tx(S.heist.caught ? "Kuppen p\214 5:an \320 gripna" : "Kuppen p\214 5:an \320 borta"),
		Tx("{0} Guldtackor kvar i valvet: {1} av {2}. {3} var gisslan i Sky Caf\216.{4}", utfall ? utfall : "", taltext(S.heist.gold), taltext(GOLD), taltext(S.heist.hostages),
		S.heist.heroWho[0] ? T_in(Tx(" {0} blev \232ver och sm\232g {1} trappsteg{2}{3}.", S.heist.heroWho, taltext(S.heist.steps), S.heist.heroStep >= 3 ? ", slog av str\232mmen till borren" : "",
			S.heist.signal ? " och signalerade till polisen fr\214n taket" : "")) : ""), BANK, -1);
}

static const char *const HOST[5] = { "Tror du de hinner till lunch?", "Kanelbullarna tar slut snart", "Det h\212r ska jag ber\212tta f\232r barnbarnen", "Han d\212r borta ser nerv\232s ut", "Undrar om banken \212r f\232rs\212krad" };
static const char *const VAKT[3] = { "Sitt still nu!", "Ingen tittar ut genom f\232nstret!", "\200r det kaffe d\212r? \311 Nej, sitt still!" };
static const char *const DJ[3] = { "Kanal 97 \320 live fr\214n Tornet: r\214nare i huset!", "Vi s\212nder direkt: polisen p\214 gatan!", "N\212sta l\214t till\212gnas gisslan p\214 6:an!" };
static void talk(void)
{
	int n = S.heist.talkN++, i, nh = 0;
	Person *host[MAXFOLK], *dj = 0, *guard = robber(J_VAKT);
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->hostage && p->floor == V_CAFE && p->state == P_OFFICE) host[nh++] = p;
		if (!dj && p->role == ROLL_NATTDJ && p->state == P_OFFICE) dj = p;
	}
	switch (n % 4)
	{
	case 0: if (nh) sag(host[n % nh], HOST[n % 5]); break;
	case 1: if (guard) sag(guard, VAKT[n % 3]); break;
	case 2: if (dj) sag(dj, DJ[n % 3]); break;
	case 3: if (S.heist.drill > 0 && S.heist.ph == KU_HOLD && robber(J_BORR)) { if (S.t < S.heist.drillOff) sag(robber(J_BORR), "Vem drog ur sladden?!"); else speak_v(robber(J_BORR), "{0} % \320 snart igenom!", taltext(jsround(S.heist.drill * 100))); } break;
	}
}

void heistTick(double dt)
{
	Person *g[16];
	int n, i;
	/* (framkallad medan lastkajen var upptagen: skåpbilen backar in så fort det går) */
	if (vantar >= 0 && !S.heist.finns && heistPossible()) startHeist(0);
	if (!S.heist.finns) return;
	if (S.heist.van == KV_IN)
	{
		S.heist.vanX = S.heist.vanX + 150 * dt < 70 ? S.heist.vanX + 150 * dt : 70;
		if (S.heist.vanX >= 70) { S.heist.van = KV_PARK; if (S.heist.ph == KU_IN && !S.heist.ngang) spawnGang(); }
	}
	else if (S.heist.van == KV_OUT) { S.heist.vanX -= 150 * dt; if (S.heist.vanX < -300) S.heist.van = KV_GONE; }
	if (S.heist.ph == KU_DONE)
	{
		if (!gangList(g)) { if (S.heist.van == KV_PARK) S.heist.van = KV_OUT; else if (S.heist.van != KV_IN) S.heist.finns = 0; }
		return;
	}
	n = gangList(g);
	for (i = 0; i < n; i++)
	{
		Person *p = g[i];
		int want;
		if (p->state != P_OFFICE) continue;
		want = S.heist.ph == KU_FLEE ? S.heist.fleeF : postOf(jobOf(p));
		if (p->floor != want) { int k = gangIndex(p); releaseSpot(p); setTrip(p, want, S.heist.ph == KU_FLEE ? "Flyr med guldet" : GANG[k >= 0 ? k : 0].task, 0); }
	}
	if (S.heist.ph == KU_IN)
	{
		Person *L = robber(J_LEDARE);
		if (L && there(L, V_CONTROL)) hold();
		else if (S.t - S.heist.t0 > 150 && S.heist.ngang) hold();
		return;
	}
	roundUp();
	newcomers();
	heroTick();
	if (!S.heist.police && S.t - S.heist.holdT >= POLICE_S)
	{
		S.heist.police = 1; S.heist.policeAt = S.t; S.heist.stormAt = S.t + STORM_S - (S.heist.signal ? SIGNAL_S : 0);
		logg(LOGG_ALERT, -1, -1, "Polisen \212r p\214 plats \320 gatan sp\212rras av");
		notis(NOTIS_INFO, Tx("Polisen \212r h\212r"), Tx("Polisen har sp\212rrat av gatan. Insatsledaren best\212mmer: klippa str\232mmen eller v\212nta, och var insatsstyrkan ska g\214 in."), V_LOBBY, -1);
	}
	S.heist.talkT -= dt;
	if (S.heist.talkT <= 0) { S.heist.talkT = 14; talk(); }
	if (S.heist.ph == KU_HOLD)
	{
		int drillers = 0;
		n = gangList(g);
		for (i = 0; i < n; i++) if (jobOf(g[i]) == J_BORR && there(g[i], BANK)) drillers++;
		if (!S.power && drillers) { double d = S.heist.drill + dt * drillers / 2.0 / (DRILL_S / 5); S.heist.drill = d < 1 ? d : 1; }
		else if (drillers && S.t >= S.heist.drillOff)
		{
			double d = S.heist.drill + dt * drillers / 2.0 / DRILL_S; S.heist.drill = d < 1 ? d : 1;
			if (floor(S.t * 0.7) != floor((S.t - dt) * 0.7)) fx(175, K_FLOOR_Y(BANK) - 40, "BRRRRR", 0xffd23f, 1, 12);
		}
		if (S.heist.drill >= 1) { flee(); return; }
	}
	if (S.heist.police && S.t >= S.heist.stormAt)
	{
		const char *via = S.heist.plan == KP_GARAGE ? "garaget" : "taket";
		caught(S.heist.ph == KU_HOLD ? T_in(Tx("Insatsstyrkan gick in via {0} och tog g\212nget innan valvet var \232ppet.", via))
			: T_in(Tx("Insatsstyrkan gick in via {0} och tog g\212nget p\214 v\212g ut.", via)));
		return;
	}
	if (S.t - S.heist.t0 > HEIST_MAX) { caught("G\212nget gav upp efter f\232rhandlingar med polisen."); return; }
	if (S.heist.ph == KU_FLEE)
	{
		int all = 1;
		if (blocked(S.heist.route)) { caught(T_in(Tx("Polisen v\212ntade vid {0}.", ROUTE_NAMN[S.heist.route]))); return; }
		n = gangList(g);
		for (i = 0; i < n; i++) if (!there(g[i], S.heist.fleeF)) all = 0;
		if (n && all) { escaped(); return; }
		if (S.t - S.heist.fleeT > FLEE_MAX) caught("G\212nget hann aldrig ut \320 polisen tog dem i trapphuset.");
	}
}
void heistReset(void) { S.heist.finns = 0; vantar = -1; }

/* polisens val (heistChoice): strömmen, var insatsstyrkan går in, tåget, eller gå in nu */
int heistChoice(int vad)
{
	if (!S.heist.finns || S.heist.ph == KU_DONE || S.heist.ph == KU_IN) return 0;
	switch (vad)
	{
	case KH_CUT: if (!S.outage.finns) startOutage(); logg(LOGG_ALERT, -1, -1, "Str\232mmen till Tornet klipps \320 valvets magnetl\214s sl\212pper!"); return 1;   /* (klipps strömmen släpper valvets magnetlås) */
	case KH_WAIT: return 1;
	case KH_GARAGE: S.heist.plan = KP_GARAGE; return 1;
	case KH_TAK: S.heist.plan = KP_TAK; return 1;
	case KH_STOP: S.heist.trainStop = 1; return 1;
	case KH_GO: S.heist.trainStop = 0; return 1;
	case KH_STORM: if (!S.heist.police) return 0; S.heist.stormAt = S.t; return 1;
	}
	return 0;
}
