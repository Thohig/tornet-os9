/*
 * Hunden som rymmer (dog.js): en pudel sliter sig ur kopplet (eller smiter ur kenneln på Vovve Spa) och åker hiss
 * runt i huset. Ägaren eller hundfrisören och vaktmästaren jagar den och fångar den när den står still. Driftchefen
 * kan spärra hissarna på våningen där hunden är.
 */
#include <stdio.h>
#include <string.h>

#include <ctype.h>

#include "karna.h"

static Strom *HU_;                        /* stream('hunden') */
void hund_init(void) { if (!HU_) HU_ = strom("hunden"); }

static const char *const DOG_NAMES[7] = { "Fifi", "Pompe", "Trissan", "Sixten", "Bella", "Kajsa", "Lord Bubbel" };
const char *dogName(void) { return DOG_NAMES[S.dog.namn]; }
/* vad hunden gör när den stannar */
static const char *const SNIFF[8] = { "Nosar p\214 en krukv\212xt", "\200ter upp n\214gons munk", "G\232mmer sig bakom en papperskorg", "Sk\212ller p\214 hissd\232rrarna",
	"Jagar sin egen svans", "Rullar sig p\214 mattan", "H\212lsar glatt p\214 alla", "Dricker ur n\214gons kaffekopp" };
#define CATCH_T 2.5
#define DOG_TIRED_S 200.0
#define DOG_LOCK_S 60.0

static int floorWithTag(unsigned long tag)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & tag) return f;
	return -1;
}
#define SPA floorWithTag(TAG_SPA)

int dogPossible(void) { return SPA >= 0 && !S.dog.finns && !S.fire.finns && S.power; }
int dogStill(Person *p) { return p->state == P_OFFICE || p->state == P_WAIT; }
int dogLockFloor(void) { return S.dog.finns && S.dog.ph == DG_LOOSE && S.dog.lock ? S.dog.f : -1; }

/* hundens nästa beslut: en ny våning som en hiss härifrån går till direkt, eller stanna (n->ok = 0) */
void dogNext(Person *p, Nasta *n)
{
	int k, f, opts[V_FLOORS], no = 0, here = p->floor;
	char has[V_FLOORS];
	NASTA_INGEN(n);
	if (!S.dog.finns || S.dog.ph != DG_LOOSE || S.dog.lock || S.dog.tired) return;
	memset(has, 0, sizeof(has));
	for (k = 0; k < HISSAR; k++)
	{
		const Hissdata *d = S.elevators[k].def;
		if (d->freight || !((S.elevators[k].stops >> here) & 1)) continue;
		for (f = 0; f < V_FLOORS; f++) if (((S.elevators[k].stops >> f) & 1) && f != here && !inFireZone(f) && f != V_SKY) has[f] = 1;
	}
	for (f = 0; f < V_FLOORS; f++) if (has[f]) opts[no++] = f;
	if (!no) return;
	n->ok = 1; n->f = opts[s_pick(HU_, no)]; n->why = T_in(Tx("Springer till {0}", vaning_et(n->f))); n->leaving = 0;
}
/* hundens plats i hallen när den stannar (drar slumptal som dogSpot) */
const Plats *dogSpot(Person *p)
{
	double x;
	int face;
	p->task = SNIFF[s_pick(HU_, 8)];
	x = s_rand(HU_, 380, 560);
	face = s_rng(HU_) < 0.5 ? 1 : -1;
	folk_egen(p, x, PLATS_STAND, face, SYNS_HALL);
	return folk_desc(p, p->task);
}
/* den som jagar hunden: dit hunden är (n->ok = 0: stanna) */
void chaseNext(Person *p, Nasta *n)
{
	NASTA_INGEN(n);
	if (!S.dog.finns || S.dog.ph != DG_LOOSE) { p->chase = 0; return; }
	if (p->floor == S.dog.f || inFireZone(S.dog.f)) return;
	n->ok = 1; n->f = S.dog.f; n->why = T_in(Tx("Jagar {0} \320 hunden \212r p\214 {1}", dogName(), vaning_et(S.dog.f))); n->leaving = 0;
}
const Plats *chaseSpot(Person *p)
{
	Person *dog = S.dog.finns ? personById(S.dog.dog) : 0;
	double x = dog && dog->floor == p->floor ? (dog->x - 30 > 300 ? dog->x - 30 : 300) : 360;
	folk_egen(p, x, PLATS_STAND, 1, SYNS_HALL);
	return folk_desc(p, S.dog.finns ? T_in(Tx("Ropar p\214 {0}", dogName())) : "Andas ut");
}
double dogTimer(void) { return s_rand(HU_, 4, 8) * (1 + (S.dog.finns ? S.dog.stops : 0) * 0.15); }
void dogArrived(Person *p) { if (S.dog.finns) { S.dog.stops++; fx(p->x, 0, "VOFF!", 0xffffff, 1.2, 0); } }

int startDog(void)
{
	Person *owner = 0, *chaser, *dog;
	int i, f, namn;
	Nasta first;
	if (!dogPossible()) return 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (!p->dead && (p->cargo.kind == LAST_PUDEL || p->cargo.kind == LAST_RAGGIG) && (p->state == P_WAIT || p->state == P_TOQUEUE)
			&& !p->role && !inFireZone(p->floor)) { owner = p; break; }
	}
	f = owner ? owner->floor : SPA;
	namn = (int)s_pick(HU_, 7);   /* (hundens namn: DOG_NAMES) */
	dog = makePersonBlank(SORT_VIS, f, owner ? owner->x + 14 : 300);
	dog->name = DOG_NAMES[namn];
	memset(&dog->look, 0, sizeof(dog->look));
	dog->look.skin = dog->look.shirt = dog->look.pants = dog->look.hairC = 0xf2f2f2; dog->look.tieC = 0xff4fa3;
	dog->kg = owner && owner->cargo.kind ? owner->cargo.kg : 8;
	dog->fit = 0; dog->speedMul = 1.7; dog->depth = -1; dog->patience = 999; dog->space = 9; dog->polite = 0;
	dog->role = ROLL_HUND; dog->dog = 1;
	{
		static char titel[TEXT_VARDE];   /* (en hund i taget) */
		if (owner) { strncpy(titel, T_in(Tx("Pudel \320 {0}s", owner->name)), sizeof(titel) - 1); titel[sizeof(titel) - 1] = 0; }
		dog->title = owner ? titel : "Pudel fr\214n kenneln p\214 Vovve Spa";
	}
	dog->task = SNIFF[0];
	chaser = owner;
	if (owner)
	{
		double x = owner->x;
		owner->cargo.kind = LAST_INGEN; owner->cargo.kg = 0;
		owner->chase = 1;
		{ Text t = Tx("Ropar p\214 {0}", dogName()); setTrip(owner, owner->floor, T_str(&t), 0); } owner->x = x;
		{
			char stor[24];
			int k;
			for (k = 0; DOG_NAMES[namn][k] && k < 23; k++) stor[k] = (char)toupper((unsigned char)DOG_NAMES[namn][k]);
			stor[k] = 0;
			pev(owner, "{0} slet sig ur kopplet! {1}! KOM HIT!", DOG_NAMES[namn], stor);
		}
	}
	else
	{
		chaser = makePerson(SORT_STAFF, SPA, 420, 0);
		chaser->role = ROLL_HUNDFRISOR; chaser->chase = 1; chaser->title = "Hundfris\232r p\214 Vovve Spa"; chaser->exitFloor = V_LOBBY;
		chaser->state = P_OFFICE; chaser->timer = 0.5;
		folk_egen(chaser, 420, PLATS_STAND, -1, SYNS_HALL);
		folk_desc(chaser, T_in(Tx("Ropar p\214 {0}", DOG_NAMES[namn])));
		folk_add(chaser);
		pev(chaser, "{0} smet ut ur kenneln! Efter henne!", DOG_NAMES[namn]);
	}
	folk_add(dog);
	memset(&S.dog, 0, sizeof(S.dog));
	S.dog.finns = 1; S.dog.t0 = S.t; S.dog.ph = DG_LOOSE; S.dog.dog = dog->id; S.dog.owner = chaser ? chaser->id : -1; S.dog.jan = -1;
	S.dog.f = f; S.dog.kennel = !owner; S.dog.outTrip = -1; S.dog.namn = namn; S.dog.floors = 1UL << f;
	dogNext(dog, &first);
	setTrip(dog, first.ok ? first.f : V_LOBBY, first.ok ? first.why : "Springer!", 0);
	fx(dog->x, 0, "VOFF!", 0xffffff, 1.4, 0);
	if (owner) logg(LOGG_ALERT, -1, dog->id, "{0} sliter sig ur kopplet hos {1} p\214 {2} \320 hunden \212r l\232s i huset!", dog->name, pnamn(owner), vaning_et(f));
	else logg(LOGG_ALERT, -1, dog->id, "Pudeln {0} smiter ut ur kenneln p\214 Vovve Spa ({1}) \320 hunden \212r l\232s i huset!", dog->name, vaning_et(f));
	incidentStarted(f);
	return 1;
}

int setDogLock(int lock)
{
	Person *dog;
	if (!S.dog.finns || S.dog.ph != DG_LOOSE || S.dog.lock == !!lock) return 0;
	S.dog.lock = (char)!!lock;
	if (lock) logg(LOGG_ALERT, -1, -1, "Hissarna p\214 {0} tar inga nya \320 {1} ska inte komma d\212rifr\214n", vaning_et(S.dog.f), dogName());
	else logg(LOGG_ALERT, -1, -1, "Hissarna p\214 {0} g\214r som vanligt igen", vaning_et(S.dog.f));
	dog = personById(S.dog.dog);
	if (lock && dog && dog->state == P_WAIT) setTrip(dog, dog->floor, "Hissen kommer inte \320 nosar runt i hallen", 0);
	rebuildPicks();
	return 1;
}

static void finish(Person *by, int caught)
{
	Person *dog = personById(S.dog.dog), *owner = personById(S.dog.owner), *jan = personById(S.dog.jan);
	int i;
	S.dog.ph = DG_DONE;
	dutyDone(jan);
	if (dog) { int queued = dog->state == P_WAIT; releaseSpot(dog); dog->dead = 1; dog->state = P_AWAY; if (queued) rebuildPicks(); }
	if (owner)
	{
		owner->cargo.kind = LAST_PUDEL; owner->cargo.kg = 8;
		if (S.dog.kennel) { char rn[40]; snprintf(rn, sizeof(rn), "%s (rymlingen)", dogName()); last_namn(owner, rn); } else last_namn(owner, "pudel i koppel");
		owner->chase = 0;
		if (owner->state == P_OFFICE) owner->timer = 0;
		if (caught) pev(owner, "\200ntligen! {0} \212r f\214ngad \320 hem nu, och kopplet sitter KVAR", dogName());
		else pev(owner, "{0} sprang ut p\214 gatan \320 d\212r \212r hon!", dogName());
	}
	for (i = 0; i < S.npeople; i++) if (S.people[i]->chase && S.people[i] != owner) S.people[i]->chase = 0;
	{
		int n = 0, f;
		const char *sec = taltext(jsround(S.t - S.dog.t0)), *line, *vem;
		for (f = 0; f < V_FLOORS; f++) if ((S.dog.floors >> f) & 1) n++;
		vem = by && by->id == S.dog.owner ? (S.dog.kennel ? "hundfris\232ren" : "\212garen") : by ? by->name : "n\214gon";
		line = caught ? T_in(Tx("{0} f\214ngade {1} p\214 {2}", vem, dogName(), vaning_et(S.dog.f))) : T_in(Tx("{0} sprang ut genom entr\216n och hittades p\214 gatan", dogName()));
		logg(LOGG_ALERT, -1, -1, "{0} efter {1} s", line, sec);
		incidentOverT(INC_DOG, Tx("{0} \212r f\214ngad", dogName()), Tx("{0}{1}", T_in(Tx("{0} var l\232s i {1} s, hann till {2} {3} och \214kte hiss {4} {5} \320 {6}.", dogName(), sec, taltext(n),
			n == 1 ? "v\214ning" : "v\214ningar", taltext(S.dog.rides), S.dog.rides == 1 ? "g\214ng" : "g\214nger", line)),
			S.dog.lock ? " Hissarna p\214 hundens v\214ning var sp\212rrade en stund." : ""), S.dog.f, -1);
	}
}

static Person *callDog(void) { return callJanitor(DUTY_DOG, S.dog.f, UNDEF, 0); }

void dogTick(double dt)
{
	Person *dog, *jan, *near = 0;
	int was, i;
	if (!S.dog.finns) return;
	dog = personById(S.dog.dog);
	if (S.dog.ph == DG_DONE)
	{
		for (i = 0; i < S.npeople; i++) if (S.people[i]->chase && !S.people[i]->dead) return;
		S.dog.finns = 0;
		return;
	}
	if (!dog) { finish(0, 0); return; }
	was = S.dog.f;
	if (dog->state != P_RIDE && dog->state != P_BOARDING) S.dog.f = dog->floor;
	if (dog->state == P_RIDE && dog->car && S.dog.outTrip != dog->trips) { S.dog.outTrip = dog->trips; S.dog.rides++; }
	if (S.dog.f != was) S.dog.floors |= 1UL << S.dog.f;
	if (S.dog.f != was)
		for (i = 0; i < S.npeople; i++) if (S.people[i]->chase && S.people[i]->state == P_OFFICE) S.people[i]->timer = 0;
	jan = personById(S.dog.jan);
	if (!jan || jan->dutyKind != DUTY_DOG) { jan = callDog(); S.dog.jan = jan->id; }
	else moveDuty(jan, S.dog.f, 0);
	if (!S.dog.tired && S.t - S.dog.t0 > DOG_TIRED_S && dog->state != P_RIDE && dog->state != P_BOARDING)
	{
		S.dog.tired = 1;
		logg(LOGG_ALERT, -1, dog->id, "{0} \212r tr\232tt och l\212gger sig p\214 {1}", dogName(), vaning_et(dog->floor));
		if (dog->state == P_WAIT) { setTrip(dog, dog->floor, "Tr\232tt \320 l\212gger sig i hallen", 0); rebuildPicks(); }
	}
	if (dogStill(dog))
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (!p->dead && p->floor == dog->floor && p->state == P_OFFICE && (p->chase || onDuty(p, DUTY_DOG))) { near = p; break; }
		}
	S.dog.catchT = near ? S.dog.catchT + dt : 0;
	if (near && S.dog.catchT >= CATCH_T) finish(near, 1);
}

/* hundfrisörens nästa beslut: tillbaka till kenneln med hunden, sedan in i salongen */
void groomerNext(Person *p, Nasta *n)
{
	if (p->chase) { chaseNext(p, n); return; }
	NASTA_INGEN(n);
	if (p->cargo.kind && SPA >= 0)
	{
		if (p->floor != SPA) { n->ok = 1; n->f = SPA; n->why = T_in(Tx("B\212r tillbaka {0} till kenneln", last_text(p))); n->leaving = 0; return; }
		p->cargo.kind = LAST_INGEN; p->cargo.kg = 0;
		pev(p, "Pudeln \212r tillbaka i kenneln \320 och d\232rren \212r L\201ST");
		releaseSpot(p); p->dead = 1;
		return;
	}
	if (SPA >= 0) { n->ok = 1; n->f = SPA; n->why = "Tillbaka till salongen"; n->leaving = 0; }
	else { n->ok = 1; n->f = p->exitFloor; n->why = "Tillbaka till jobbet"; n->leaving = -1; }
}
void dogReset(void) { S.dog.finns = 0; }

/* registrets delar för folket: arrive, blocks */
int dogArrive(Person *p)
{
	if (p->dog) { p->timer = dogTimer(); dogArrived(p); return 1; }
	if (p->chase || p->role == ROLL_HUNDFRISOR) { p->timer = 1.5; return 1; }
	return 0;
}
int dogBlocks(Person *p)
{
	return p->floor == dogLockFloor() && p->state != P_RIDE && p->state != P_BOARDING && !p->chase && !p->dutyKind;
}

/* driftchefen: låter hunden springa, och spärrar hissarna på dess våning när den sprungit runt en stund */
void dogChiefTick(int on)
{
	Person *dog;
	if (!S.dog.finns || S.dog.ph == DG_DONE) { beslut_slut("dog"); }
	if (!on || !chef_fri("dog") || !S.dog.finns || S.dog.ph != DG_LOOSE || S.t - S.dog.t0 < 2) return;
	if (!har_beslut("dog"))
	{
		beslut("dog", INC_DOG, -1, Tx("L\214ter hunden springa"), Tx("vaktm\212staren hj\212lper till att jaga {0} \320 hissarna g\214r som vanligt s\214 l\212nge", dogName()), Tx("F\214nga {0}, n\214gon!", dogName()));
		return;
	}
	dog = personById(S.dog.dog);
	if (!S.dog.lock && S.t - S.dog.t0 > DOG_LOCK_S && dog && dogStill(dog) && setDogLock(1))
		beslut("dog", INC_DOG, -1, Tx("Sp\212rrar hissarna p\214 {0}", vaning_et(S.dog.f)), Tx("{0} har sprungit runt i \232ver en minut \320 p\214 en v\214ning \212r hon l\212tt att f\214nga, och den som v\212ntar d\212r f\214r ta trappan", dogName()), Tx("St\212ng hissarna p\214 {0}!", vaning_et(S.dog.f)));
}
