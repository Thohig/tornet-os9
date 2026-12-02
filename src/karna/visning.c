/*
 * Rundvisningen (visning.js): den som sitter i receptionen – Berit på dagen, kvällsvärden Yvonne på kvällen – visar
 * en gäst runt i huset. Spelaren beställer den. Guiden ringer bemanningen och vikarien Kicki tar receptionen medan de
 * går rutten: entrén, driftcentralen, perrongen, Sky Café, takterrassen och tillbaka. Händer något lägger guiden om
 * rutten dit (aldrig in i brandzonen). Ett stängt stopp låses upp av den som har nycklarna. Drar inga slumptal.
 * Guidens replik (visning_line) visas i panelen och läses upp (tal_mac.c).
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "karna.h"
#include "drift.h"
#include "incidenter.h"

Person *crewPersonPublic(int i);
int atPostPublic(Person *p);
int chiefIndexNow(double h);
int nextTrainMin(void);
int tag_info(double *x, int *state, double *doors);

#define TOUR_H 1.75
#define KICKI_S 20.0
#define WPS 2.4
#define STAY_MIN 9.0
#define GO_MAX 260.0
#define DETOUR_MIN 22.0
#define DETOUR_MAX 90.0
#define DETOURS 3

/* (VP_* i karna.h) */
enum { D_FIRE, D_HEIST, D_STORM, D_POWER, D_CAR, D_PANO, D_MOVE };
enum { U_COME, U_OPEN };

typedef struct { int finns, kind, f, hold, at, car; char k[24], title[32]; } Omvag;
static struct
{
	int finns, ph, si, now, sub, kickiSaid, paused, nlog, nseen, nseenStops, settMask;   /* settMask: stoppen som visats (seenStops) */
	long host, guest, kicki;
	double t0, goT, stay, callAt, callUntil;
	struct { int finns, f, ph; long by; char who[24]; } unlock;
	Omvag detour;
	char seen[8][24], ended[16];
	char log[DETOURS][32];
	Text line; long lineN;
} V;

int visningOn(void) { return V.finns; }
int visningDone(void) { return !V.finns || V.ph == VP_DONE; }
int touringNow(void) { return V.finns && (V.ph == VP_GO || V.ph == VP_AT); }
long visning_lineN(void) { return V.lineN; }
const Text *visning_line(void) { return V.lineN ? &V.line : 0; }
long visning_host(void) { return V.finns ? V.host : -1; }
long visning_guest(void) { return V.finns ? V.guest : -1; }
void visning_tell(long hero, Text t) { if (V.finns && V.host == hero) { V.line = t; V.lineN++; } }
int visning_stop(void) { return V.finns ? V.si : -1; }
/* prickarna i panelen (tour-dots i intro.js): 2 = stoppet har visats, 1 = här nu, 0 = kvar */
int visning_prick(int i) { return !V.finns ? 0 : (V.settMask >> i & 1) ? 2 : i == V.si && !V.detour.finns ? 1 : 0; }
int visning_ringer(long id) { return V.finns && V.host == id && V.ph == VP_CALL && S.t < V.callUntil; }   /* (guiden ringer efter en vikarie) */
int visning_nstopp(void) { return 6; }   /* (NSTOPS) */
/* panelens block som lyfts fram vid stoppet (focus och spot i STOPS): VF_* */
int visning_fokus(void)
{
	static const int F[6] = { VF_FOLJ, VF_SKYLT, 0, VF_STYR, VF_FRAMKALLA, VF_FRAMKALLA | VF_STYR | VF_LANKAR };
	if (!V.finns || V.ph != VP_AT) return 0;
	if (V.detour.finns) return VF_HANDELSER | VF_FOLJ;
	return V.si >= 0 && V.si < 6 ? F[V.si] : 0;
}
void visningReset(void) { V.finns = 0; }

/* ---------- guiderna ---------- */
static int guide(int i) { return personal[i].guide; }
static double lastStart(int i) { return personal[i].until < 0 ? 31 : personal[i].until - TOUR_H; }
static int nextGuide(double h)
{
	int i, best = -1, first = -1;
	for (i = 0; i < PERSONAL; i++) if (guide(i) && h >= personal[i].from && h < lastStart(i)) return i;
	for (i = 0; i < PERSONAL; i++) if (guide(i) && personal[i].from > h && (best < 0 || personal[i].from < personal[best].from)) best = i;
	if (best >= 0) return best;
	for (i = 0; i < PERSONAL; i++) if (guide(i) && (first < 0 || personal[i].from < personal[first].from)) first = i;
	return first;
}
static int fri(Person *p)
{
	return p && !p->dead && p->state != P_AWAY && !p->leaving && !p->evac && p->state != P_ASSEMBLY && !p->hero && !p->hostage;
}
static Person *guideNow(double h, int now)
{
	int i;
	Person *in[4];
	int n = 0;
	for (i = 0; i < PERSONAL; i++)
	{
		Person *p;
		if (!guide(i)) continue;
		p = crewPersonPublic(i);
		if (p && atPostPublic(p) && !p->shiftEnd && h < lastStart(i)) return p;
	}
	if (!now) return 0;
	for (i = 0; i < PERSONAL; i++) if (guide(i)) { Person *p = crewPersonPublic(i); if (fri(p)) in[n++] = p; }
	for (i = 0; i < n; i++) if (!in[i]->shiftEnd) return in[i];
	return n ? in[0] : 0;
}
static Person *standIn(const char **why)
{
	int i, c;
	Person *chief;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->role == ROLL_VAKTARE && p->crewId < 0 && fri(p)) { *why = "Berit och kv\212llsv\212rden \212r inte i huset \320 v\212ktaren g\214r \212nd\214 runt i huset och har alla nycklar"; return p; }
	}
	c = chiefIndexNow(hour());
	chief = c >= 0 ? crewPersonPublic(c) : 0;
	if (fri(chief)) { *why = "ingen receptionist eller v\212ktare i huset \320 chefen tar den sj\212lv och har sk\212rmarna i telefonen"; return chief; }
	return 0;
}
static int needsSub(Person *p) { return p->crewId >= 0 && personal[p->crewId].post == POST_RECEPTION; }
static int kickiIndex(void) { int i; for (i = 0; i < PERSONAL; i++) if (personal[i].roll == ROLL_VIKARIE) return i; return -1; }
static Person *kicki(void) { int i = kickiIndex(); return i >= 0 ? crewPersonPublic(i) : 0; }
const char *guideName(void)
{
	Person *p = V.finns ? personById(V.host) : 0;
	int i;
	if (p) return p->name;
	i = nextGuide(hour());
	return i >= 0 ? personal[i].namn : "Berit";
}

/* ---------- nycklarna ---------- */
static int closedStop(int f, double h)
{
	if (f < 0) return 0;
	if (vaningsdata[f].oppnar >= 0 && !floorOpen(f, h)) return 1;
	return f == V_STATION && nextTrainMin() < 0;
}
int unlockedFloor(void) { return V.finns && V.unlock.finns && V.unlock.ph == U_OPEN ? V.unlock.f : -1; }
static const char *placeName(int f) { return f == V_ROOF ? "takterrassen" : f == V_STATION ? "sp\212rrarna till perrongen" : f == V_CAFE ? "Sky Caf\216" : vaningsdata[f].namn; }
static const char *Place(int f) { return f == V_ROOF ? "Takterrassen" : f == V_STATION ? "Sp\212rrarna till perrongen" : f == V_CAFE ? "Sky Caf\216" : vaningsdata[f].namn; }
static Person *keyHolder(void)
{
	static const int ROLLER[2] = { ROLL_VAKTMASTARE, ROLL_VAKTARE };
	int r, i;
	for (r = 0; r < 2; r++)
		for (i = 0; i < S.npeople; i++)
		{
			Person *q = S.people[i];
			if (q->role == ROLLER[r] && q->crewId < 0 && q->id != V.host && fri(q) && q->keys == SAKNAS) return q;
		}
	return 0;
}
Person *spawnKeyJour(int f);   /* folk.c: jourvaktmästaren som rings in med nycklarna */
static const char *startUnlock(int f)
{
	Person *b = personById(V.host), *k;
	int called = 0;
	if (b && b->role == ROLL_VAKTARE && b->crewId < 0)
	{
		V.unlock.finns = 1; V.unlock.f = f; V.unlock.by = b->id; V.unlock.ph = U_OPEN; strncpy(V.unlock.who, b->name, 23);
		return T_in(Tx("{0} har st\212ngt \320 men jag har nycklarna.", Place(f)));
	}
	k = keyHolder();
	V.unlock.finns = 1; V.unlock.f = f; V.unlock.by = k ? k->id : -1; V.unlock.ph = U_COME; V.unlock.who[0] = 0;
	if (!k) { k = spawnKeyJour(f); called = 1; }
	k->keys = f; V.unlock.by = k->id; strncpy(V.unlock.who, k->name, 23); V.unlock.who[23] = 0;
	if (k->state == P_OFFICE) k->timer = 0;
	pev(k, "Ska l\214sa upp {0} \214t rundvisningen", placeName(f));
	logg(LOGG_PERSON, -1, k->id, "{0} ({1}) l\214ser upp {2} \214t rundvisningen", k->name, called ? "jourvaktm\212stare" : roll_namn[k->role], placeName(f));
	if (called) return T_in(Tx("{0} har st\212ngt nu \320 jag ringer jourvaktm\212staren, som har nycklarna.", Place(f)));
	return T_in(Tx("{0} har st\212ngt nu \320 jag ringer {1}, som har nycklarna.", Place(f), k->name));
}
static void relock(void)
{
	Person *k;
	int open = V.unlock.ph == U_OPEN;
	if (!V.unlock.finns) return;
	V.unlock.finns = 0;
	k = personById(V.unlock.by);
	if (!k || k->id == V.host) return;
	k->keys = SAKNAS;
	if (open) speak(k, "D\214 l\214ser jag efter er!");
	if (k->state == P_OFFICE) k->timer = 0;
}
/* nyckelbärarens nästa mål (roleNext): -1 = inget uppdrag, 0 = stå kvar, 1 = n är satt */
int keyNext(Person *p, Nasta *n)
{
	if (V.finns && V.unlock.finns && V.unlock.by == -1 && p->keys == V.unlock.f) V.unlock.by = p->id;
	if (!V.finns || !V.unlock.finns || V.unlock.by != p->id) { p->keys = SAKNAS; return -1; }
	if (p->floor != V.unlock.f) { n->ok = 1; n->f = V.unlock.f; n->why = T_in(Tx("L\214ser upp {0} \214t rundvisningen", placeName(V.unlock.f))); n->leaving = 0; return 1; }
	NASTA_INGEN(n);
	return 0;
}

/* ---------- rutten ---------- */
#define NSTOPS 6
static const char *const STOP_TITLE[NSTOPS] = { "Entr\216n", "Driftcentralen", "Perrongen", "Sky Caf\216", "Takterrassen", "Tillbaka i entr\216n" };
static int stopF(int i) { static const int F[NSTOPS] = { V_LOBBY, V_CONTROL, V_STATION, V_CAFE, V_ROOF, V_LOBBY }; return F[i]; }
static const char *stopWay(int i)
{
	switch (i)
	{
	case 1: return "F\232rst ner till driftcentralen p\214 P1 \320 hj\212rtat i huset.";
	case 2: return "Nu g\214r vi ner till tunnelbanan. Hissarna i l\214ga zonen och expressen X1 g\214r \212nda ner.";
	case 3: return "Upp till sky lobbyn p\214 6:an! Expressen g\214r raka v\212gen \320 d\212r byter man till H-hissarna i h\232ga zonen.";
	case 4: return "Sista biten upp till taket \320 H-hissarna g\214r \212nda upp.";
	case 5: return "Nu \214ker vi ner till entr\216n igen.";
	}
	return "";
}
static Person *byId(long id) { return personById(id); }
static int group(Person **ut)
{
	int n = 0;
	Person *b = byId(V.host), *g = byId(V.guest);
	if (b) ut[n++] = b;
	if (g) ut[n++] = g;
	return n;
}
static int there(Person *p, int f) { return p->floor == f && ((p->state == P_OFFICE && !p->evac) || p->state == P_ASSEMBLY); }
int onTour(Person *p) { return touringNow() && (p->id == V.host || p->id == V.guest); }

/* hur länge guiden pratar: räknat på den svenska texten som i JS (extra = ord som är emoji i JS-texten) */
extern int sprak_en;
static double talkS(const Text *tx, int extra)
{
	int ord = 1 + extra, was = sprak_en;
	double s;
	const char *t;
	sprak_en = 0; t = T_str(tx); sprak_en = was;
	while (*t == ' ') t++;
	for (; *t; t++) if (*t == ' ' && t[1] && t[1] != ' ') ord++;
	s = ord / WPS + 3;
	return s > STAY_MIN ? s : STAY_MIN;
}
/* ny replik: panelen visar den och talet läser upp den; pratbubblan i bilden får första meningen */
static void line(Text t)
{
	Person *b = byId(V.host);
	V.line = t; V.lineN++;
	if (b)
	{
		char s[64];
		const char *r = T_str(&t);
		int i = 0;
		while (r[i] && i < 62 && !((r[i] == '.' || r[i] == '!' || r[i] == '?' || (unsigned char)r[i] == 0xC9) && (r[i + 1] == ' ' || !r[i + 1]))) { s[i] = r[i]; i++; }
		if (r[i] && i < 62) { s[i] = r[i]; i++; }
		s[i] = 0;
		speak_v(b, "{0}", s);
	}
}

static const char *driftText(void)
{
	const Beslut *last = 0;
	int i;
	const char *said, *away;
	for (i = 0; i < 60; i++) { const Beslut *d = beslut_rad(i); if (!d) break; if (!d->info) { last = d; break; } }
	said = last ? T_in(Tx(" Senast best\212mde hen: \"{0}\" \320 {1}", T_in(last->text), T_in(last->skal))) : " I dag har hen inte beh\232vt best\212mma n\214got stort \212n \320 men sk\212rmarna har hen koll p\214.";
	away = !S.chiefOn ? " Fast just nu har du tagit \232ver besluten sj\212lv \320 chefen fikar." : "";
	return T_in(Tx("H\212r sitter {0}, driftchefen. N\212r n\214got h\212nder \320 brand, storm, str\232mavbrott \320 best\212mmer hen och s\212ger varf\232r; det st\214r p\214 skylten l\212ngst ner i bilden.{1}.{2} Bredvid sitter bildproducenten som klipper bilden n\212r regiss\232ren \212r p\214.",
		chef_namn(hour()), said, away));
}
static const char *perrongText(void)
{
	int m = nextTrainMin();
	double x, d;
	int st;
	int har = tag_info(&x, &st, &d);
	const char *now = har && st == 1 ? "Titta \320 t\214get st\214r inne just nu, och en hel klump folk kliver av p\214 en g\214ng. D\214 f\214r hissarna br\214tt!"
		: har ? "H\232r du? T\214get \212r p\214 v\212g in." : m < 0 ? "Tunnelbanan har st\212ngt f\232r natten, men i morgon bitti g\214r t\214gen t\212tt igen."
		: T_in(Tx("N\212sta t\214g kommer om ungef\212r {0} minuter. N\212r det stannar kliver en hel klump folk av p\214 en g\214ng \320 d\214 f\214r hissarna br\214tt.", taltext(m)));
	return T_in(Tx("Under huset ligger tunnelbanan. {0} Expressen X1 och panoramahissen g\214r \212nda ner hit, s\214 man kan \214ka fr\214n perrongen direkt upp till taket.", now));
}
static const char *skyText(void)
{
	int open = floorOpen(V_CAFE, hour()), n = 0, i;
	const char *cafe;
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->floor == V_CAFE && p->state == P_OFFICE && p->crewId < 0 && !onTour(p)) n++; }
	cafe = open ? (n > 2 ? T_in(Tx("Sky Caf\216 har {0} g\212ster just nu \320 kanelbullarna \212r k\212nda i hela stan.", taltext(n))) : "Sky Caf\216 \212r n\212stan tomt just nu \320 passa p\214!")
		: "Sky Caf\216 har st\212ngt f\232r i dag, men utsikten \212r gratis.";
	return T_in(Tx("Det h\212r \212r sky lobbyn p\214 6:an. Hissarna har zoner: L-hissarna g\214r i den l\214ga zonen och H-hissarna i den h\232ga \320 staplade i samma schakt! Den som ska mellan zonerna byter hiss h\212r. {0} Under Styrning kan du v\212lja hur hissarna t\212nker.", cafe));
}
int liv_heli(double *y, int *state);
int cleanerParked(void);
static const char *takText(void)
{
	double y;
	int st;
	return T_in(Tx("Takterrassen! H\212rifr\214n ser man hela stan.{0}{1}{2} Under Framkalla kan du sj\212lv st\212lla till med n\214got: brand, storm, ett hissfel, en flyttbil \311 Huset sk\232ter sig \212nd\214.",
		S.storm.finns ? " H\214ll i dig \320 det bl\214ser rej\212lt i dag!" : "", liv_heli(&y, &st) ? " Och d\212r \320 en helikopter p\214 v\212g ner!" : "",
		!cleanerParked() ? " D\212r nere h\212nger Hasse i gondolen och putsar f\232nster." : ""));
}
static const char *slutText(void)
{
	int n = V.nseen;
	const char *ev = n ? T_in(Tx(" Och du fick se {0} p\214 k\232pet!", n == 1 ? "en riktig h\212ndelse" : T_in(Tx("{0} riktiga h\212ndelser", taltext(n))))) : "";
	return T_in(Tx("Det var allt \320 tack f\232r s\212llskapet!{0} Huset sk\232ter sig sj\212lvt, s\214 luta dig tillbaka och titta, eller st\212ll till det lite. Vill du g\214 runt igen fr\214gar du bara mig. V\212lkommen \214ter!", ev));
}
static const char *stopText(int i)
{
	switch (i)
	{
	case 0: return T_in(Tx("V\212lkommen till Tornet! Det h\212r \212r entr\216n \320 karuselld\232rren, receptionen och rulltrappan upp till mellanplanet. H\212r finns inga hissknappar: man s\212ger vart man ska, och Hiss-O-Matic 3000 ger en en egen hiss. Bubblan \232ver huvudet visar m\214let och hissen. {0} hissar, {1} v\214ningar \320 {2}",
		taltext(HISSAR), taltext(V_FLOORS), V.sub ? T_in(Tx("och i dag sk\232ter {0} disken medan jag visar dig runt.", "Kicki")) : "och i dag \212r det jag som visar dig runt."));
	case 1: return driftText();
	case 2: return perrongText();
	case 3: return skyText();
	case 4: return takText();
	}
	return slutText();
}

/* ---------- omvägarna (happening) ---------- */
static int nearStop(Hiss *e)
{
	int p = (int)jsround(e->pos), best = V_LOBBY, d = 1000000, f;
	for (f = 0; f < V_FLOORS; f++) if (((e->serves >> f) & 1) && abs(f - p) < d) { d = abs(f - p); best = f; }
	return best;
}
static Person *techOf(Hiss *e)
{
	int i;
	for (i = 0; i < S.npeople; i++) { Person *p = S.people[i]; if (p->role == ROLL_HISSTEKNIKER && !p->dead && p->job == e->id) return p; }
	return 0;
}
static int seen(const char *k) { int i; for (i = 0; i < V.nseen; i++) if (!strcmp(V.seen[i], k)) return 1; return 0; }
static int mk(Omvag *d, int kind, const char *k, int f, const char *title, int hold, int urgent)
{
	memset(d, 0, sizeof(*d));
	d->finns = 1; d->kind = kind; d->f = f; d->hold = hold;
	strncpy(d->k, k, 23); strncpy(d->title, title, 31);
	if (seen(k)) return 0;
	if (!(f == -2 || (f >= 0 && !inFireZone(f)))) return 0;
	if (urgent && !hold && f != -2) return 0;
	if (kind == D_MOVE && V.nseen) return 0;
	return 1;
}
static int happening(int here, int urgent, Omvag *d)
{
	char k[24];
	int i;
	if (S.fire.finns) { sprintf(k, "fire:%.3f", S.fire.t0); if (mk(d, D_FIRE, k, V_LOBBY, "Brandlarm", 1, urgent)) return 1; }
	if (S.heist.finns && S.heist.ph != KU_DONE) { sprintf(k, "heist:%.3f", S.heist.t0); if (mk(d, D_HEIST, k, -2, "Kuppen", 0, urgent)) return 1; }
	if (S.storm.finns) { sprintf(k, "storm:%.3f", S.storm.t0); if (mk(d, D_STORM, k, V_CONTROL, "Stormen", 0, urgent)) return 1; }
	if (S.outage.finns) { sprintf(k, "power:%.3f", S.outage.t0); if (mk(d, D_POWER, k, here, "Str\232mavbrott", 1, urgent)) return 1; }
	for (i = 0; i < HISSAR; i++)
	{
		Hiss *e = &S.elevators[i];
		int f;
		if ((e->mode != M_BROKEN && e->mode != M_SNAPPED) || (e->hasFault && e->fault.pano)) continue;
		f = e->mode == M_SNAPPED && e->snap.finns ? e->snap.exitF : nearStop(e);
		sprintf(k, "car:%d:%.3f", i, e->hasFault ? e->fault.t0 : e->snap.finns ? e->snap.t0 : 0);
		if (mk(d, D_CAR, k, f, "", 0, urgent)) { d->car = i; return 1; }
	}
	if (S.pano.finns && S.pano.ph != PA_DONE) { sprintf(k, "pano:%.3f", S.pano.t0); if (mk(d, D_PANO, k, V_LOBBY, "Fast p\214 fasaden", 0, urgent)) return 1; }
	if (moveOn() && V_DOCK >= 0) { sprintf(k, "move"); if (mk(d, D_MOVE, k, V_DOCK, "Flyttdag", 0, urgent)) return 1; }
	return 0;
}
static const char *detourTitle(const Omvag *d)
{
	if (d->kind == D_CAR) return T_in(Tx("{0} st\214r still", S.elevators[d->car].name));
	return d->title;
}
static int carStuck(Hiss *e) { return e->mode == M_SNAPPED || (e->mode == M_BROKEN && e->hasFault && (e->fault.trapped || e->fault.cable)); }
static const char *detourOj(const Omvag *d)
{
	switch (d->kind)
	{
	case D_FIRE: return "Brandlarm! Lugnt \320 vi g\214r ner till entr\216n, som alla andra";
	case D_STORM: return "H\232r du hur det viner? Det blir storm \320 kom, vi g\214r till driftcentralen";
	case D_POWER: return "Oj, m\232rkt! Str\232mmen gick";
	case D_CAR: return T_in(Tx("Oj \320 {0} har stannat{1}! Kom, vi g\214r och tittar", S.elevators[d->car].name, carStuck(&S.elevators[d->car]) ? " med folk i" : ""));
	case D_PANO: return "Panoramahissen sitter fast p\214 fasaden! Kom, vi g\214r ut p\214 gatan och tittar";
	case D_MOVE: return "Flyttbilen \212r h\212r! Kom, vi tittar till lastkajen";
	}
	return "";
}
static const char *detourThere(const Omvag *d)
{
	switch (d->kind)
	{
	case D_FIRE:
		return T_in(Tx("H\212r ute \212r vi s\212kra. Larmet {0}. Varuhissen blir brandhiss n\212r brandk\214ren kommer, och {1} visar ut folk genom entr\216n. Ingen g\214r in dit det brinner.", S.fire.mode == FM_RECALL ? "\214terkallade alla hissar \320 de st\214r i entr\216n med d\232rrarna \232ppna, s\214 alla tar trappan"
			: S.fire.mode == FM_ZONE ? "gjorde brandzon: hissarna g\214r bara under branden" : "gick, men hissarna k\232r som vanligt", "Kicki"));
	case D_STORM:
		return T_in(Tx("Nu ska du se p\214 {0}. I storm svajar tornet, och linorna sl\214r i schakten. {1}", chef_namn(hour()),
			S.storm.mode == SM_SWAY ? "Hissarna g\214r i svajl\212ge \320 l\214ngsamt, och de h\232gsta stannar." : "\200n s\214 l\212nge k\232r hissarna som vanligt \320 men det \212r chefen som best\212mmer om de ska g\214 i svajl\212ge."));
	case D_POWER:
		return T_in(Tx("Oj \320 str\232mmen gick! Hissarna st\214r still, och den som sitter i en korg f\214r v\212nta. Reservkraften startar, och sedan k\232r hissarna ner till n\212rmaste v\214ning en i taget. {0}",
			S.outage.gen ? "D\212r \320 reservkraften \212r ig\214ng!" : "Det tar en liten stund."));
	case D_CAR:
	{
		Hiss *e = &S.elevators[d->car];
		Person *t = techOf(e);
		if (e->mode == M_SNAPPED) return T_in(Tx("Det h\212r h\212nder n\212stan aldrig: linorna i {0} gick av! F\214ngapparaten tog tag, och nu kryper de inst\212ngda ut genom takluckan.", e->name));
		return T_in(Tx("{0} har kr\214nglat{1}. {2} Det st\214r i panelen vad som \212r fel och n\212r den g\214r igen.", e->name, carStuck(e) ? " \320 och det sitter folk i den" : "",
			t ? T_in(Tx("D\212r \212r {0}, hissteknikern \320 hen lagar den.", t->name)) : "Hisstekniker \212r p\214 v\212g."));
	}
	case D_PANO: return "Titta upp! Panoramahissen sitter fast utanp\214 huset. R\212ddningstj\212nsten tar ner folk \320 med rep fr\214n taket eller stegbilens stege.";
	case D_MOVE: return "Flyttdag! B\212rarna k\232r varuhissen i oberoende drift \320 den tar inga andra s\214 l\212nge. Stora m\232bler kan f\214 \214ka hissbalken fr\214n taket.";
	}
	return "";
}
static int detourOver(const Omvag *d)
{
	switch (d->kind)
	{
	case D_FIRE: return !S.fire.finns;
	case D_HEIST: return !S.heist.finns || S.heist.ph == KU_DONE;
	case D_STORM: return !S.storm.finns;
	case D_POWER: return !S.outage.finns;
	case D_CAR: return S.elevators[d->car].mode != M_BROKEN && S.elevators[d->car].mode != M_SNAPPED;
	case D_PANO: return !S.pano.finns || S.pano.ph == PA_DONE;
	case D_MOVE: return !moveOn();
	}
	return 1;
}
static const char *detourMissed(const Omvag *d)
{
	switch (d->kind)
	{
	case D_FIRE: return "Brandlarmet hann tystna innan vi kom ut \320 sk\232nt!";
	case D_STORM: return "Stormen bedarrade innan vi kom fram.";
	case D_CAR: return T_in(Tx("{0} hann bli lagad innan vi kom dit \320 snabbt jobbat!", S.elevators[d->car].name));
	case D_PANO: return "R\212ddningstj\212nsten hann f\214 ner alla innan vi kom ut.";
	}
	return "";
}

/* ---------- beställningen ---------- */
static int alarmHeist(void) { return S.heist.finns && S.heist.ph != KU_DONE; }
static int startable(double h, int now)
{
	int i;
	const char *w;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->guest && !S.people[i]->dead) return 0;
	return (guideNow(h, now) || (now && standIn(&w))) && !S.fire.finns && !alarmHeist();
}
/* spelaren beställer en rundvisning (now = direkt); 0 om en redan pågår */
int orderVisning(int now)
{
	double h = hour();
	int c;
	if (V.finns && now && V.ph == VP_ORDER && !V.now) { V.now = 1; return 1; }
	if (V.finns) return 0;
	memset(&V, 0, sizeof(V));
	V.finns = 1; V.ph = VP_ORDER; V.t0 = S.t; V.host = V.guest = V.kicki = -1; V.now = now;
	if (now) { logg(LOGG_SYS, -1, -1, "Rundvisning best\212lld \320 den som kan tar den direkt"); return 1; }
	c = nextGuide(h);
	notis(NOTIS_INFO, Tx("Rundvisning best\212lld"), Tx("{0} visar runt. {1}", personal[c].namn,
		startable(h, 0) ? "Hon ringer efter en vikarie till disken och b\232rjar sedan." : h < personal[c].from ? T_in(Tx("Hon b\232rjar n\212r hon kommer till disken kl {0}.", taltext((long)floor(personal[c].from))))
		: "Hon b\232rjar s\214 fort hon sitter i receptionen."), V_LOBBY, -1);
	logg(LOGG_SYS, -1, -1, "En rundvisning \212r best\212lld hos {0} i receptionen", personal[c].namn);
	return 1;
}
void nextVisning(void) { if (V.finns && V.ph == VP_AT) V.stay = 0; }
static void finish(const char *how);
static void toStop(const char *say);
void endVisning(void)
{
	if (!V.finns) return;
	if (V.ph == VP_ORDER) { V.finns = 0; logg(LOGG_SYS, -1, -1, "Rundvisningen avbest\212lldes"); return; }
	if (V.ph == VP_CALL || V.ph == VP_SWAP) { finish("avbest\212lld"); return; }
	if (V.ph != VP_GO && V.ph != VP_AT) return;
	V.detour.finns = 0;
	V.si = NSTOPS - 1;
	strcpy(V.ended, "avslutad");
	toStop("D\214 g\214r vi tillbaka till entr\216n.");
}

static Person *spawnGuest(void)
{
	Person *g = makePersonBlank(SORT_VIS, V_LOBBY, -40);
	g->name = "G\212sten";
	memset(&g->look, 0, sizeof(g->look));
	g->look.skin = 0xffdbb8; g->look.shirt = 0xffffff; g->look.pants = 0x2b2d6e; g->look.hair = 0; g->look.hairC = 0x5a3412;
	g->look.tie = 1; g->look.tieC = 0x2a5db0; g->look.stripe = 0; g->look.acc = 3;
	g->walkPhase = 1; g->speedMul = 1; g->depth = -2; g->patience = 30; g->kg = 75; g->fit = 0; g->space = 9; g->polite = 1;
	g->guest = 1; g->touring = 1; g->title = "G\212st p\214 rundvisning (du)";
	folk_add(g);
	{ Text t = Tx("Rundvisning med {0}", guideName()); setTrip(g, V_LOBBY, T_str(&t), 0); }
	pev(g, "Kliver in i entr\216n \341 ska g\214 p\214 rundvisning med {0}", guideName());
	return g;
}
static void toStop(const char *say)
{
	int f = V.detour.finns ? V.detour.f : stopF(V.si), i, n;
	Person *gr[2];
	V.ph = VP_GO; V.goT = 0;
	if (V.unlock.finns && V.unlock.f != f) relock();
	if (!V.detour.finns && !V.unlock.finns && f >= 0 && !inFireZone(f) && closedStop(f, hour()))
	{
		const char *u = startUnlock(f);
		say = say && say[0] ? T_in(Tx("{0} {1}", say, u)) : u;
	}
	n = group(gr);
	for (i = 0; i < n; i++)
	{
		Person *p = gr[i];
		if (p->evac || p->state == P_ASSEMBLY) continue;
		if (there(p, f) && p->spot && p->spot == &p->egen.p && p->egen.p.tour) continue;
		if (p->state != P_OFFICE) continue;
		p->x = p->spot ? p->spot->x : p->x;
		releaseSpot(p);
		{ char w[64]; snprintf(w, sizeof(w), "Rundvisning: %s", V.detour.finns ? detourTitle(&V.detour) : STOP_TITLE[V.si]); setTrip(p, f, w, 0); }
	}
	if (say && say[0]) line(Tx("{0}", say));
}
static void arrived(void)
{
	Omvag *d = &V.detour;
	V.ph = VP_AT;
	if (d->finns)
	{
		const char *txt = detourThere(d);
		double s;
		d->at = 1;
		line(Tx("{0}", txt));
		s = talkS(&V.line, 0);
		V.stay = s > DETOUR_MIN ? s : DETOUR_MIN;
		if (V.nlog < DETOURS) snprintf(V.log[V.nlog++], sizeof(V.log[0]), "%s", detourTitle(d));
		{
			char gem[40];
			int k;
			const char *t = detourTitle(d);
			for (k = 0; t[k] && k < 39; k++) { unsigned char c = (unsigned char)t[k]; gem[k] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c == 0x81 ? 0x8C : c == 0x80 ? 0x8A : c == 0x85 ? 0x9A : c); }
			gem[k] = 0;
			logg(LOGG_PERSON, -1, V.host, "Rundvisningen: {0} visar {1}", guideName(), gem);
		}
		return;
	}
	{
		int u = V.unlock.finns && V.unlock.f == stopF(V.si) && V.unlock.ph == U_OPEN;
		const char *txt = stopText(V.si);
		if (u && V.unlock.by != V.host) line(Tx("{0}{1}", T_in(Tx("Tack, {0}, f\232r att du l\214ste upp! ", V.unlock.who)), txt));
		else line(Tx("{0}", txt));
		V.nseenStops++; V.settMask |= 1 << V.si;
		V.stay = talkS(&V.line, V.si == 1);   /* (driftcentralens text har regissörens 🎬 i JS) */
		logg(LOGG_PERSON, -1, V.host, "Rundvisningen: {0} ({1})", STOP_TITLE[V.si], vaning_et(stopF(V.si)));
	}
}
static int nextStop(int from) { int i = from; while (i < NSTOPS - 1 && stopF(i) < 0) i++; return i; }
static void finish(const char *how)
{
	Person *g = byId(V.guest), *b = byId(V.host);
	V.ph = VP_DONE;
	if (!V.ended[0]) strncpy(V.ended, how, 15);
	relock();
	if (g)
	{
		g->touring = 0;
		if (g->state == P_OFFICE && !g->evac) { releaseSpot(g); setTrip(g, g->exitFloor, "Tackar f\232r rundvisningen och g\214r", 1); }
	}
	if (b) { b->touring = 0; if (b->timer > 1) b->timer = 1; }
	if (V.nseenStops)
	{
		char lista[3 * 32 + 8];
		const char *what = "";
		int i, len = 0;
		lista[0] = 0;
		for (i = 0; i < V.nlog; i++)
		{
			Text t = Tx("{0}", V.log[i]);
			int a = len;
			len += snprintf(lista + len, sizeof(lista) - len, "%s%s", i ? ", " : "", T_str(&t));
			if (len >= (int)sizeof(lista)) len = sizeof(lista) - 1;
			if (lista[a + (i ? 2 : 0)] >= 'A' && lista[a + (i ? 2 : 0)] <= 'Z') lista[a + (i ? 2 : 0)] += 32;   /* (toLowerCase) */
		}
		if (V.nlog) what = T_in(Tx(" och fick se {0}", lista));
		dag_handelse(NOTIS_INFO, Tx("Rundvisningen"), Tx("{0} visade runt: {1} stopp{2}.{3}", b ? b->name : guideName(), taltext(V.nseenStops), what,
			V.sub ? T_in(Tx(" {0} sk\232tte disken under tiden.", "Kicki")) : ""));
	}
	logg(LOGG_SYS, -1, -1, "Rundvisningen \212r {0}", !strcmp(how, "klar") ? "slut" : how);
}

void visningTick(double dt)
{
	double h = hour();
	Person *b, *g, *k, *gr[2];
	Omvag *d;
	int f, i, n;
	if (!V.finns) return;
	if (V.ph == VP_ORDER)
	{
		if (!startable(h, V.now)) return;
		b = guideNow(h, V.now);
		if (!b)
		{
			const char *why;
			b = standIn(&why);
			if (S.chiefOn) beslut_info("visning", -1, -1, Tx("{0} tar rundvisningen", b->name), Tx("{0}", why), Tx("{0} tar rundvisningen", b->name));
		}
		if (b->onBreak) { b->onBreak = 0; b->breakWhere = MAL_INGEN; speak(b, "Rundvisning nu? Rasten f\214r v\212nta!"); }
		V.host = b->id; V.ph = VP_CALL; b->touring = 1; V.callAt = S.t + KICKI_S; V.callUntil = S.t + 7;
		V.sub = needsSub(b);
		V.guest = spawnGuest()->id;
		if (V.sub)
		{
			speak_v(b, "Hej, {0} p\214 Tornet \320 kan ni skicka en vikarie till disken?", b->name);
			logg(LOGG_PERSON, -1, b->id, "{0} ringer Kontorsservice: {1} ska sk\232ta receptionen under rundvisningen", b->name, "Kicki");
			V.line = Tx("Hej! Jag ringer bara efter en vikarie till disken \320 sedan g\214r vi."); V.lineN++;
		}
		else
		{
			V.callUntil = S.t;
			V.line = Tx("Hej! Jag heter {0} \320 i dag \212r det jag som visar dig runt. Vi b\232rjar i entr\216n.", b->name); V.lineN++;
		}
		return;
	}
	if (V.ph == VP_CALL)
	{
		if (!V.sub) { V.ph = VP_SWAP; return; }
		if (S.t < V.callAt) return;
		k = kicki();
		if (!k && kickiIndex() >= 0) k = spawnCrew(kickiIndex(), 0, V_LOBBY);
		if (k) { V.kicki = k->id; pev(k, "Ska sk\232ta receptionen medan {0} visar runt", guideName()); }
		V.ph = VP_SWAP;
		return;
	}
	b = byId(V.host); g = byId(V.guest); k = kicki();
	if (V.ph == VP_SWAP)
	{
		if (!b || !g) { finish("avbruten"); return; }
		if (S.fire.finns || alarmHeist()) return;
		if (V.sub && (!k || k->floor != V_LOBBY || k->state != P_OFFICE)) return;
		b->touring = 1; g->touring = 1; b->onBreak = 0;
		if (V.sub && k) speak(k, "Hej! Kicki fr\214n Kontorsservice \320 jag tar disken!");
		V.si = 0; V.detour.finns = 0;
		toStop("");
		return;
	}
	if (V.ph == VP_DONE)
	{
		if (!k && (!b || !V.sub || atPostPublic(b) || b->state == P_AWAY)) V.finns = 0;
		return;
	}
	if (!b) { finish("avbruten"); return; }
	if (!g || g->state == P_AWAY || (g->leaving && !g->evac && g->state != P_ASSEMBLY)) { finish("avbruten"); return; }
	if (k && crewAlarm() && !V.kickiSaid && k->floor == V_LOBBY)
	{
		V.kickiSaid = 1;
		if (S.fire.finns) speak(k, "Lugnt, lugnt \320 den h\212r v\212gen ut!");
		else speak_v(k, "Oj, larm! Jag har koll h\212r \320 {0}, forts\212tt du!", b->name);
	}
	if (!crewAlarm()) V.kickiSaid = 0;
	if (alarmHeist()) { V.paused = 1; return; }
	if (V.paused) { V.paused = 0; V.detour.finns = 0; toStop("Puh! Det var nog det mest sp\212nnande som h\212nt i det h\212r huset. N\214 \320 var var vi?"); return; }
	d = &V.detour;
	if (!d->finns && V.si < NSTOPS - 1 && !V.ended[0] && V.nlog < DETOURS)
	{
		Omvag nd;
		if (happening(b->state == P_OFFICE ? b->floor : -1, V.ph == VP_AT && V.stay > 0, &nd) && nd.f != -1)
		{
			if (V.nseen < 8) strcpy(V.seen[V.nseen++], nd.k);
			if (nd.f == -2) { d->finns = 0; return; }
			*d = nd;
			if (V.ph == VP_AT) V.si = nextStop(V.si + 1);
			toStop(T_in(Tx("{0}!", detourOj(d))));
			return;
		}
	}
	if (d->finns && !d->at && detourOver(d))
	{
		const char *m = detourMissed(d);
		d->finns = 0;
		toStop(m[0] ? m : "Det hann ta slut innan vi kom fram. N\214, var var vi?");
		return;
	}
	f = d->finns ? d->f : stopF(V.si);
	if (V.ph == VP_GO)
	{
		int alla = 1;
		V.goT += dt;
		if (f < 0 || inFireZone(f))
		{
			if (d->finns) { d->finns = 0; toStop("Dit g\214r vi inte nu. N\214, var var vi?"); return; }
			if (V.si >= NSTOPS - 1) { finish(V.ended[0] ? V.ended : "klar"); return; }
			V.si = nextStop(V.si + 1); toStop(stopWay(V.si));
			return;
		}
		n = group(gr);
		for (i = 0; i < n; i++)
		{
			Person *p = gr[i];
			if (p->state == P_OFFICE && !there(p, f) && !p->evac && !inFireZone(f)) { char w[64]; snprintf(w, sizeof(w), "Rundvisning: %s", d->finns ? detourTitle(d) : STOP_TITLE[V.si]); releaseSpot(p); setTrip(p, f, w, 0); }
		}
		if (!d->finns && !V.unlock.finns && closedStop(f, h)) line(Tx("{0}", startUnlock(f)));
		if (V.unlock.finns && !d->finns && V.unlock.f == f && V.unlock.ph != U_OPEN)
		{
			Person *kp = byId(V.unlock.by);
			if (!kp || !fri(kp)) { V.unlock.ph = U_OPEN; V.unlock.by = V.host; }
			else if (there(kp, f)) { V.unlock.ph = U_OPEN; speak(kp, f == V_STATION ? "S\214 \320 sp\212rrarna \212r \232ppna!" : "S\214 d\212r, nu \212r det \232ppet \320 f\232r er!"); }
		}
		for (i = 0; i < n; i++) if (!there(gr[i], f)) alla = 0;
		if (alla && !(V.unlock.finns && !d->finns && V.unlock.f == f && V.unlock.ph != U_OPEN)) { arrived(); return; }
		if (V.goT > GO_MAX)
		{
			if (there(b, f)) { arrived(); return; }
			if (V.goT > GO_MAX * 3) { finish("avbruten"); return; }
		}
		return;
	}
	if (d->finns)
	{
		V.stay -= dt;
		if (detourOver(d) || (V.stay <= 0 && !d->hold) || V.stay <= -DETOUR_MAX * 4)
		{
			int over = detourOver(d);
			d->finns = 0;
			toStop(over ? "D\212r \320 nu \212r det \232ver. N\214, var var vi?" : "Det h\212r tar en stund, s\214 vi g\214r vidare. N\214, var var vi?");
		}
		return;
	}
	V.stay -= dt;
	if (V.stay > 0) return;
	if (V.si >= NSTOPS - 1) { finish(V.ended[0] ? V.ended : "klar"); return; }
	V.si = nextStop(V.si + 1);
	toStop(stopWay(V.si));
}

/* var guiden och gästen står vid ett stopp: synligt i hallen, guiden närmast korridoren och gästen bredvid */
int visningSpotX(Person *p, int f, double *x, int *face, const char **desc)
{
	int isB;
	if (!V.finns || !onTour(p)) return 0;
	isB = p->id == V.host;
	*x = f == V_LOBBY ? (isB ? 300 : 322) : K_DOOR_X + (isB ? 26 : 48);
	*face = isB ? 1 : -1;
	*desc = isB ? "Visar runt \320 ber\212ttar f\232r g\212sten" : T_in(Tx("Lyssnar p\214 {0}", guideName()));
	return 1;
}
/* gästen stannar så länge rundvisningen pågår (guestNext) */
int guestNext(Person *p, Nasta *n)
{
	if (p->touring && V.finns) { NASTA_INGEN(n); return 1; }
	n->ok = 1; n->f = p->exitFloor; n->why = "Tackar f\232r rundvisningen och g\214r"; n->leaving = -1;
	return 1;
}
const char *visning_stopTitle(void)
{
	if (!V.finns) return "";
	if (V.detour.finns) return detourTitle(&V.detour);
	return V.si >= 0 && V.si < NSTOPS ? STOP_TITLE[V.si] : "";
}
int visning_fas(void) { return V.finns ? V.ph : -1; }
double visning_t0(void) { return V.finns ? V.t0 : -1; }
int visning_kanGaVidare(void) { return V.finns && V.ph == VP_AT && !V.detour.finns; }
/* vad guiden säger i panelen medan rundvisningen är beställd (paint i intro.js) */
const char *visning_bestalld(const char **vem)
{
	double h = hour();
	int next = nextGuide(h), i;
	Person *desk = 0, *nextP = next >= 0 ? crewPersonPublic(next) : 0;
	for (i = 0; i < PERSONAL; i++) if (guide(i)) { Person *p = crewPersonPublic(i); if (p && atPostPublic(p)) { desk = p; break; } }
	*vem = next >= 0 ? personal[next].namn : "Berit";
	if (!desk && !(nextP && nextP->state != P_AWAY)) return "Det ordnar jag! Mitt pass har inte b\232rjat \212n \320 jag visar dig runt s\214 fort jag har kommit och satt mig i receptionen.";
	if (!desk || desk->crewId == next) return "Det ordnar jag! Jag b\232rjar s\214 fort jag sitter i receptionen.";
	*vem = desk->name;
	return T_in(Tx("G\212rna! Men mitt pass slutar snart \320 {0} visar dig runt n\212r hon har b\232rjat.", *vem));
}
