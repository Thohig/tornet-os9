/*
 * Besöken (visits.js): flyttdagen och ambulansen. Ungefär vartannat dygn flyttar ett hushåll ut, med bärare,
 * en lastare vid flyttbilen, varuhissen i oberoende drift och hissbalken för de stora möblerna. Ungefär
 * vartannat dygn svimmar någon och ambulanspersonalen kommer med båren och får hissen med förtur.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "karna.h"
#include "drift.h"

int truckAtDock(void);     /* liv.c: leveransbilen står vid lastkajen */

static Strom *HA_;                        /* stream('händelser') */
void besok_init(void) { if (!HA_) HA_ = strom("h\344ndelser"); }

/* ---------- flyttdagen ---------- */
enum { ST_HOME, ST_PACKING, ST_CARRIED, ST_DOCK, ST_HATCH, ST_HOIST, ST_TERRACE, ST_LIFT, ST_TRUCK };
enum { MV_PLANNED, MV_ON, MV_DONE };
typedef struct { int key, size; double kg; char lang, pivoted, forceV; int st; } Lass;

static struct {
	int finns, floor, apt; long family[8]; int nfamily; double at; int smart;
	Lass items[32]; int nitems; int loads, done, truck; double loadT; int crew, hoist;
	int route;        /* spelarens vägval: MR_AUTO (låt styrningen planera), MR_VARU, MR_BALK */
	int blankets; double crewAt; int crewOut;
	int pivots, stuck, broken, scratches, hoisted, viaV; double indepSec, dockWait, budWait;
	int state; double t0, t1;
	int windChoice;   /* 0 = null, WIND_VARU, WIND_WAIT */
	int planSedd;     /* driftchefen har berättat planen */
	char who[24];     /* hushållet (bara texterna) */
	char noteDock, noteVan, noteWind, noteVdown;   /* (M.notes: sägs en gång per flytt) */
} M;
/* lassets namn (it.name) och med stor bokstav (cap) */
static const char *lassNamn(const Lass *it) { return bohag[it->key].namn; }
/* namnet utan (!) (name i hoistStatus) */
static const char *lassNamnKort(const Lass *it)
{
	static char b[4][48];
	static int k;
	char *d = b[k = (k + 1) & 3], *q;
	strncpy(d, lassNamn(it), 47); d[47] = 0;
	if ((q = strstr(d, "(!)")) != 0) memmove(q, q + 3, strlen(q + 3) + 1);
	return d;
}
static const char *Cap(const char *s)
{
	static char b[4][48];
	static int k;
	char *d = b[k = (k + 1) & 3];
	strncpy(d, s, 47); d[47] = 0;
	if (d[0] >= 'a' && d[0] <= 'z') d[0] = (char)(d[0] - 32);
	else if ((unsigned char)d[0] == 0x8C) d[0] = (char)0x81; else if ((unsigned char)d[0] == 0x8A) d[0] = (char)0x80; else if ((unsigned char)d[0] == 0x9A) d[0] = (char)0x85;
	return d;
}
/* lassets namn utan "(!)" (pianot): cap(it.name.replace('(!)', '').trim()) används bara i hissbalkens texter */
static const char *moveWho(void)
{
	Person *p = 0;
	int i;
	for (i = 0; i < M.nfamily && !p; i++) { Person *q = personById(M.family[i]); if (q && !q->child) p = q; }
	if (!p && M.nfamily) p = personById(M.family[0]);
	if (p && !M.who[0]) strncpy(M.who, p->name, sizeof(M.who) - 1);
	return M.who[0] ? M.who : "Ett hush\214ll";
}
int hoistHalt(void);

static int big(const Lass *it) { return it->size >= 2; }   /* L eller XL */

static Hiss *freightCar(void)
{
	int k;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].freight) return &S.elevators[k];
	return 0;
}

int moveOn(void) { return M.finns && M.state == MV_ON; }
int moveExists(void) { return M.finns; }
/* driftchefen (moveTick i chief.js): blåsten stoppar balken – lasset vid luckan går i varuhissen om den går */
void moveWindChief(void)
{
	int k, atHatch = 0;
	Hiss *V;
	if (!moveOn()) return;
	if (!M.planSedd && M.route == MR_AUTO && chef_fri("move"))
	{
		M.planSedd = 1;
		beslut_info("move", -1, -1, Tx("Flytten: v\212gen planeras m\232bel f\232r m\232bel"),
			M.hoist ? Tx("XL-m\232blerna tar hissbalken utanp\214, de stora n\212r det \212r k\232 till varuhissen \320 resten i {0}",
				oversatt(M.smart ? "varuhissen, som bara l\214ses f\232r de tunga lassen" : "varuhissen")) : Tx("allt g\214r i varuhissen"),
			Tx("Flyttdag \320 jag h\214ller koll p\214 varuhissen."));
	}
	if (M.windChoice || hoistHalt() != 3 || !chef_fri("move")) return;
	for (k = 0; k < M.nitems; k++) if (M.items[k].st == ST_HATCH) atHatch = 1;
	if (!atHatch) return;
	V = freightCar();
	setMoveWind(V && V->mode == M_NORMAL ? WIND_VARU : WIND_WAIT);
	if (M.windChoice == WIND_VARU) beslut("move", -1, -1, Tx("Lasset vid luckan g\214r i varuhissen"), Tx("bl\214sten stoppar hissbalken, men varuhissen g\214r"), Tx("Balken st\214r still \320 ta varuhissen!"));
	else beslut("move", -1, -1, Tx("Lasset vid luckan f\214r v\212nta"), Tx("bl\214sten stoppar balken och varuhissen g\214r inte"), Tx("Balken st\214r still \320 ta varuhissen!"));
}
/* en flyttgubbe som går (utrymd vid brand) lämnar det hen packade eller bar i lägenheten (leaveBuilding i life.js) */
void moverLeaves(Person *p)
{
	if (p->mover && p->item != SAKNAS && M.finns)
	{
		Lass *it = &M.items[p->item];
		if (it->st == ST_PACKING || it->st == ST_CARRIED) it->st = ST_HOME;
		p->item = SAKNAS;
	}
}
int moveBlanketsOn(void) { return moveOn() && M.blankets; }
int moveHoistDone(void) { return !M.finns || M.state == MV_DONE || !M.hoist; }

static int leftInFlat(void)
{
	int i;
	for (i = 0; i < M.nitems; i++) if (M.items[i].st == ST_HOME || M.items[i].st == ST_PACKING) return 1;
	return 0;
}
int moveNeedsRail(void)
{
	int i;
	if (!moveOn()) return 0;
	for (i = 0; i < M.nitems; i++) if (M.items[i].st == ST_HATCH || M.items[i].st == ST_HOIST) return 1;
	return 0;
}

static int hoistServes(int f) { return HAS_TOWER && (vaningsdata[f].tags & TAG_HATCH); }

static int bohagIndex(const char *id)
{
	int i;
	for (i = 0; i < BOHAG_ANTAL; i++) if (strcmp(bohag[i].id, id) == 0) return i;
	return -1;
}

static void addLass(int key)
{
	Lass *it = &M.items[M.nitems++];
	memset(it, 0, sizeof(*it));
	it->key = key; it->size = bohag[key].storlek; it->lang = bohag[key].lang; it->st = ST_HOME;
	it->kg = (double)jsround(s_rand(HA_, bohag[key].kg0, bohag[key].kg1));
}

static int familyHas(long id) { int i; for (i = 0; i < M.nfamily; i++) if (M.family[i] == id) return 1; return 0; }

static void planMove(int smart, double at)
{
	int homesF[8], homesA[8], nh = 0, f, apt, i, k, h, sang = bohagIndex("sang");
	int once[BOHAG_ANTAL];
	Person *mem[8];
	int nm = 0;
	for (f = 0; f < V_FLOORS; f++)
	{
		if (!(vaningsdata[f].tags & TAG_HOME)) continue;
		for (apt = 0; apt < 2; apt++)
		{
			int n = 0, cast = 0;
			for (i = 0; i < S.npeople; i++)
			{
				Person *p = S.people[i];
				if (p->kind == SORT_RES && p->home == f && p->apt == apt) { n++; if (p->cast >= 0) cast = 1; }
			}
			if (n && !cast) { homesF[nh] = f; homesA[nh] = apt; nh++; }
		}
	}
	M.finns = 0;
	if (!nh) return;
	h = (int)s_pick(HA_, nh);
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->kind == SORT_RES && p->home == homesF[h] && p->apt == homesA[h]) mem[nm++] = p;
	}
	M.nitems = 0;
	memset(once, 0, sizeof(once));
	for (i = 0; i < nm; i++)
	{
		for (k = 0; k < BOENDETYPER; k++)
		{
			int j;
			if (!mem[i]->rtype || strcmp(boendetyper[k].typ, mem[i]->rtype) != 0) continue;
			for (j = 0; boendetyper[k].mobler[j] >= 0; j++)
			{
				int key = boendetyper[k].mobler[j];
				if (key != sang && once[key]) continue;
				once[key] = 1; addLass(key);
			}
		}
	}
	for (i = 0; i < nm + 1; i++) addLass(bohagIndex("kartonger"));
	addLass(bohagIndex("lampor"));
	{
		Lass sm[32], st[32];
		long idx[32];
		int ns = 0, nb = 0;
		for (i = 0; i < M.nitems; i++) if (M.items[i].size == 0) sm[ns++] = M.items[i]; else { st[nb] = M.items[i]; idx[nb] = nb; nb++; }
		s_shuffle(HA_, idx, nb);
		M.nitems = 0;
		for (i = 0; i < ns; i++) M.items[M.nitems++] = sm[i];
		for (i = 0; i < nb; i++) M.items[M.nitems++] = st[idx[i]];
	}
	M.finns = 1; M.floor = homesF[h]; M.apt = homesA[h]; M.noteDock = M.noteVan = M.noteWind = M.noteVdown = 0;
	M.nfamily = nm; for (i = 0; i < nm; i++) M.family[i] = mem[i]->id;
	M.at = at; M.smart = smart; M.loads = M.nitems; M.done = 0; M.truck = 0; M.loadT = 0; M.windChoice = 0; M.planSedd = 0;
	M.crew = M.nitems > 9 ? 3 : 2; M.hoist = hoistServes(M.floor);
	M.route = MR_AUTO; M.blankets = 1; M.crewAt = 0; M.crewOut = 0;
	M.pivots = M.stuck = M.broken = M.scratches = M.hoisted = M.viaV = 0; M.indepSec = M.dockWait = M.budWait = 0;
	M.state = MV_PLANNED; M.t0 = M.t1 = 0; M.who[0] = 0;
}

/* (ett lass i hissbalken och panoramahissen, takskena.c) */
int moveItemAt(int st) { int i; if (!moveOn()) return -1; for (i = 0; i < M.nitems; i++) if (M.items[i].st == st) return i; return -1; }
int moveFloor(void) { return M.floor; }
void moveSetSt(int i, int st) { M.items[i].st = st; }
void moveHoisted(int i) { M.items[i].st = ST_TRUCK; M.truck++; M.done++; M.hoisted++; S.stats.moveLoads++; }
int moveStHatch(void) { return ST_HATCH; }
int moveStHoist(void) { return ST_HOIST; }
int moveStTerrace(void) { return ST_TERRACE; }
int moveStLift(void) { return ST_LIFT; }
double moveItemKg(int i) { return M.finns ? M.items[i].kg : 0; }
const char *moveItemNamn(int i) { return M.finns ? bohag[M.items[i].key].namn : 0; }
int moveTruckLoads(int *loads) { *loads = M.loads; return M.truck; }
int moveHoistOn(void) { return moveOn() && M.hoist; }   /* flytten pågår och tar hissbalken */
const char *moveItemFigur(int i) { return M.finns ? bohag[M.items[i].key].sprite : 0; }

static int freightQueue(void)
{
	int i, n = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->state == P_WAIT && !p->mover && !p->medic && p->cargo.kind && p->cargo.kg >= 22) n++;
	}
	return n;
}
static int vDown(Hiss *V) { return !V || V->mode != M_NORMAL || (outReason(V) && !V->indep && !V->liftWant); }

static int viaHoist(Lass *it)
{
	if (!M.hoist || it->forceV) return 0;
	if (vDown(freightCar())) return 1;
	/* spelarens vägval först, sedan styrningens plan */
	if (M.route == MR_VARU) return 0;
	if (M.route == MR_BALK) return big(it);
	if (it->size == 3) return 1;
	return M.smart && it->size == 2 && hoistHalt() != 3 && (freightQueue() >= 2 || hour() < 11.5);
}

/* spelarens val på flyttkortet (via act_flyttvag, act_filtar och act_blast) */
void setMoveRoute(int r)
{
	static const char *const TEXT[3] = { "styrningen planerar v\212gen f\232r varje m\232bel", "allt g\214r i varuhissen", "de stora m\232blerna g\214r utanp\214 med hissbalken" };
	if (!M.finns || M.state == MV_DONE || r < MR_AUTO || r > MR_BALK || M.route == r) return;
	M.route = r;
	logg(LOGG_ALERT, -1, -1, "Flytten: {0}", oversatt(TEXT[r]));
}
void setMoveBlankets(int on)
{
	if (!M.finns || M.state != MV_PLANNED || M.blankets == !!on) return;
	M.blankets = !!on;
	logg(LOGG_ALERT, -1, -1, on ? "Flytten: varuhissen kl\212s med skyddsfiltar (tar en stund i b\232rjan)" : "Flytten: inga skyddsfiltar \320 det g\214r fortare, men v\212ggarna kan f\214 sig en sm\212ll");
}
void setMoveWind(int c)
{
	if (!M.finns || M.state != MV_ON || (c != WIND_WAIT && c != WIND_VARU)) return;
	M.windChoice = c;
	logg(LOGG_ALERT, -1, -1, c == WIND_VARU ? "Flytten: det som st\214r vid lastluckan b\212rs ner i varuhissen i st\212llet" : "Flytten: m\232blerna vid lastluckan v\212ntar tills det mojnar");
}
/* vad flyttkortet visar för knappar (hud.js) */
void flytt_val(FlyttVal *v)
{
	int k;
	memset(v, 0, sizeof(*v));
	if (!M.finns) return;
	v->finns = 1; v->planerad = M.state == MV_PLANNED; v->pagar = M.state == MV_ON;
	v->route = M.route; v->hoist = M.hoist; v->blankets = M.blankets;
	if (v->pagar && hoistHalt() == 3) for (k = 0; k < M.nitems; k++) if (M.items[k].st == ST_HATCH) v->windy = 1;
	v->wind = M.windChoice ? M.windChoice : M.smart ? WIND_VARU : WIND_WAIT;
}

static void filtar(Person *p) { p->cargo.kind = LAST_FILTAR; p->cargo.kg = 8; }

static void spawnMover(int i, int loader)
{
	Person *p = makePerson(SORT_STAFF, V_DOCK, 120 + i * 24, 0);
	p->role = ROLL_FLYTTGUBBE; p->mover = 1; p->exitFloor = V_DOCK; p->loader = (char)loader; p->item = SAKNAS;
	filtar(p);
	p->look.shirt = 0xff8c42; p->look.tie = 0; p->look.acc = 0;
	if (loader) { p->task = "Lastar flyttbilen vid lastkajen"; p->goal = V_DOCK; p->dest = V_DOCK; p->state = P_OFFICE; p->timer = 1e9; strcpy(p->whyBuf, "Lastar flyttbilen"); p->why = p->whyBuf; }
	else
	{
		Text t = Tx("Lyft & B\212r: flyttar ut fr\214n {0}", vaning_et(M.floor));
		folk_task(p, T_in(Tx("B\212r ut bohaget fr\214n {0}", vaning_et(M.floor))));
		setTripDefault(p, M.floor, T_str(&t));
	}
	S.people[S.npeople++] = p;
	if (loader) pev(p, "\205ppnar flyttbilens bakd\232rrar vid lastkajen \320 tar emot det som b\212rs ner");
	else pev(p, "Kliver ur flyttbilen vid lastkajen \341 {0}", p->why ? p->why : "");
	logg(LOGG_PERSON, -1, p->id, "{0} (flyttgubbe) {1}", pnamn(p), loader ? "lastar flyttbilen vid lastkajen" : T_in(Tx("\214ker upp till {0}", vaning_et(M.floor))));
}

static int heavyOnWay(Hiss *V)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->mover && p->item != SAKNAS && big(&M.items[p->item])
			&& ((p->state == P_WAIT && p->floor != V_DOCK) || ((p->state == P_BOARDING || p->state == P_RIDE) && p->car == V))) return 1;
	}
	return 0;
}

static const double LOAD_T[4] = { 2, 3.5, 5.5, 7 };
static const double PACK_T[4][2] = { { 2, 4 }, { 4, 7 }, { 8, 14 }, { 10, 16 } };

static void moveTick(double dt)
{
	Hiss *V = freightCar();
	int i, k, n;
	Person *loader = 0;
	if (!M.finns) return;
	if (M.state == MV_PLANNED)
	{
		if (hour() < M.at || S.fire.finns) return;
		if (!V || V->mode != M_NORMAL || V->hold) { M.at += 0.25; return; }
		if (truckAtDock())
		{
			M.dockWait += dt;
			if (!M.noteDock) { M.noteDock = 1; logg(LOGG_ALERT, -1, -1, "Flyttbilen f\214r v\212nta p\214 gatan \320 leveransbilen st\214r vid lastkajen"); }
			return;
		}
		if (heistVanAtDock())   /* (kuppens skåpbil står vid kajen) */
		{
			M.dockWait += dt;
			if (!M.noteVan) { M.noteVan = 1; logg(LOGG_ALERT, -1, -1, "Flyttbilen f\214r v\212nta p\214 gatan \320 en sk\214pbil st\214r vid lastkajen"); }
			return;
		}
		M.state = MV_ON; M.t0 = S.t;
		M.crewAt = S.t + (M.blankets ? 10 : 0);
		logg(LOGG_ALERT, V->id, -1, "{0}{1}", T_in(Tx("Flyttdag: {0} flyttar fr\214n {1} \320 Flyttfirman Lyft & B\212r kommer med {2} man f\232r {3} lass", moveWho(), vaning_et(M.floor),
			taltext(M.crew + 1), taltext(M.loads))), M.blankets ? T_in(Tx(" \341 f\232rst kl\212s {0} med skyddsfiltar", V->name)) : "");
		spawnMover(M.crew, 1);
		if (M.hoist)
		{
			for (k = 0; k < PERSONAL; k++) if (strcmp(personal[k].id, "mona") == 0) spawnCrew(k, 0, V_DOCK);
		}
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (!familyHas(p->id) || p->dead) continue;
			p->moving = 1;
			if (p->state == P_AWAY && hour() + 0.3 < p->returnAt) p->returnAt = hour() + 0.3;
		}
		if (!M.smart || M.blankets) { V->indep = 1; V->parkTarget = SAKNAS; V->sleep = 0; releaseCallsWhy(V, M.blankets ? "kl\212s med skyddsfiltar (flyttdag)" : "g\214r i oberoende drift (flyttdag)"); }
		return;
	}
	if (M.state != MV_ON) return;
	if (!M.crewOut && S.t >= M.crewAt)
	{
		M.crewOut = 1;
		for (i = 0; i < M.crew; i++) spawnMover(i, 0);
	}
	for (k = 0; k < M.nitems; k++)
	{
		Lass *it = &M.items[k];
		int har = 0;
		if (it->st != ST_PACKING && it->st != ST_CARRIED) continue;
		for (i = 0; i < S.npeople; i++) if (S.people[i]->mover && S.people[i]->item == k) har = 1;
		if (!har) it->st = ST_HOME;
	}
	if (!S.fire.finns && M.crewOut)
	{
		int carriers = 0, loaders = 0, need = leftInFlat(), kvar = 0;
		for (k = 0; k < M.nitems; k++) { if (M.items[k].st == ST_CARRIED) need = 1; if (M.items[k].st != ST_TRUCK) kvar = 1; }
		for (i = 0; i < S.npeople; i++) if (S.people[i]->mover) { if (S.people[i]->loader) loaders++; else carriers++; }
		if (need && !carriers)
		{
			for (i = 0; i < M.crew; i++) spawnMover(i, 0);
			logg(LOGG_ALERT, V ? V->id : -1, -1, "Flyttgubbarna fr\214n Lyft & B\212r \212r tillbaka och forts\212tter flytten fr\214n {0}", vaning_et(M.floor));
		}
		if (!loaders && kvar) spawnMover(M.crew, 1);
	}
	/* blåsten stoppar hissbalken: det som står vid lastluckan väntar – eller bärs ner i varuhissen */
	if (hoistHalt() == 3)
	{
		int atHatch = 0, choice = M.windChoice ? M.windChoice : M.smart ? WIND_VARU : WIND_WAIT;
		char namn[120];
		namn[0] = 0;
		for (k = 0; k < M.nitems; k++)
			if (M.items[k].st == ST_HATCH)
			{
				if (atHatch) strncat(namn, " och ", sizeof(namn) - strlen(namn) - 1);
				strncat(namn, lassNamn(&M.items[k]), sizeof(namn) - strlen(namn) - 1);
				atHatch = 1;
			}
		if (atHatch && !M.noteWind) { M.noteWind = 1; logg(LOGG_ALERT, -1, -1, "Bl\214sten stoppar hissbalken \320 {0} st\214r vid lastluckan", namn); }
		if (atHatch && choice == WIND_VARU && !vDown(V))
		{
			for (k = 0; k < M.nitems; k++) if (M.items[k].st == ST_HATCH) { M.items[k].st = ST_HOME; M.items[k].forceV = 1; }
			logg(LOGG_MOVE, -1, -1, "Det som stod vid lastluckan b\212rs ner i varuhissen i st\212llet");
		}
	}
	if (vDown(V) && M.hoist && !M.noteVdown && V && V->mode != M_NORMAL)
	{
		M.noteVdown = 1;
		logg(LOGG_ALERT, V->id, -1, "{0} {1} \320 flyttgubbarna tar allt med hissbalken", V->name, outTextMode(V->mode) ? outTextMode(V->mode) : "g\214r inte");
	}
	if (V && !V->ffCar)
	{
		int want;
		if (!M.crewOut) want = M.blankets;
		else if (M.smart) want = heavyOnWay(V);
		else { want = 0; for (i = 0; i < S.npeople; i++) if (S.people[i]->mover && !S.people[i]->loader) want = 1; }
		if (want != V->indep)
		{
			V->indep = (char)want;
			if (want) { V->parkTarget = SAKNAS; V->sleep = 0; releaseCallsWhy(V, "g\214r i oberoende drift f\232r en stor m\232bel"); }
		}
	}
	if (V && V->indep) M.indepSec += dt;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role == ROLL_BUD && p->state == P_WAIT && S.t - p->waitStart > M.budWait) M.budWait = S.t - p->waitStart;
	}
	for (i = 0; i < S.npeople; i++) if (S.people[i]->mover && S.people[i]->loader) { loader = S.people[i]; break; }
	{
		int pile = -1;
		for (k = 0; k < M.nitems; k++) if (M.items[k].st == ST_DOCK) { pile = k; break; }
		if (loader && loader->state == P_OFFICE && loader->floor == V_DOCK && pile >= 0)
		{
			M.loadT += dt;
			if (M.loadT >= LOAD_T[M.items[pile].size])
			{
				M.loadT = 0; M.items[pile].st = ST_TRUCK; M.truck++;
				pev(loader, "Lastar in {0} i flyttbilen ({1}/{2})", lassNamn(&M.items[pile]), taltext(M.truck), taltext(M.loads));
			}
		}
	}
	if (loader && M.truck >= M.loads && loader->state == P_OFFICE && loader->timer > 1) loader->timer = 0.2;
	for (i = 0, n = 0; i < S.npeople; i++) if (S.people[i]->mover) n++;
	if (!n && M.crewOut)
	{
		M.state = MV_DONE; M.t1 = S.t;
		if (V) V->indep = 0;
		S.stats.moves++;
		{
			const char *sec = taltext(jsround(S.t - M.t0));
			dag_handelse(NOTIS_FLYTT, Tx("Flytten fr\214n {0} \212r klar", vaning_et(M.floor)), Tx("{0} flyttade: {1} lass p\214 {2} s{3}{4}{5}.", moveWho(), taltext(M.loads), sec,
				M.broken ? T_in(Tx(", {0} tappade", taltext(M.broken))) : "", !M.blankets && M.scratches ? T_in(Tx(", {0} repor utan filtar", taltext(M.scratches))) : "",
				M.pivots ? T_in(Tx(", {0} {1} fick v\212ndas i d\232rren", taltext(M.pivots), M.pivots == 1 ? "m\232bel" : "m\232bler")) : ""));
			logg(LOGG_ALERT, V ? V->id : -1, -1, "Flytten fr\214n {0} \212r klar \320 {1} lass p\214 {2} s{3} \341 {4} g\214r i vanlig trafik igen", vaning_et(M.floor), taltext(M.loads), sec,
				M.pivots ? T_in(Tx(" ({0} g\214nger fick en m\232bel v\212ndas i hissd\232rren)", taltext(M.pivots))) : "", V ? V->name : "varuhissen");
		}
	}
}

double moverTimer(Person *p)
{
	Lass *it = 0;
	int k;
	double t;
	if (p->loader) return 1e9;
	if (!M.finns || p->floor != M.floor) return s_rand(HA_, 1.5, 3);
	for (k = 0; k < M.nitems; k++) if (M.items[k].st == ST_HOME) { it = &M.items[k]; break; }
	if (!it) return 0.5;
	it->st = ST_PACKING; p->item = k;
	if (big(it))
	{
		if (!strcmp(bohag[it->key].id, "piano")) pev(p, "Sp\212nner fast pianot p\214 k\212rran \320 f\232rsiktigt!");
		else pev(p, "Skruvar is\212r {0}", lassNamn(it));
	}
	t = s_rand(HA_, PACK_T[it->size][0], PACK_T[it->size][1]);
	if (M.smart && M.route == MR_AUTO && it->size == 0 && freightQueue() >= 2) { t += 6; pev(p, "Packar en kartong till \320 buden st\214r i k\232 vid varuhissen"); }
	return t;
}

static void sattW(Nasta *n, int f, const char *why, int leaving) { n->ok = 1; n->f = f; n->why = why; n->leaving = leaving; }

static void moverNext(Person *p, Nasta *n)
{
	int i;
	if (!M.finns || M.state != MV_ON) { sattW(n, p->exitFloor, "Flytten \212r klar \320 \214ker hem", -1); return; }
	if (p->loader)
	{
		int carriers = 0;
		for (i = 0; i < S.npeople; i++) if (S.people[i]->mover && !S.people[i]->loader) carriers = 1;
		if (M.truck >= M.loads && !carriers) sattW(n, p->exitFloor, "Flyttbilen \212r full \320 k\232r iv\212g", -1); else sattW(n, V_DOCK, "Lastar flyttbilen", 0);
		return;
	}
	if (p->floor == V_DOCK)
	{
		if (p->item != SAKNAS)
		{
			Lass *it = &M.items[p->item];
			it->st = ST_DOCK; M.done++; M.viaV++; S.stats.moveLoads++; p->item = SAKNAS;
			pev(p, "St\212ller av {0} vid flyttbilen ({1}/{2})", lassNamn(it), taltext(M.done), taltext(M.loads));
			filtar(p);
			if (it->size <= 1 && s_rng(HA_) < 0.06)
			{
				M.broken++; fx(K_DOOR_X + 40, K_FLOOR_Y(V_DOCK) - 40, "KRASCH!", 0xff5d52, 1.6, 14);
				logg(LOGG_ALERT, -1, p->id, "KRASCH! {0} tappas vid flyttbilen \320 det klirrar", it->size == 0 ? "En flyttkartong" : Cap(lassNamn(it)));
				for (i = 0; i < S.npeople; i++)
					if (familyHas(S.people[i]->id) && !S.people[i]->dead)
					{
						if (it->size == 0) pev(S.people[i], "H\232rde du? Det var nog porslinet \311");
						else pev(S.people[i], "Nej! {0}!", Cap(lassNamn(it)));
					}
			}
		}
		if (!leftInFlat()) { sattW(n, p->exitFloor, "Allt \212r nerburet \320 \214ker hem", -1); return; }
		p->task = "H\212mtar n\212sta lass";
		sattW(n, M.floor, "H\212mtar n\212sta lass", -1);
		return;
	}
	if (p->floor == M.floor && p->item != SAKNAS)
	{
		Lass *it = &M.items[p->item];
		if (viaHoist(it))
		{
			Text t = Tx("St\212ller {0} vid lastluckan", lassNamn(it));
			it->st = ST_HATCH; p->item = SAKNAS;
			pev(p, "St\212ller {0} vid lastluckan \320 hissbalken tar den ner till terrassen", lassNamn(it));
			sattW(n, M.floor, T_str(&t), 0);
			return;
		}
		it->st = ST_CARRIED;
		p->cargo.kind = LAST_MOBEL; p->cargo.kg = it->kg; p->cargo.figur = bohag[it->key].sprite;
		last_namn(p, lassNamn(it));
		folk_task(p, T_in(Tx("B\212r {0}", lassNamn(it))));
		{ Text t = Tx("B\212r ner {0} till flyttbilen", lassNamn(it)); sattW(n, V_DOCK, T_str(&t), 0); }
		return;
	}
	sattW(n, V_DOCK, leftInFlat() ? "Tillbaka till flyttbilen" : "Inget mer att b\212ra \320 tillbaka till flyttbilen", 0);
}

int moveBoard(Hiss *e, Person *p)
{
	Lass *it;
	if (!M.finns || !p->mover || p->item == SAKNAS || !e->freight) return 0;
	it = &M.items[p->item];
	if (big(it) && !M.blankets && s_rng(HA_) < 0.35)
	{
		M.scratches++; e->wear += 0.03; fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 10, "SKRRT!", 0xffd23f, 1.2, 0);
		logg(LOGG_MOVE, e->id, p->id, "{0} skrapar i v\212ggen i {1} \320 inga skyddsfiltar", Cap(lassNamn(it)), e->name);
	}
	if (!it->lang || it->pivoted || s_rng(HA_) >= 0.45) return 0;
	it->pivoted = 1; M.pivots++;
	if (p->floor == M.floor && s_rng(HA_) < 0.3)
	{
		M.stuck++;
		if (M.hoist && M.route != MR_VARU && !it->forceV)
		{
			int i, k = 0, kvar = 0;
			for (i = 0; i < e->npass; i++) if (e->passengers[i] != p) e->passengers[k++] = e->passengers[i];
			e->npass = k;
			for (i = 0; i < e->npass; i++) if (posOf(e, e->passengers[i]->dest) == posOf(e, p->dest)) kvar = 1;
			if (!kvar) carCallsDelete(e, posOf(e, p->dest));
			p->car = 0; p->state = P_OFFICE; p->goal = M.floor; p->dest = M.floor; p->item = SAKNAS; filtar(p);
			it->st = ST_HATCH;
			p->timer = moverTimer(p);
			fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 26, "FAST!", 0xff5d52, 1.8, 14);
			pev(p, "{0} g\214r inte in i hissen hur vi \212n vrider \320 vi b\212r den till lastluckan, hissbalken f\214r ta den", Cap(lassNamn(it)));
			logg(LOGG_ALERT, e->id, p->id, "{0} fastnar helt i d\232rren till {1} \320 b\212rs tillbaka och tar hissbalken i st\212llet", Cap(lassNamn(it)), e->name);
			return 1;
		}
		{
			double x = e->dwell + s_rand(HA_, 10, 14);
			if (x > e->dwellNeed) e->dwellNeed = x;
		}
		if (!M.blankets) { M.scratches++; e->wear += 0.04; }
		fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 26, "TRYCK!", 0xff5d52, 2, 14);
		logg(LOGG_ALERT, e->id, p->id, "{0} fastnar helt i d\232rren till {1} \320 flyttgubbarna trycker in den med v\214ld", Cap(lassNamn(it)), e->name);
		return 0;
	}
	{
		double x = e->dwell + s_rand(HA_, 4, 7);
		if (x > e->dwellNeed) e->dwellNeed = x;
	}
	fx(shaftCX(e->id), K_FLOOR_Y(e->floor) - K_CAR_H - 26, "PIVOT!", 0xff8c42, 1.8, 14);
	pev(p, "{0} fastnar i d\232rren \320 PIVOT! PIVOT! (v\212nder och vrider)", Cap(lassNamn(it)));
	logg(LOGG_MOVE, e->id, p->id, "{0} fastnar i d\232rren till {1} \320 flyttgubbarna v\212nder och vrider", Cap(lassNamn(it)), e->name);
	return 0;
}

int movingResNext(Person *p, Nasta *n)
{
	if (!M.finns || M.state == MV_PLANNED) return 0;
	if (M.state == MV_ON && leftInFlat())
	{
		if (p->floor != p->home) { sattW(n, p->home, "Hem och packa \320 det \212r flyttdag!", -1); return 1; }
		if (s_rng(HA_) < 0.3)
		{
			static const char *const PACK[4] = { "Packar kartonger", "F\232rsiktigt med pianot!", "Var har vi lagt tejpen?", "Ser p\214 n\212r soffan b\212rs ut" };
			pev(p, PACK[s_pick(HA_, 4)]);
		}
		n->ok = 0;
		return 1;
	}
	p->movedOut = 1; p->sleeping = 0;
	sattW(n, p->exitFloor, "Flyttar! En sista blick p\214 den tomma l\212genheten \320 hejd\214 huset", -1);
	return 1;
}

/* ---------- ambulansen ---------- */
enum { AM_CALLED, AM_ONWAY, AM_TRANSPORT, AM_DONE };
static struct { int finns; long pid; int floor; double t0, crewAt; int state, taken; double t1; int car, held; double spotX; char pname[24]; } A;
/* ambulanspersonalen är i huset (skylten och blåljuset i entrén) */
int ambulans_syns(void) { return A.finns && A.state != AM_DONE && A.state != AM_CALLED; }
/* ambulansen för regissören: larmad och inte klar (S.medic.state !== 'done'), våningen och den som svimmade */
int ambulans_regi(int *f, const char **namn) { if (!A.finns || A.state == AM_DONE) return 0; *f = A.floor; *namn = A.pname; return 1; }
/* ambulansen är larmad (finns), när, vart och till vem (tidslinjen i panelen) */
int ambulans_larm(double *t0, int *f, const char **namn) { if (!A.finns) return 0; *t0 = A.t0; *f = A.floor; *namn = A.pname; return 1; }
static double medicAt;
static int harMedicAt;

static void spawnMedic(int i)
{
	Person *p = makePerson(SORT_STAFF, V_LOBBY, -30 - i * 22, 0);
	p->role = ROLL_AMBULANS; p->medic = 1; p->nearX = A.spotX + (i ? 22 : -22);
	if (i) { p->cargo.kind = LAST_VASKA; p->cargo.kg = 10; } else { p->cargo.kind = LAST_BAR; p->cargo.kg = 30; }
	p->look.shirt = 0x2ec4b6; p->look.pants = 0x2ec4b6; p->look.tie = 0; p->look.acc = 0;
	p->task = "Tar hand om patienten";
	{ Text t = Tx("Ambulans: akut till {0}", vaningsdata[A.floor].kort); setTripDefault(p, A.floor, T_str(&t)); }
	S.people[S.npeople++] = p;
	pev(p, "Springer in i entr\216n med {0} \341 {1}", i ? "akutv\212ska" : "b\214r", p->why ? p->why : "");
	logg(LOGG_PERSON, -1, p->id, "{0} (ambulanssjukv\214rdare) p\214 v\212g till {1}", pnamn(p), vaning_et(A.floor));
}

static int startMedical(void);
int medicalNow(void) { return startMedical(); }
int moveReady(void) { return !M.finns || M.state == MV_PLANNED; }
/* spelaren: flyttbilen kommer nu (en flytt per dygn) */
int moveNow(void)
{
	if (V_DOCK < 0) return 0;
	if (M.finns && M.state == MV_PLANNED) { if (hour() < M.at) M.at = hour(); return 1; }
	if (M.finns) return 0;
	planMove(costBased(), hour());
	if (M.finns) logg(LOGG_ALERT, -1, -1, "Flyttbilen sv\212nger in mot lastkajen \320 {0} flyttar i dag", moveWho());
	return M.finns;
}
static int startMedical(void)
{
	Person *ok[MAXFOLK], *gym[MAXFOLK], *p;
	int nok = 0, ng = 0, i, aerobic = -1, f;
	if (A.finns && A.state != AM_DONE) return 0;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & TAG_AEROBIC) { aerobic = f; break; }
	for (i = 0; i < S.npeople; i++)
	{
		Person *q = S.people[i];
		if (q->state == P_OFFICE && (q->kind == SORT_EMP || q->kind == SORT_VIS) && q->cast < 0 && !q->vip && !q->role && q->floor != V_LOBBY && !q->collapsed)
		{
			ok[nok++] = q;
			if (q->floor == aerobic) gym[ng++] = q;
		}
	}
	if (!nok) return 0;
	p = ng && s_rng(HA_) < 0.6 ? gym[s_pick(HA_, ng)] : ok[s_pick(HA_, nok)];
	p->collapsed = 1; p->timer = 1e9; p->mood = 1;
	A.finns = 1; A.pid = p->id; A.floor = p->floor; A.t0 = S.t; A.crewAt = S.t + s_rand(HA_, 6, 10); A.state = AM_CALLED;
	A.taken = 0; A.t1 = 0; A.car = SAKNAS; A.held = 0; A.spotX = p->spot ? p->spot->x : 300;
	strncpy(A.pname, p->name, sizeof(A.pname) - 1); A.pname[sizeof(A.pname) - 1] = 0;
	S.stats.medical++;
	pev(p, p->floor == aerobic ? "Svimmar mitt i passet! N\214gon ringer 112" : "M\214r d\214ligt och svimmar \320 n\214gon ringer 112");
	logg(LOGG_ALERT, -1, p->id, "{0} har svimmat p\214 {1} ({2}) \320 ambulans larmad", pnamn(p), vaningsdata[p->floor].kort, vaning_et(p->floor));
	return 1;
}

static int upstairs(Person *p)
{
	return p->floor == A.floor && p->state != P_RIDE && p->state != P_BOARDING && p->state != P_STAIRS && p->state != P_INSTAIRS;
}

static void holdClear(Hiss *e)
{
	int f = (int)jsround(e->pos), i, n = 0;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		int pf;
		if (prio(p)) continue;
		n++;
		pf = deckFloorPublic(e, p, f);
		if (p->dest != pf) { pev(p, "Ambulansen beh\232ver hiss {0} \320 jag kliver av h\212r p\214 {1} och tar en annan hiss", e->name, vaning_et(pf)); p->dest = pf; }
	}
	if (!n) return;
	logg(LOGG_ALERT, e->id, -1, "{0}: {1} passagerare kliver av p\214 {2} \320 hissen v\212ntar p\214 ambulansen", e->name, taltext(n), vaning_et(f));
	e->ncarCalls = 0;
	for (i = 0; i < e->npass; i++) carCallsAdd(e, posOf(e, e->passengers[i]->dest));
	if (e->state == H_DOORS && e->doorPhase == D_OPEN) unloadPublic(e, f);
}

static void holdTick(Person **crew, int nc)
{
	int i;
	Hiss *e;
	int gone = 1, out;
	if (A.car == SAKNAS && !A.held && (A.state == AM_ONWAY || A.state == AM_TRANSPORT))
	{
		for (i = 0; i < nc; i++)
		{
			Person *p = crew[i];
			if (upstairs(p) && p->offAt == A.floor && p->offCar != SAKNAS)
			{
				e = &S.elevators[p->offCar];
				if (e->mode == M_NORMAL && !outReason(e))
				{
					A.car = e->id; A.held = 1; e->medicHold = 1; e->parkTarget = SAKNAS;
					logg(LOGG_ALERT, e->id, -1, "{0} st\214r kvar p\214 {1} med ambulansens nyckel \320 v\212ntar p\214 personalen och b\214ren", e->name, vaning_et(A.floor));
					holdClear(e);
				}
				break;
			}
		}
	}
	if (A.car == SAKNAS) return;
	e = &S.elevators[A.car];
	for (i = 0; i < nc; i++) if (upstairs(crew[i])) gone = 0;
	out = !gone && outReason(e);
	if (!gone && !out) return;
	e->medicHold = 0; A.car = SAKNAS;
	if (out) logg(LOGG_ALERT, e->id, -1, "{0} kan inte v\212nta l\212ngre p\214 ambulansen \320 personalen f\214r en annan hiss med f\232rtur", e->name);
}

static void medicTick(void)
{
	Person *crew[8];
	int nc = 0, i;
	if (harMedicAt && !A.finns && hour() >= medicAt)
	{
		harMedicAt = 0;
		if (!S.fire.finns) startMedical();
	}
	if (!A.finns) return;
	if (A.state == AM_CALLED && S.t >= A.crewAt)
	{
		A.state = AM_ONWAY;
		for (i = 0; i < 2; i++) spawnMedic(i);
		logg(LOGG_ALERT, -1, -1, S.power ? "Ambulansen \212r framme vid entr\216n \320 personalen tar varuhissen med prioritet" : "Ambulansen \212r framme vid entr\216n \320 str\232mavbrott, personalen springer i trapporna");
	}
	for (i = 0; i < S.npeople; i++) if (S.people[i]->medic && nc < 8) crew[nc++] = S.people[i];
	holdTick(crew, nc);
	if ((A.state == AM_ONWAY || A.state == AM_TRANSPORT) && !nc)
	{
		A.state = AM_DONE; A.t1 = S.t;
		if (!A.taken)
			for (i = 0; i < S.npeople; i++)
			{
				Person *pat = S.people[i];
				if (pat->id == A.pid && !pat->dead && pat->collapsed)
				{
					pat->collapsed = 0;
					if (pat->state == P_OFFICE && 2 < pat->timer) pat->timer = 2;
					pev(pat, "Kvicknar till \320 ambulansen har redan \214kt");
					break;
				}
			}
		S.stats.medicSec += S.t - A.t0;
		{
			const char *sec = taltext(jsround(S.t - A.t0));
			dag_handelse(NOTIS_AMBULANS, Tx("Ambulansen har k\232rt"), Tx("{0} \320 {1} s fr\214n larm till avf\212rd.", A.taken ? T_in(Tx("{0} f\232rdes till sjukhuset", A.pname)) : "Ambulansen \214kte tom", sec));
			logg(LOGG_ALERT, -1, -1, "Ambulansen k\232r iv\212g{0} \320 {1} s fr\214n larm till avf\212rd", A.taken ? T_in(Tx(" med {0}", A.pname)) : "", sec);
		}
	}
}

static void medicNext(Person *p, Nasta *n)
{
	int i;
	if (!A.finns || p->floor != A.floor) { sattW(n, p->exitFloor, A.finns && A.taken ? "Till ambulansen" : "Tillbaka till ambulansen", -1); return; }
	for (i = 0; i < S.npeople; i++)
	{
		Person *pat = S.people[i];
		if (pat->id == A.pid && !pat->dead && pat->collapsed && pat->floor == A.floor && pat->state == P_OFFICE
			&& p->cargo.kind == LAST_BAR && !A.taken)
		{
			A.taken = 1; A.state = AM_TRANSPORT;
			pev(pat, "L\212ggs p\214 b\214ren och b\212rs ut till ambulansen av {0}", p->name);
			logg(LOGG_ALERT, -1, p->id, "{0} b\212rs ut p\214 b\214r fr\214n {1}", pat->name, vaning_et(A.floor));
			releaseSpot(pat);
			pat->dead = 1; pat->collapsed = 0;
			p->cargo.kind = LAST_BARP; p->cargo.kg = 30 + pat->kg;
			{ char bn[40]; snprintf(bn, sizeof(bn), "b\214r med %s", pat->name); last_namn(p, bn); }
			{ Text t = Tx("B\212r {0} till ambulansen", pat->name); sattW(n, p->exitFloor, T_str(&t), -1); }
			return;
		}
		if (pat->id == A.pid) break;
	}
	sattW(n, p->exitFloor, A.taken ? "F\232ljer med b\214ren till ambulansen" : "Patienten \212r inte h\212r \320 tillbaka till ambulansen", -1);
}

static int onTheWay(Hiss *e, int dest, int target)
{
	int d = sgn(target - e->pos);
	return d != 0 && (dest - e->pos) * d >= 0 && (target - dest) * d >= 0;
}

void medicClear(Hiss *e)
{
	Person *crew = 0, *out[64];
	int i, nout = 0, target = SAKNAS, smart = costBased(), at;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->medic && p->state == P_WAIT && p->assigned == e->id) { crew = p; break; }
	}
	if (crew) target = crew->floor;
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		if (!prio(p) && !(smart && target != SAKNAS && onTheWay(e, posOf(e, p->dest), posOf(e, target)))) out[nout++] = p;
	}
	if (!nout) return;
	if (e->state == H_DOORS) at = e->floor;
	else
	{
		int d = e->dir ? e->dir : sgn((target != SAKNAS ? target : e->pos) - e->pos) ? sgn((target != SAKNAS ? target : e->pos) - e->pos) : 1, g;
		at = SAKNAS;
		for (g = d > 0 ? (int)ceil(e->pos - 1e-6) : (int)floor(e->pos + 1e-6); g >= e->minF && g <= e->maxF; g += d)
			if (((e->stops >> g) & 1) && allowedPos(e, g) && canBrakeToPublic(e, g) && (g - e->pos) * d >= 0) { at = g; break; }
		if (at == SAKNAS) return;
	}
	for (i = 0; i < nout; i++)
	{
		int pf = deckFloorPublic(e, out[i], at);
		if (out[i]->dest != pf) { pev(out[i], "Ambulansen beh\232ver hiss {0} \320 jag f\214r kliva av p\214 {1} och ta en annan hiss", e->name, vaning_et(pf)); out[i]->dest = pf; }
	}
	logg(LOGG_ALERT, e->id, -1, "{0}: {1} passagerare kliver av p\214 {2} \320 ambulansen har f\232rtur", e->name, taltext(nout), vaning_et(at));
	e->ncarCalls = 0;
	for (i = 0; i < e->npass; i++) carCallsAdd(e, posOf(e, e->passengers[i]->dest));
	if (e->state == H_DOORS && e->doorPhase == D_OPEN) unloadPublic(e, at);
}

/* ---------- registret ---------- */
void techNextPublic(Person *p, Nasta *n);
void foremanNextPublic(Person *p, Nasta *n);

int sysRole(Person *p, double h, Nasta *n)
{
	(void)h;
	switch (p->role)
	{
	case ROLL_FLYTTGUBBE: moverNext(p, n); return 1;
	case ROLL_AMBULANS: medicNext(p, n); return 1;
	case ROLL_HISSTEKNIKER: techNextPublic(p, n); return 1;
	case ROLL_ARBETSLEDARE: foremanNextPublic(p, n); return 1;
	case ROLL_BRANDMAN: ffNext(p, n); return 1;
	case ROLL_RANARE: robberNext(p, n); return 1;
	case ROLL_HUND: dogNext(p, n); return 1;
	case ROLL_HUNDFRISOR: groomerNext(p, n); return 1;
	case ROLL_RADDARE: if (p->gondola) gondolaCrewNext(p, n); else rescueNext(p, n); return 1;
	}
	return 0;
}

/* mjukt dygnsskifte: en flytt som pågår och ambulansen fortsätter, dygnets nya planer görs */
void visitsRoll(void)
{
	int on = M.finns && M.state == MV_ON, k;
	static char sparM[sizeof(M)], sparA[sizeof(A)];
	memcpy(sparA, &A, sizeof(A));
	if (on) memcpy(sparM, &M, sizeof(M));
	k = A.finns;
	visitsReset();
	if (on) memcpy(&M, sparM, sizeof(M));
	memcpy(&A, sparA, sizeof(A));
	(void)k;
}
void visitsReset(void)
{
	M.finns = 0; A.finns = 0;
	if (V_DOCK >= 0 && s_rng(HA_) < 0.45)
	{
		int smart = costBased();
		double at = smart ? s_rand(HA_, 12.4, 13.2) : s_rand(HA_, 9.2, 10);
		planMove(smart, at);
	}
	harMedicAt = s_rng(HA_) < 0.5;
	if (harMedicAt) medicAt = s_rand(HA_, 9, 17.5);
}

void visitsTick(double dt)
{
	moveTick(dt);
	medicTick();
}

/* för grafiken (pixbuilding.js, pixroof.js): flyttdagens läge och lassen vid lastluckan och på terrassen */
int flytt_info(int *state, double *t0, double *t1, double *dockWait, int *floor)
{
	if (!M.finns) return 0;
	*state = M.state; *t0 = M.t0; *t1 = M.t1; *dockWait = M.dockWait; *floor = M.floor;
	return 1;
}
/* figuren för det i:te lasset i läget st (i ordning), eller 0 */
const char *flytt_lass(int st, int nr)
{
	int i, n = 0;
	if (!M.finns) return 0;
	for (i = 0; i < M.nitems; i++) if (M.items[i].st == st && n++ == nr) return bohag[M.items[i].key].sprite;
	return 0;
}

/* ---------- informationsrutorna i panelen (hud.js): flyttdagen och ambulansen. Bara texter – ändrar inget. ---------- */
/* flyttdagen: rutan syns en stund innan flytten börjar och under den; 0 = ingen ruta just nu */
/* hissbalkens läge i flyttkortet (hoistStatus i hoist.js) */
int balk_info(double *y, double *t, int *item);
int cleanerParked(void);
int truckWaitNoted(void);
static int hoistStatus(Text *tx)
{
	int i, nxl = 0, done = 0, item, fas, halt = hoistHalt(), lift = -1, terr = -1, hatch = -1;
	double y, t;
	char xl[120], *q;
	if (!M.finns || !M.hoist) return 0;
	xl[0] = 0;
	for (i = 0; i < M.nitems; i++)
	{
		if (M.items[i].size == 3)
		{
			char namn[48];
			strncpy(namn, bohag[M.items[i].key].namn, 47); namn[47] = 0;
			if ((q = strstr(namn, "(!)")) != 0) *q = 0;
			if (nxl++) strncat(xl, " och ", sizeof(xl) - strlen(xl) - 1);
			strncat(xl, namn, sizeof(xl) - strlen(xl) - 1);
			if (M.items[i].st == ST_TRUCK) done++;
		}
		if (M.items[i].st == ST_LIFT && lift < 0) lift = i;
		if (M.items[i].st == ST_TERRACE && terr < 0) terr = i;
		if (M.items[i].st == ST_HATCH && hatch < 0) hatch = i;
	}
	if (!nxl) return 0;
	fas = balk_info(&y, &t, &item);
	if (halt && fas != 0)
	{
		static const char *const VARFOR[4] = { "", "str\232mavbrott", "brand", "bl\214st" };
		*tx = Tx("Hissbalken st\214r still ({0}){1}.", VARFOR[halt], item >= 0 ? T_in(Tx(" \320 {0} h\212nger kvar utanf\232r fasaden", lassNamnKort(&M.items[item]))) : "");
	}
	else if (lift >= 0) *tx = Tx("{0} \214ker panoramahissen ner till entr\216n.", Cap(lassNamnKort(&M.items[lift])));
	else if (item >= 0) *tx = Tx("{0} h\212nger i hissbalken och s\212nks ner mot takterrassen.", Cap(lassNamnKort(&M.items[item])));
	else if (terr >= 0) *tx = Tx("{0} st\214r p\214 terrassen och v\212ntar p\214 panoramahissen.", Cap(lassNamnKort(&M.items[terr])));
	else if (hatch >= 0) *tx = fas == 0 && !cleanerParked() ? Tx("{0} st\214r vid lastluckan \320 putsaren hissas upp s\214 att hissbalken f\214r takskenan.", Cap(lassNamnKort(&M.items[hatch])))
		: Tx("{0} st\214r vid lastluckan \320 hissbalken h\212mtar.", Cap(lassNamnKort(&M.items[hatch])));
	else if (done == nxl) *tx = Tx("Hissbalken \212r klar: {0} gick utanp\214 fasaden och med panoramahissen.", xl);
	else *tx = Tx("{0} \212r f\232r tungt f\232r varuhissen \320 det ska ut genom lastluckan med hissbalken.", Cap(xl));
	return 1;
}
int flytt_ruta(Text *rubrik, Text *rad, int *nrad, int *vaning, int *hiss)
{
	Hiss *V = freightCar();
	const char *route = M.route == MR_VARU ? "Allt g\214r i varuhissen \320 \212ven det tyngsta."
		: M.route == MR_BALK ? "Alla stora m\232bler g\214r utanp\214 med hissbalken; kartongerna i varuhissen."
		: M.smart ? "Styrningen planerar: de stora m\232blerna g\214r utanp\214 n\212r det \212r k\232 till varuhissen, kartongerna v\212ntar in n\212r buden st\214r d\212r."
		: "Styrningen k\232r XL-m\232blerna med hissbalken och resten i varuhissen.";
	int i;
	*nrad = 0; *vaning = M.floor; *hiss = V && M.state != MV_PLANNED ? V->id : -1;
	if (!M.finns || !((M.state == MV_PLANNED && hour() >= M.at - 1.5 && !S.fire.finns) || M.state == MV_ON || (M.state == MV_DONE && S.t - M.t1 < 20))) return 0;
	*rubrik = Tx("Flyttdag p\214 {0}", vaning_et(M.floor));
	if (M.state == MV_PLANNED)
	{
		char xl[128];
		int n = 0;
		xl[0] = 0;
		for (i = 0; i < M.nitems; i++)
		{
			char namn[48], *q;
			if (M.items[i].size != 3) continue;
			strncpy(namn, oversatt(bohag[M.items[i].key].namn), sizeof(namn) - 1); namn[sizeof(namn) - 1] = 0;
			if ((q = strstr(namn, "(!)")) != 0) memmove(q, q + 3, strlen(q + 3) + 1);
			if (strlen(xl) + strlen(namn) + 6 >= sizeof(xl)) break;
			if (n++) strcat(xl, oversatt(" och "));
			strcat(xl, namn);
		}
		rad[(*nrad)++] = Tx("{0} flyttar fr\214n {1} i dag \320 Flyttfirman Lyft & B\212r kommer {2}. Bohaget: {3} lass{4}.", moveWho(), vaning_et(M.floor),
			M.smart ? "efter lunch, n\212r f\232rmiddagens leveranser \212r klara" : "p\214 f\232rmiddagen, mitt i leveranserna", taltext(M.loads),
			n ? T_in(Tx(", bland annat {0}", xl)) : "");
		/* (i bitar som i JS, där varje bit översätts för sig; vägen översätts när kortet visas) */
		rad[(*nrad)++] = Tx("{0} {1} {2} {3}", "V\212lj v\212g", "f\232r m\232blerna och om varuhissen ska kl\212s med", "skyddsfiltar",
			T_in(Tx("(tar {0} s i b\232rjan, men inga repor i v\212ggarna). {1}", "10", route)));
		if (M.dockWait > 0) rad[(*nrad)++] = Tx("Flyttbilen v\212ntar p\214 gatan \320 leveransbilen st\214r vid lastkajen.");
	}
	else if (M.state == MV_ON)
	{
		int out = 0, flat = 0;
		for (i = 0; i < M.nitems; i++)
		{
			int st = M.items[i].st;
			if (st == ST_DOCK || st == ST_TRUCK) out++;
			if (st == ST_HOME || st == ST_PACKING) flat++;
		}
		rad[(*nrad)++] = Tx("{0} flyttar fr\214n {1} med Flyttfirman Lyft & B\212r. Bohaget: {2} lass \320 {3} kvar i l\212genheten, {4} nere vid flyttbilen, {5} inlastade.",
			moveWho(), vaning_et(M.floor), taltext(M.loads), taltext(flat), taltext(out), taltext(M.truck));
		{
			/* stapeln: # i flyttbilen, = på lastkajen, - på väg, . i lägenheten (▓▒░· i JS) */
			char bar[40];
			for (i = 0; i < M.nitems && i < 39; i++)
			{
				int st = M.items[i].st;
				bar[i] = st == ST_TRUCK ? '#' : st == ST_DOCK ? '=' : st == ST_HOME || st == ST_PACKING ? '.' : '-';
			}
			bar[i] = 0;
			rad[(*nrad)++] = Tx("{0}", bar);
		}
		if (S.t < M.crewAt) rad[(*nrad)++] = Tx("Flyttgubbarna kl\212r {0} med skyddsfiltar.", V ? V->name : "varuhissen");
		rad[(*nrad)++] = Tx("{0} {1} {2} {3}{4}.", route, T_in(Tx("Varuhissen {0} g\214r i", V ? V->name : "")), "oberoende drift",
			M.smart ? "bara medan en stor m\232bel \212r p\214 v\212g ner" : "s\214 l\212nge b\212rarna jobbar", V && V->indep ? T_in(Tx(" ({0})", "l\214st nu")) : "");
		{
			Text hs;
			if (hoistStatus(&hs)) rad[(*nrad)++] = Tx("{0} {1}", "Hissbalken:", T_in(hs));
		}
		{
			char st[240];
			int k2 = 0;
			st[0] = 0;
			if (M.pivots == 1) k2 += snprintf(st + k2, sizeof(st) - k2, "%s ", oversatt("En m\232bel har f\214tt v\212ndas i hissd\232rren."));
			else if (M.pivots) { Text t = Tx("{0} m\232bler har f\214tt v\212ndas i hissd\232rren.", taltext(M.pivots)); k2 += snprintf(st + k2, sizeof(st) - k2, "%s ", T_str(&t)); }
			if (M.stuck == 1) k2 += snprintf(st + k2, sizeof(st) - k2, "%s ", oversatt("Det fastnade helt en g\214ng."));
			else if (M.stuck) { Text t = Tx("Det fastnade helt {0} g\214nger.", taltext(M.stuck)); k2 += snprintf(st + k2, sizeof(st) - k2, "%s ", T_str(&t)); }
			if (M.broken) { Text t = Tx("{0} lass tappades.", taltext(M.broken)); k2 += snprintf(st + k2, sizeof(st) - k2, "%s ", T_str(&t)); }
			if (M.scratches) { Text t = Tx("{0} repor i varuhissen.", taltext(M.scratches)); k2 += snprintf(st + k2, sizeof(st) - k2, "%s ", T_str(&t)); }
			if (truckWaitNoted()) k2 += snprintf(st + k2, sizeof(st) - k2, "%s", oversatt("Leveransbilen f\214r v\212nta p\214 gatan \320 flyttbilen st\214r vid lastkajen."));
			if (st[0] && *nrad < 7) rad[(*nrad)++] = Tx("{0}", st);
		}
		if (hoistHalt() == 3) for (i = 0; i < M.nitems; i++) if (M.items[i].st == ST_HATCH)
		{
			rad[(*nrad)++] = Tx("{0} {1}", oversatt("Bl\214sten stoppar hissbalken"), oversatt("\320 v\212nta ut den, eller b\212r ner det som st\214r vid lastluckan i varuhissen?"));
			break;
		}
		if (!S.power && *nrad < 8) rad[(*nrad)++] = Tx("Str\232mavbrott: flyttgubbarna v\212ntar ut det med m\232blerna vid hissen \320 den som har tomma h\212nder tar trapporna.");
	}
	else
		rad[(*nrad)++] = Tx("Flytten \212r klar: {0} lass p\214 {1} s{2}, varuhissen var l\214st i {3} s. Den g\214r i vanlig trafik igen.", taltext(M.loads), taltext(jsround(M.t1 - M.t0)),
			M.hoisted ? T_in(Tx(" ({0} med hissbalken och panoramahissen)", taltext(M.hoisted))) : "", taltext(jsround(M.indepSec)));
	return 1;
}
/* ambulansen: medan den är på väg och i huset, och en stund efter att den kört; person = den som bär båren */
int ambulans_ruta(Text *rad, int *nrad, int *vaning, long *person)
{
	int dark, stuck = 0, i;
	Person *amb = 0;
	*nrad = 0; *vaning = A.floor; *person = -1;
	if (!A.finns || (A.state == AM_DONE && S.t - A.t1 >= 20)) return 0;
	dark = !S.power && (A.state == AM_ONWAY || A.state == AM_TRANSPORT);
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (!p->medic || p->dead) continue;
		if (p->state == P_RIDE) stuck = 1;
		if (!amb || ((p->cargo.kind == LAST_BAR || p->cargo.kind == LAST_BARP) && amb->cargo.kind != LAST_BAR && amb->cargo.kind != LAST_BARP)) amb = p;
	}
	if (amb) *person = amb->id;
	if (A.state == AM_CALLED) rad[(*nrad)++] = Tx("{0} har svimmat p\214 {1} ({2}). Ambulansen \212r p\214 v\212g.", A.pname, vaningsdata[A.floor].kort, vaning_et(A.floor));
	else if (A.state == AM_ONWAY && dark) rad[(*nrad)++] = Tx("Ambulanspersonalen \212r i huset med b\214r.");
	else if (A.state == AM_ONWAY)
		rad[(*nrad)++] = Tx("Ambulanspersonalen \212r i huset med b\214r. B\214ren f\214r bara plats i varuhissen, som g\214r med f\232rtur \320 VIP-l\212ge f\232r ambulansen.{0}",
			A.car != SAKNAS ? T_in(Tx(" {0} v\212ntar p\214 dem p\214 {1}.", S.elevators[A.car].name, vaning_et(A.floor))) : "");
	else if (A.state == AM_TRANSPORT) rad[(*nrad)++] = Tx("{0} b\212rs ut p\214 b\214ren till ambulansen.", A.pname);
	else rad[(*nrad)++] = Tx("Ambulansen har k\232rt{0} \320 {1} s fr\214n larm till avf\212rd.", A.taken ? T_in(Tx(" med {0}", A.pname)) : "", taltext(jsround(A.t1 - A.t0)));
	if (dark) rad[(*nrad)++] = Tx(stuck ? "Str\232mavbrott: personalen sitter fast i hissen \320 reservkraftens auto-r\212ddning tar den hissen f\232rst."
		: "Str\232mavbrott: hissarna st\214r still, s\214 personalen b\212r b\214ren i trapporna.");
	else if (A.state == AM_ONWAY || A.state == AM_TRANSPORT)
		rad[(*nrad)++] = Tx(costBased() ? "Kostnadsstyrningen l\214ter dem i varuhissen som \212nd\214 ska \214t samma h\214ll \214ka klart." : "Alla andra i varuhissen f\214r kliva av vid n\212sta stopp.");
	return 1;
}
