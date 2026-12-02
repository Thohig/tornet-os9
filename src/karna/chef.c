/*
 * Driftchefen (chief.js) en lugn dag: väcker personalen på rast när ett larm går, startar extrafläkten när en
 * motor går varm och beställer service för en sliten hiss när det är lugnt. Besluten skrivs till loggen i
 * steg 5; incidenternas beslut kommer i steg 4.
 */
#include "karna.h"
#include <stdio.h>
#include <string.h>

#include "drift.h"

#define SVC_WEAR 0.62
#define SVC_MAX 2
#define WARM_AT 0.8

static struct { int alarmed, svcN; double svcT, stormT, fireT0, rushT; char stratByChief, heistWait, heistPlan, heistSignal; char seenBroken[HISSAR], seenMedic, seenCall; } C;

int crewAlarm(void);
void startFan(Hiss *e);
void orderService(Hiss *e);

void chiefRoll(void) { C.svcN = 0; }
void chiefReset(void) { memset(&C, 0, sizeof(C)); C.stormT = -99; C.fireT0 = UNDEF; beslut_tom(); }

static void lookUpOnBreak(void)
{
	int i;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->crewId >= 0 && p->state == P_OFFICE && p->onBreak) p->timer = 0;
	}
}

/* stormen: full fart tills det blåser upp, svajläge när linorna börjar slå, normal drift när det mojnar */
#define SWAY_AT 0.5
#define CALM_AT 0.38
static void stormChief(void)
{
	double w, u;
	if (!S.storm.finns || !chef_fri("storm")) return;
	w = windAt(); u = (S.t - S.storm.t0) / S.storm.len;
	if (S.storm.mode == SM_NONE && w > SWAY_AT && u < 0.75 && S.t - C.stormT > 6)
	{
		C.stormT = S.t; setStormMode(SM_SWAY);
		beslut("storm", INC_STORM, -1, Tx("Svajl\212ge"), Tx("vinden passerade {0} m/s \320 de h\232ga hissarna saktar in innan linorna b\232rjar sl\214 i schaktet", taltext((long)windMs())),
			Tx("Svajl\212ge! Sakta i h\232ga zonen."));
	}
	else if (S.storm.mode == SM_SWAY && w < CALM_AT && u > 0.5 && S.t - C.stormT > 6)
	{
		C.stormT = S.t; setStormMode(SM_NONE);
		beslut("storm", INC_STORM, -1, Tx("Normal drift igen"), Tx("vinden har mojnat till {0} m/s", taltext((long)windMs())), Tx("Det mojnar \320 full fart igen."));
	}
	else if (!har_beslut("storm"))
	{
		beslut("storm", INC_STORM, -1, Tx("Full fart s\214 l\212nge"), Tx("svajl\212ge f\232rst n\212r det bl\214ser \232ver {0} m/s", taltext(16)), Tx("Vi k\232r p\214 tills det bl\214ser upp."));
	}
}

/* brand: larmet återkallar hissarna; ligger branden högt kör hissarna under brandzonen folk ut */
static void fireTick_(void)
{
	if (!S.fire.finns || !chef_fri("fire") || har_beslut("fire")) return;
	if (!DEF(C.fireT0)) C.fireT0 = S.t;
	if (S.t - C.fireT0 < 3) return;
	if (S.fire.floor - 2 - V_LOBBY >= 3 && S.fire.mode != FM_ZONE)
	{
		setFireMode(FM_ZONE);
		beslut("fire", INC_FIRE, -1, Tx("Brandzon: hissarna k\232r E\320{0}", vaning_et(S.fire.floor - 2)),
			Tx("branden \212r p\214 {0}, h\232gt upp \320 hissarna under zonen kan k\232ra ut folk medan de \232ver tar trappan", vaning_et(S.fire.floor)),
			Tx("Brandzon! Hissarna under {0} k\232r.", vaning_et(S.fire.floor - 1)));
	}
	else beslut("fire", INC_FIRE, -1, Tx("Alla hissar \214terkallade"),
		Tx("branden \212r p\214 {0}, f\232r n\212ra entr\216n f\232r att k\232ra hissar under den \320 alla tar trappan", vaning_et(S.fire.floor)),
		Tx("Alla hissar ner \320 trapporna g\212ller!"));
}

/* strömavbrott: reservkraften och auto-räddningen (ambulansen först, sedan fullaste hissen) */
static void powerTick(void)
{
	int trapped = 0, k;
	if (!S.outage.finns || !chef_fri("power")) return;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].mode == M_NORMAL || S.elevators[k].mode == M_RECALL) trapped += S.elevators[k].npass;
	if (!DEF(S.outage.genAt) && S.t - S.outage.t0 > 3)
	{
		if (trapped)
		{
			startGenerator();
			beslut("power", INC_POWER, -1, Tx("Reservkraften startas"), Tx("{0} sitter fast \320 reservkraften r\212cker till att n\232ds\212nka en hiss i taget", taltext(trapped)),
				Tx("Starta reservkraften!"));
		}
		else if (!har_beslut("power"))
		{
			beslut("power", INC_POWER, -1, Tx("V\212ntar ut avbrottet"), Tx("ingen sitter fast i hissarna \320 reservkraften beh\232vs inte"), Tx("Ingen fast \320 vi v\212ntar."));
		}
	}
	if (S.outage.gen && !S.outage.autoR)
	{
		toggleAutoRescue(1);
		beslut("power", INC_POWER, -1, Tx("Auto-r\212ddning"), Tx("reservkraften \212r ig\214ng \320 ambulanspersonalen f\232rst, sedan den fullaste hissen"), Tx("N\232ds\212nk \320 fullaste hissen f\232rst."));
	}
}

static void heatTick(void)
{
	double h = hour();
	int rush = (h >= 7 && h < 10.3) || (h >= 15.8 && h < 18.6), k;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		char nyckel[12];
		sprintf(nyckel, "heat%d", k);
		if (e->fan || !chef_fri(nyckel) || e->mode == M_DEAD) continue;
		sprintf(nyckel, "heat%d", k);
		if (e->hot)
		{
			startFan(e);
			beslut(nyckel, INC_HEAT, k, Tx("Extrafl\212kten i {0}", e->name), Tx("motorn \212r \232verhettad ({0} \241C) \320 fl\212kten kyler ungef\212r fyra g\214nger snabbare", taltext(jsround(35 + e->heat * 65))),
				Tx("Fl\212kten p\214 i {0}!", e->name));
		}
		else if (rush && e->heat >= WARM_AT + 0.12 && e->mode == M_NORMAL)
		{
			startFan(e);
			beslut(nyckel, INC_HEAT, k, Tx("Extrafl\212kten i {0}", e->name), Tx("motorn g\214r varm ({0} \241C) mitt i rusningen \320 kyler innan skyddet l\232ser ut", taltext(jsround(35 + e->heat * 65))),
				Tx("{0} g\214r varm \320 fl\212kten p\214.", e->name));
		}
	}
}

static int calm(double h) { return (h >= 10.3 && h < 11.2) || (h >= 13.6 && h < 15.6) || (h >= 19.5 && h < 21.5); }

static void serviceTick_(double dt)
{
	int k;
	Hiss *best = 0;
	C.svcT -= dt;
	if (C.svcT > 0) return;
	C.svcT = 5;
	if (C.svcN >= SVC_MAX || !calm(hour()) || S.fire.finns || !S.power || S.storm.finns) return;
	for (k = 0; k < HISSAR; k++) if (S.elevators[k].serviceAsap) return;
	for (k = 0; k < HISSAR; k++)   /* (sort på slitage, högst först: den första med högst) */
	{
		Hiss *x = &S.elevators[k];
		if (x->mode == M_NORMAL && !x->hold && !x->indep && !x->serviceAsap && x->wear >= SVC_WEAR && (!best || x->wear > best->wear)) best = x;
	}
	if (!best) return;
	C.svcN++;
	orderService(best);
	beslut("service", -1, best->id, Tx("Service f\232r {0}", best->name), Tx("slitaget \212r {0} % \320 b\212ttre en service nu i lugnet \212n ett hissfel i rusningen", taltext(jsround(best->wear * 100))),
		Tx("Ring teknikern \320 {0} beh\232ver service.", best->name));
}

/* Rusningsläge: Smart → Rusning när kön växer i en rusning, tillbaka när den är över */
#define RUSH_WAIT 22
#define RUSH_HOLD 12
static void strategyTick(double dt)
{
	double h = hour();
	int rush = (h >= 7 && h < 10.3) || (h >= 15.8 && h < 18.6);
	if (!S.chiefStrat || !chef_fri("strategy")) return;
	if (S.strategy == STRAT_SMART && rush)
	{
		int i, n = 0;
		double sum = 0, avg;
		for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) { n++; sum += S.t - S.people[i]->waitStart; }
		avg = n >= 6 ? sum / n : 0;
		C.rushT = avg > RUSH_WAIT ? C.rushT + dt : 0;
		if (C.rushT > RUSH_HOLD)
		{
			C.rushT = 0; C.stratByChief = 1; changeStrategy(STRAT_PEAK);
			beslut("strategy", -1, -1, Tx("Byter till {0}", "RUSNING"), Tx("{0} v\212ntar i snitt {1} s \320 rusningsl\212get k\232r hissarna dit folket kommer", taltext(n), taltext(jsround(avg))),
				Tx("K\232n v\212xer \320 rusningsl\212ge!"));
		}
	}
	else if (S.strategy == STRAT_PEAK && C.stratByChief && !rush)
	{
		C.stratByChief = 0; changeStrategy(STRAT_SMART);
		beslut("strategy", -1, -1, Tx("Tillbaka till {0}", "SMART"), Tx("rusningen \212r \232ver"), Tx("Rusningen \212r \232ver \320 Smart igen."));
	}
}

/* kuppen: polisens insatsledare (INSATS i chief.js) – vänta ut dem (strömmen klipps inte), gå in via garaget */
int heistChoice(int vad);
static void heistChiefTick(void)
{
	static const char *const INSATS = "Insatsledaren";
	if (!chef_fri("heist")) return;
	if (!C.heistWait)
	{
		C.heistWait = 1;
		heistChoice(KH_WAIT); heistChoice(KH_GARAGE);
		beslut_av(INSATS, "heist", INC_HEIST, -1, Tx("Vi v\212ntar ut dem \320 str\232mmen stannar p\214"), Tx("klipper vi str\232mmen sl\212pper valvets magnetl\214s, och det \212r precis vad de vill"), Tx("Ingen klipper str\232mmen!"));
	}
	else if (!C.heistPlan && S.t - S.heist.policeAt > 12)
	{
		C.heistPlan = 1;
		beslut_av(INSATS, "heist", INC_HEIST, -1, Tx("Insatsstyrkan g\214r in via garaget"), Tx("sk\214pbilen st\214r vid lastkajen \320 utan den kommer de ingenstans"), Tx("Vi tar dem vid lastkajen."));
	}
	else if (S.heist.signal && !C.heistSignal)
	{
		Person *h = personById(S.heist.hero);
		C.heistSignal = 1;
		beslut_av(INSATS, "heist", INC_HEIST, -1, Tx("Ljussignal fr\214n taket \320 vi g\214r in tidigare"), Tx("{0} vet var de \212r", h ? h->name : "n\214gon"), Tx("Vi har kontakt \320 snart g\214r vi in!"));
	}
}

/* det chefen ser på skärmarna och berättar (watchTick, inga beslut) */
int ambulans_regi(int *f, const char **namn);
static void watchTick(void)
{
	int k, f;
	const char *namn;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		int broken = e->mode == M_BROKEN || e->mode == M_SNAPPED;
		char nyckel[12];
		sprintf(nyckel, "b%d", k);
		if (broken && !C.seenBroken[k])
		{
			C.seenBroken[k] = 1;
			if (e->mode == M_SNAPPED) beslut_info(nyckel, -1, k, Tx("Linbrott i {0}!", e->name), Tx("f\214ngapparaten h\214ller \320 teknikern larmas f\232r utrymning genom takluckan"), Tx("Linbrott i {0}!", e->name));
			else if (e->hasFault && e->fault.trapped) beslut_info(nyckel, -1, k, Tx("{0} st\214r mellan tv\214 v\214ningar", e->name), Tx("{0} sitter fast \320 teknikern g\214r f\232re allt annat", taltext(e->npass)), Tx("{0} st\214r mellan tv\214 v\214ningar", e->name));
			else beslut_info(nyckel, -1, k, Tx("{0} \212r trasig", e->name), Tx("teknikern \212r larmad \320 trafiken tar de andra hissarna"), Tx("{0} \212r trasig", e->name));
		}
		else if (!broken && C.seenBroken[k]) C.seenBroken[k] = 0;
	}
	if (ambulans_regi(&f, &namn))
	{
		if (!C.seenMedic) { C.seenMedic = 1; beslut_info("medic", -1, -1, Tx("Ambulansen f\214r f\232rtur"), Tx("{0} har svimmat p\214 {1} \320 en hiss reserveras \214t b\214ren", namn, vaning_et(f)), Tx("Ambulansen f\214r f\232rtur")); }
	}
	else C.seenMedic = 0;
	if (S.techCall.finns && !C.seenCall) { C.seenCall = 1; beslut_info("call", -1, -1, Tx("Hissjouren skickar en extra tekniker"), Tx("{0} trasiga hissar st\214r i k\232", taltext(S.techCall.n)), Tx("Hissjouren skickar en extra tekniker")); }
	if (!S.techCall.finns) C.seenCall = 0;
}

void chiefTick(double dt)
{
	int a = crewAlarm();
	if (a && !C.alarmed) lookUpOnBreak();
	C.alarmed = a;
	/* när incidenten är över gäller inte chefens beslut längre */
	if (!S.storm.finns) { beslut_slut("storm"); }
	if (!S.fire.finns) { C.fireT0 = UNDEF; beslut_slut("fire"); }
	if (!S.outage.finns) { beslut_slut("power"); }
	{
		int k;
		char nyckel[12];
		for (k = 0; k < HISSAR; k++) if (!S.elevators[k].hot && !S.elevators[k].fan) { sprintf(nyckel, "heat%d", k); beslut_slut(nyckel); }
	}
	panoChiefDone();
	/* kuppen: polisens insatsledare bestämmer (heistChiefTick: vänta ut dem och gå in via garaget) och chefen sitter bunden;
	 * på rast tar chefen inga beslut – registrets beslut rensas ändå när incidenten är över */
	if (S.heist.finns && S.heist.police && S.heist.ph != KU_DONE) heistChiefTick();
	if (heistTied() || !S.chiefOn) { gondolaChiefTick(0); dogChiefTick(0); leakChiefTick(0); crashChiefTick(0); tunnelChiefTick(0); panicChiefTick(0); partyChiefTick(0); rulltrappaChiefTick(0); return; }
	stormChief();
	fireTick_();
	powerTick();
	heatTick();
	serviceTick_(dt);
	strategyTick(dt);
	moveWindChief();
	panoChiefTick();   /* (registrets chief.tick i registrets ordning) */
	gondolaChiefTick(1);
	dogChiefTick(1);
	leakChiefTick(1);
	crashChiefTick(1);
	tunnelChiefTick(1);
	panicChiefTick(1);
	partyChiefTick(1);
	rulltrappaChiefTick(1);
	watchTick();
}
