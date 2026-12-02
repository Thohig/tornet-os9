/*
 * Incidentkorten (incui.js): ett kort per incident som pågår, i JS-versionens ordning (de farligaste först).
 */
#include <string.h>
#include <math.h>

#include "kort.h"
#include "beskriv.h"

static Kort *K;
static int nk, maxk;

static Kort *nytt(const char *nyckel, int larm, Text rubrik)
{
	Kort *k;
	if (nk >= maxk) return 0;
	k = &K[nk++];
	memset(k, 0, sizeof(*k));
	strncpy(k->nyckel, nyckel, sizeof(k->nyckel) - 1);
	k->larm = larm; k->rubrik = rubrik; k->hiss = -1; k->vaning = -1;
	return k;
}
static void rad(Kort *k, Text t) { if (k && k->nrad < KORT_RADER) k->rad[k->nrad++] = t; }
static void knapp(Kort *k, int g, int arg, Text t, int on, int off)
{
	if (!k || k->nknapp >= 6) return;
	k->knapp[k->nknapp].t = t; k->knapp[k->nknapp].g = g; k->knapp[k->nknapp].arg = arg;
	k->knapp[k->nknapp].on = on; k->knapp[k->nknapp].off = off; k->knapp[k->nknapp].why.mall = 0; k->nknapp++;
}
/* förklaringen till valet som just lades till (choice(…, { why }) i incui.js) */
static void varfor(Kort *k, Text w) { if (k && k->nknapp) k->knapp[k->nknapp - 1].why = w; }

const char *nedrakning(double sek)
{
	double s = ceil(sek);
	return oversatt(s <= 0 ? "nu" : s < 15 ? "alldeles strax" : s < 45 ? "om en halv minut" : s < 100 ? "om n\214gon minut" : "om en stund");
}

/* en knapp som visar något (ikon(show:…)/followCar/person: i incui.js) */
static void visa(Kort *k, int typ, long arg, Text t)
{
	if (!k || k->nvisa >= KORT_VISA) return;
	k->visa[k->nvisa].typ = typ; k->visa[k->nvisa].arg = arg; k->visa[k->nvisa].t = t; k->visa[k->nvisa].tips.mall = 0; k->nvisa++;
}
/* verktygstipset till visa-knappen som just lades till (ikon(…, hint) i incui.js) */
static void visa_tips(Kort *k, Text t) { if (k && k->nvisa) k->visa[k->nvisa - 1].tips = t; }
/* namnet och verktygstipset på knappen som visar k->hiss eller k->vaning */
static void visa_namn(Kort *k, Text namn, Text t) { if (k) { k->vnamn = namn; k->vtips = t; } }
static int bankvaning(void)
{
	int f;
	for (f = 0; f < V_FLOORS; f++) if (vaningsdata[f].tags & TAG_BANK) return f;
	return V_LOBBY;
}
static Person *fonsterputsaren(void)
{
	int i;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->role == ROLL_FONSTERPUTSARE && S.people[i]->crewId >= 0 && !S.people[i]->dead) return S.people[i];
	return 0;
}
static int pa_perrongen(void)
{
	int i, n = 0;
	for (i = 0; i < S.npeople; i++) if (!S.people[i]->dead && S.people[i]->state == P_PLATFORM) n++;
	return n;
}

static void brand(void)
{
	static const char *const HINT[3] = {
		"Hissarna k\232r som vanligt \320 folk \214ker rakt genom r\232ken i schakten. Farligt!",
		"Alla hissar k\232r direkt till sin hemv\214ning (oftast E), sl\212pper ut alla och st\212ngs av. Alla tar trapporna. S\212krast \320 men ingen hisstrafik alls.",
		"Hissarna k\232r bara under brandzonen. Den som ska h\232gre upp tar trapporna. Hissar ovanf\232r k\232r ner f\232rst." };
	Kort *k;
	int ute = 0, i;
	Text status;
	char extra[48];
	if (!S.fire.finns) return;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_ASSEMBLY) ute++;
	if (!S.fire.brigade) status = Tx("Brandk\214ren \212r p\214 v\212g \320 framme {0}", nedrakning(S.fire.brigadeAt - S.t));
	else if (!DEF(S.fire.outAt)) status = Tx("Brandm\212nnen \212r p\214 v\212g upp{0}", S.brigade.finns && S.brigade.car != SAKNAS ? T_in(Tx(" i brandhissen {0}", S.elevators[S.brigade.car].name)) : oversatt(" i trapphuset"));
	else status = Tx("Brandk\214ren sl\212cker \320 klart {0}", nedrakning(S.fire.outAt - S.t));
	k = nytt("fire", 1, Tx("Brand p\214 v\214ning {0}", vaning_et(S.fire.floor)));
	if (!k) return;
	k->vaning = S.fire.floor;
	visa_namn(k, Tx("Visa v\214ningen"), Tx("Kameran g\214r till v\214ningen som brinner"));
	rad(k, Tx("{0}. V\214ning {1}\320{2} utryms.", T_str(&status), vaning_et(S.fire.floor - 1), vaning_et(V_TOP)));
	extra[0] = 0;
	if (ute) { Text x = Tx(" \341 P\214 \214tersamlingsplatsen: {0}", taltext(ute)); strcpy(extra, T_str(&x)); }
	rad(k, Tx("R\232kexponerade: {0} \341 Utrymda: {1}{2}", taltext(S.fire.smoked), taltext(S.fire.evac), extra));
	k->fraga = Tx("Larmet \214terkallade hissarna \320 vill du k\232ra dem annorlunda?");
	knapp(k, GK_BRAND, FM_RECALL, Tx("Brand\214terkallning"), S.fire.mode == FM_RECALL, 0);
	knapp(k, GK_BRAND, FM_ZONE, Tx("Bara E\320{0}", vaning_et(S.fire.floor - 2 > 0 ? S.fire.floor - 2 : 0)), S.fire.mode == FM_ZONE, 0);
	knapp(k, GK_BRAND, FM_NONE, Tx("Normal drift"), S.fire.mode == FM_NONE, 0);
	k->tips = Tx(HINT[S.fire.mode == FM_RECALL ? 1 : S.fire.mode == FM_ZONE ? 2 : 0]);
}

static void kort_strom(void)
{
	Kort *k;
	int fast = 0, j;
	if (S.power || !S.outage.finns) return;
	for (j = 0; j < HISSAR; j++) if (S.elevators[j].mode == M_NORMAL) fast += S.elevators[j].npass;
	k = nytt("power", 1, Tx("Str\232mavbrott"));
	if (!k) return;
	rad(k, Tx("Str\232mmen tillbaka {0} \341 Inst\212ngda nu: {1} \341 Inst\212ngd-sek idag: {2}", nedrakning(S.outage.backAt - S.t), taltext(fast), taltext(jsround(S.stats.trappedSec))));
	k->fraga = Tx("Vad g\232r du?");
	if (S.outage.gen) knapp(k, GK_RESERV, 0, Tx("Reservkraft ig\214ng"), 1, 1);
	else if (DEF(S.outage.genAt)) knapp(k, GK_RESERV, 0, Tx("Startar {0}", nedrakning(S.outage.genAt - S.t)), 0, 1);
	else knapp(k, GK_RESERV, 0, Tx("Starta reservkraft"), 0, 0);
	knapp(k, GK_AUTO, 0, Tx("Auto-r\212ddning: {0}", S.outage.autoR ? "P\201" : "AV"), S.outage.autoR, !S.outage.gen);
	for (j = 0; j < HISSAR && k->nknapp < 6; j++)
	{
		Hiss *e = &S.elevators[j];
		if (e->mode == M_NORMAL && e->npass && !(e->state == H_DOORS && e->door >= 0.95))
			knapp(k, GK_NODSANK, j, Tx("N\232ds\212nk {0} ({1} inne)", e->name, taltext(e->npass)), 0, !incCanRescue(e));
	}
	k->tips = S.outage.busy != SAKNAS ? Tx("N\232ds\212nker hiss {0} just nu\311", S.elevators[S.outage.busy].name)
		: S.outage.gen ? Tx("V\212lj vilken hiss som ska n\232ds\212nkas nedan \320 eller sl\214 p\214 auto.")
		: S.chiefOn ? Tx("Reservkraften r\212cker till EN hiss i taget \320 driftchefen n\232ds\212nker fullaste hissen f\232rst (ambulanspersonalen allra f\232rst).")
		: Tx("Utan \214tg\212rd sitter folk fast tills str\232mmen kommer tillbaka. Reservkraften r\212cker till EN hiss i taget \320 v\212lj ordning, t.ex. fullaste f\232rst.");
}

static void storm(void)
{
	Kort *k;
	char extra[40];
	int j;
	if (!S.storm.finns) return;
	k = nytt("storm", 1, Tx("Storm \320 {0} m/s", taltext((long)windMs())));
	if (!k) return;
	extra[0] = 0;
	if (S.storm.faults) { Text x = Tx(" Vajerlarm: {0}", taltext(S.storm.faults)); strcpy(extra, T_str(&x)); }
	rad(k, Tx("De h\232ga schakten och panoramahissen p\214 fasaden svajar. Bedarrar {0}.{1}", nedrakning(S.storm.t0 + S.storm.len - S.t), extra));
	k->fraga = Tx("Hur ska hissarna k\232ras?");
	knapp(k, GK_STORM, SM_SWAY, Tx("Svajl\212ge"), S.storm.mode == SM_SWAY, 0);
	knapp(k, GK_STORM, SM_NONE, Tx("K\232r som vanligt"), S.storm.mode == SM_NONE, 0);
	k->tips = S.storm.mode == SM_SWAY ? Tx("Svajl\212ge: h\232ga zonen, expressen och varuhissen k\232r l\214ngsammare och panoramahissen parkerar i entr\216n tills det mojnar. S\212kert, men l\214ngsammare.")
		: Tx("Hissarna k\232r som vanligt i full fart. Linorna i de h\232ga schakten sv\212nger \320 risk f\232r vajerlarm och hissfel.");
	for (j = 0; j < HISSAR; j++) if (S.elevators[j].facade) visa(k, KV_HISS, j, Tx("Visa panoramahissen"));
}

static void varme(void)
{
	int j;
	for (j = 0; j < HISSAR; j++)
	{
		Hiss *e = &S.elevators[j];
		Kort *k;
		char nyckel[12];
		if (!e->hot) continue;
		strcpy(nyckel, "heat"); nyckel[4] = (char)('0' + j); nyckel[5] = 0;
		k = nytt(nyckel, 1, Tx("Motorn i hiss {0} \212r \232verhettad", e->name));
		if (!k) return;
		k->hiss = j;
		/* (två mallar runt temperaturen, som textnoderna i incui.js) */
		rad(k, Tx("{0}{1}{2}", "\205verhettningsskyddet har l\232st ut (", taltext(jsround(35 + e->heat * 65)),
			T_in(Tx("\241C): {0} k\232r klart sina passagerare men tar inga nya f\232rr\212n motorn har svalnat.", e->name))));
		k->fraga = Tx("Starta extrafl\212kten?");
		if (e->fan) knapp(k, GK_FLAKT, j, Tx("Extrafl\212kten g\214r"), 1, 1);
		else knapp(k, GK_FLAKT, j, Tx("Starta extrafl\212kt"), 0, 0);
		k->tips = Tx("Fl\212kten kyler ungef\212r fyra g\214nger snabbare men drar {0} kW. Smart och Energisn\214l undviker varma motorer, Rusning tar risken l\212ngre, och N\212rmast, Kaos och Knappar bryr sig inte alls.", "1.2");
	}
}

static void pano(void)
{
	Kort *k;
	Hiss *e = 0, *P = 0;
	int j, left, allOut;
	Text status;
	for (j = 0; j < HISSAR; j++) if (S.elevators[j].facade) P = &S.elevators[j];
	/* framkallad (eller förvarnad) men inte fast än (pano-wait) */
	if (!S.pano.finns && P && P->panoNext && (k = nytt("panowait", 0, Tx("{0} hackar p\214 fasaden", P->name))) != 0)
	{
		k->hiss = P->id;
		rad(k, Tx("Det luktar hydraulolja. N\212sta g\214ng {0} k\232r med folk utanp\214 huset l\214ser sig hydrauliken{1}.", P->name,
			P->npass ? " \320 det har den folk i nu" : " \320 just nu st\214r den och v\212ntar p\214 resen\212rer"));
	}
	if (!S.pano.finns || S.pano.ph == PA_DONE) return;
	e = &S.elevators[S.pano.car];
	left = e->npass + (S.pano.rider.finns ? 1 : 0);
	allOut = S.pano.n > 0 && left == 0 && S.pano.out >= S.pano.n;
	if (allOut) status = Tx("Alla {0} \212r ute \320 r\212ddarna packar ihop.", taltext(S.pano.n));
	else if (!S.pano.crew) status = Tx("R\212ddningstj\212nsten \212r p\214 v\212g \320 framme {0}.", nedrakning(S.pano.crewAt - S.t));
	else if (!S.pano.how) status = Tx("R\212ddningstj\212nsten \212r p\214 plats och v\212ntar p\214 besked.");
	else if (S.pano.ph == PA_STUCK) status = Tx(S.pano.how == PH_ROPE ? "R\212ddarna \212r p\214 v\212g upp p\214 taket med repet." : "Stegbilen st\212ller sig under korgen.");
	else if (S.pano.ph == PA_RIG) status = Tx(S.pano.how == PH_ROPE ? "R\212ddarna riggar repet ovanf\232r korgen." : "Stegen reses mot korgen.");
	else if (S.pano.rider.finns)
	{
		Person *r = personById(S.pano.rider.id);
		status = Tx("{0} {1} \320 {2}/{3} ute.", r ? r->name : "N\214gon", S.pano.setup == PH_ROPE ? "firas ner" : "kl\212ttrar ner", taltext(S.pano.out), taltext(S.pano.n));
	}
	else if (S.pano.setup == PH_ROPE && ropeWindy()) status = Tx("F\232r bl\214sigt f\232r repet ({0} m/s) \320 r\212ddarna v\212ntar p\214 taket. {1}/{2} ute.", taltext((long)windMs()), taltext(S.pano.out), taltext(S.pano.n));
	else status = Tx("{0}/{1} ute.", taltext(S.pano.out), taltext(S.pano.n));
	k = nytt("pano", 1, Tx("{0} sitter fast p\214 fasaden", e->name));
	if (!k) return;
	k->hiss = e->id;
	if (allOut) rad(k, Tx("Hydrauliken har l\214st sig och korgen h\212nger tom utanp\214 huset. {0}", T_in(status)));
	else rad(k, Tx("{0}{1}{2}", "Hydrauliken har l\214st sig och korgen h\212nger utanp\214 huset med ", taltext(left),
		T_in(Tx(" inst\212ngda. Den g\214r inte att veva ner \320 de m\214ste ut utanp\214 huset. {0}", T_in(status)))));
	k->fraga = Tx("Hur ska de inst\212ngda ut?");
	if (!allOut)
	{
		knapp(k, GK_PANO, PH_ROPE, Tx("Rep fr\214n taket"), S.pano.how == PH_ROPE, 0); varfor(k, Tx("R\212ddarna firar ner en i taget {0} \320 stannar i h\214rd vind", S.pano.toF == V_LOBBY ? "till gatan" : "till takterrassen"));
		knapp(k, GK_PANO, PH_LADDER, Tx("Stegbilen"), S.pano.how == PH_LADDER, !ladderReach(e)); varfor(k, ladderReach(e) ? Tx("Stegen fr\214n gatan \320 fungerar i bl\214st") : Tx("Stegen n\214r bara {0} v\214ningar upp", "5"));
	}
	k->tips = Tx("Repet g\214r fortare n\212r det \212r lugnt; stegbilen klarar bl\214sten men n\214r inte h\232gt. Teknikern kan inte laga hydrauliken f\232rr\212n alla \212r ute.");
}

/* framkallad men lastkajen var upptagen: skåpbilen kör runt kvarteret (heist-wait i incui.js) */
static void kuppVantar(void)
{
	Kort *k;
	if (!heist_vantar()) return;
	k = nytt("heistwait", 0, Tx("En sk\214pbil k\232r runt kvarteret"));
	if (!k) return;
	k->vaning = V_DOCK;
	visa_namn(k, Tx("Visa lastkajen"), Tx("Kameran g\214r till lastkajen"));
	rad(k, Tx("Fem m\212n i overall fr\214n {0} v\212ntar {1}. Sedan backar de in vid lastkajen.", "Fasad & F\232nster AB", heistBlock()));
}
static void kupp(void)
{
	Kort *k;
	int gang = 0, host = 0, i;
	Person *hero;
	Text status, pol;
	if (!S.heist.finns || S.heist.ph == KU_DONE) return;
	for (i = 0; i < S.npeople; i++) { if (S.people[i]->robber && !S.people[i]->dead) gang++; if (S.people[i]->hostage) host++; }
	hero = S.heist.hero >= 0 ? personById(S.heist.hero) : 0;
	if (hero && hero->dead) hero = 0;
	k = nytt("heist", 1, Tx("R\214n i Tornet \320 {0} r\214nare, {1} gisslan", taltext(gang), taltext(host)));
	if (!k) return;
	if (S.heist.ph == KU_IN) status = Tx("En sk\214pbil fr\214n {0} vid lastkajen \320 fem m\212n i overall \212r p\214 v\212g in.", "Fasad & F\232nster AB");
	else if (S.heist.ph == KU_FLEE) status = Tx("{0} {1}", "Valvet \212r \232ppet!", T_in(Tx("G\212nget flyr med {0} guldtackor.", taltext(S.heist.gold))));
	else status = Tx("G\212nget har driftcentralen och hissarna. Borren i valvet: {0} %{1}", taltext(jsround(S.heist.drill * 100)),
		S.t < S.heist.drillOff ? T_in(Tx(" \320 {0}, n\214gon har slagit av str\232mmen till den!", "tyst")) : ".");
	rad(k, status);
	pol = S.heist.police ? Tx("Polisen sp\212rrar gatan \320 insatsstyrkan g\214r in via {0} {1}.", oversatt(S.heist.plan == KP_GARAGE ? "garaget" : "taket"), nedrakning(S.heist.stormAt - S.t)) : Tx("Polisen \212r p\214 v\212g.");
	rad(k, pol);
	if (hero) rad(k, Tx("{0} blev \232ver och smyger i trapporna.", hero->name));
	k->fraga = Tx("Vad ska polisen g\232ra?");
	knapp(k, GK_KUPP, KH_WAIT, Tx("V\212nta ut dem"), 0, !S.heist.police); varfor(k, Tx("Str\232mmen stannar p\214 \320 borren tar tid"));
	knapp(k, GK_KUPP, KH_CUT, Tx("Klipp str\232mmen"), !S.power, !S.heist.police || !S.power); varfor(k, Tx("Hissarna stannar \320 men valvets magnetl\214s sl\212pper ocks\214!"));
	knapp(k, GK_KUPP, KH_GARAGE, Tx("In via garaget"), S.heist.plan == KP_GARAGE, !S.heist.police); varfor(k, Tx("Insatsstyrkan g\214r in vid lastkajen \320 sk\214pbilen kommer ingenstans"));
	knapp(k, GK_KUPP, KH_TAK, Tx("In via taket"), S.heist.plan == KP_TAK, !S.heist.police); varfor(k, Tx("Polishelikoptern p\214 taket \320 ingen flykt den v\212gen"));
	knapp(k, GK_KUPP, KH_STORM, Tx("G\214 in nu!"), 0, !S.heist.police); varfor(k, Tx("Insatsstyrkan g\214r in direkt"));
	knapp(k, GK_KUPP, KH_STOP, Tx("Stoppa t\214get"), S.heist.trainStop, !S.heist.police || S.heist.trainStop); varfor(k, Tx("Tunnelbanan stannar i tunneln \320 ingen flykt den v\212gen"));
	visa(k, KV_VANING, bankvaning(), Tx("Visa valvet")); visa_tips(k, Tx("Kameran visar banken"));
	if (hero) visa(k, KV_PERSON, hero->id, Tx("F\232lj {0}", hero->name));
	k->tips = Tx("G\212nget flyr med sk\214pbilen, en helikopter p\214 taket eller tunnelbanan \320 den v\212g som inte \212r sp\212rrad. Ingen skjuter och ingen d\232r.");
}

static void gondol(void)
{
	Kort *k;
	Person *h = fonsterputsaren(), *jan;
	const char *hn = h ? h->name : "F\232nsterputsaren";
	Text status;
	if (!gondolaStuck()) return;
	jan = S.gondola.jan >= 0 ? personById(S.gondola.jan) : 0;
	if (!S.gondola.how) status = Tx("{0} v\212ntar p\214 besked \320 annars ringer han sj\212lv vaktm\212staren {1}.", hn, nedrakning(S.gondola.t0 + 16 - S.t));
	else if (S.gondola.how == GO_ROPE)
		status = DEF(S.gondola.ropeY) ? Tx("{0} firas ner till takterrassen.", hn) : !S.gondola.crew ? Tx("R\212ddningstj\212nsten \212r p\214 v\212g.")
			: S.gondola.rigged ? Tx(ropeWindy() ? "F\232r bl\214sigt f\232r repet \320 r\212ddarna v\212ntar." : "Repet \212r riggat.") : Tx("R\212ddarna riggar ett rep p\214 taket.");
	else if (!jan) status = Tx("Vaktm\212staren \212r p\214 v\212g.");
	else if (jan->floor != jan->dutyF || jan->state != P_OFFICE)
		status = Tx("{0} \212r p\214 v\212g {1}.", jan->name, S.gondola.how == GO_HATCH ? T_in(Tx("till lastluckan p\214 {0}", vaning_et(S.gondola.hatchF))) : "upp p\214 taket");
	else if (S.gondola.how == GO_HATCH) status = ropeWindy() ? Tx("F\232r bl\214sigt f\232r att \232ppna luckan \320 {0} v\212ntar.", jan->name) : Tx("{0} \232ppnar lastluckan.", jan->name);
	else status = Tx("{0} vevar upp gondolen f\232r hand.", jan->name);
	k = nytt("gondola", 1, Tx("{0} sitter fast i gondolen", hn));
	if (!k) return;
	rad(k, Tx("Vinschen har k\212rvat och gondolen h\212nger utanf\232r v\214ning {0}. Stegbilen n\214r inte s\214 h\232gt, och takskenan \212r upptagen s\214 l\212nge \320 hissbalken kan inte k\232ra. {1}", vaning_et(S.gondola.f), T_in(status)));
	k->fraga = Tx("Hur ska han ner?");
	knapp(k, GK_GONDOL, GO_CRANK, Tx("Veva upp"), S.gondola.how == GO_CRANK, 0); varfor(k, Tx("Vaktm\212staren vevar upp gondolen f\232r hand fr\214n taket \320 s\212kert men l\214ngsamt, g\214r i bl\214st"));
	knapp(k, GK_GONDOL, GO_HATCH, Tx("Lastluckan"), S.gondola.how == GO_HATCH, S.gondola.hatchF < 0); varfor(k, S.gondola.hatchF >= 0 ? Tx("Vaktm\212staren \232ppnar lastluckan p\214 {0} och Hasse kliver in \320 snabbt, men inte i bl\214st", vaning_et(S.gondola.hatchF)) : Tx("Gondolen h\212nger inte vid n\214gon lastlucka"));
	knapp(k, GK_GONDOL, GO_ROPE, Tx("R\212ddningstj\212nsten"), S.gondola.how == GO_ROPE, 0); varfor(k, Tx("R\212ddarna firar ner honom med rep fr\214n taket till takterrassen \320 stannar i h\214rd vind"));
	if (h) visa(k, KV_PERSON, h->id, Tx("F\232lj {0}", hn));
	k->tips = Tx("N\212r Hasse \212r nere g\214r han av passet f\232r dagen, och gondolen vevas upp tom.");
}

static void hund(void)
{
	Kort *k;
	Person *dog;
	char jagare[80], var[100];
	int i, n = 0, vaningar = 0;
	if (!S.dog.finns || S.dog.ph == DG_DONE) return;
	dog = personById(S.dog.dog);
	if (dog && dog->dead) dog = 0;
	jagare[0] = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead || !(p->chase || p->dutyKind == DUTY_DOG)) continue;
		if (n++) strncat(jagare, oversatt(" och "), sizeof(jagare) - strlen(jagare) - 1);
		strncat(jagare, p->name, sizeof(jagare) - strlen(jagare) - 1);
	}
	for (i = 0; i < 32; i++) if (S.dog.floors & (1UL << i)) vaningar++;
	if (dog && (dog->state == P_RIDE || dog->state == P_BOARDING)) { Text t = Tx("\214ker {0} mot {1}", dog->car ? dog->car->name : "hiss", vaning_et(dog->dest)); strcpy(var, T_str(&t)); }
	else { Text t = Tx("\212r p\214 {0}{1}", vaning_et(S.dog.f), dog && dog->state == P_OFFICE && dog->task ? T_in(Tx(" \320 {0}", dog->task)) : ""); strcpy(var, T_str(&t)); }
	k = nytt("dog", 1, Tx("{0} \212r l\232s i huset", dogName()));
	if (!k) return;
	k->vaning = S.dog.f;
	rad(k, Tx("Pudeln {0}. {1} jagar henne.{2} V\214ningar: {3} \341 hissresor: {4}.", var, n ? jagare : "Ingen", S.dog.tired ? " Hon \212r tr\232tt och har lagt sig." : "", taltext(vaningar), taltext(S.dog.rides)));
	k->fraga = Tx("Ska hissarna sp\212rras d\212r hunden \212r?");
	knapp(k, GK_HUND, 0, Tx("L\214t henne \214ka"), !S.dog.lock, 0); varfor(k, Tx("Hissarna g\214r som vanligt \320 jakten kan ta en stund"));
	knapp(k, GK_HUND, 1, Tx("Sp\212rra hissarna p\214 {0}", vaning_et(S.dog.f)), S.dog.lock, 0); varfor(k, Tx("Ingen ny kliver p\214 d\212r hunden \212r \320 den kommer ingenstans, men den som v\212ntar d\212r f\214r ta trappan"));
	if (dog) visa(k, KV_PERSON, dog->id, Tx("F\232lj {0}", dogName()));
	k->tips = Tx("Hunden f\214ngas n\212r n\214gon som jagar henne hinner fram medan hon st\214r still. Till slut blir hon tr\232tt och l\212gger sig.");
}

static void lacka(void)
{
	Kort *k;
	Person *jan;
	char wet[80], bilar[80], korta[80];
	Text status;
	int i;
	if (!S.leak.finns) return;
	jan = S.leak.jan >= 0 ? personById(S.leak.jan) : 0;
	wet[0] = bilar[0] = korta[0] = 0;
	for (i = 0; i < S.leak.nwet; i++) { if (i) strcat(wet, ", "); strcat(wet, vaning_et(S.leak.wet[i])); }
	for (i = 0; i < S.leak.ncars; i++) { if (i) strcat(bilar, ", "); strcat(bilar, S.elevators[S.leak.cars[i]].name); }
	if (!S.leak.ncars) strcpy(bilar, "inga");   /* (som i JS: ordet översätts inte) */
	for (i = 0; i < S.leak.nshorts; i++) { if (i) strcat(korta, ", "); strcat(korta, S.elevators[S.leak.shorts[i]].name); }
	if (S.leak.shut) status = Tx("Huvudkranen \212r st\212ngd \320 golven torkar.{0}", S.leak.ncars ? " Teknikern g\214r igenom de bl\232ta schakten." : "");
	else if (!jan) status = Tx("Vaktm\212staren \212r p\214 v\212g.");
	else if (jan->floor == V_DOCK && jan->state == P_OFFICE) status = Tx("{0} vrider om huvudkranen i pannrummet.", jan->name);
	else status = Tx("{0} springer ner till pannrummet p\214 {1} f\232r att st\212nga huvudkranen. Vattnet n\214r n\212sta v\214ning {2}.", jan->name, vaning_et(V_DOCK), nedrakning(S.leak.nextAt - S.t));
	k = nytt("leak", !S.leak.shut, Tx("Vattenl\212cka p\214 {0}", vaning_et(S.leak.src)));
	if (!k) return;
	rad(k, Tx("Ett r\232r har spruckit{0}. Bl\232tt: {1}. Hissar i bl\232ta schakt: {2}.{3} {4}", "", wet, bilar, S.leak.nshorts ? T_in(Tx(" Kortslutna: {0}.", korta)) : "", T_in(status)));
	visa(k, KV_VANING, S.leak.src, Tx("Visa l\212ckan")); visa_tips(k, Tx("Kameran visar v\214ningen d\212r r\232ret sprack"));
	if (S.leak.shut) { k->tips = Tx("Hissarna k\232r som vanligt igen."); return; }
	k->fraga = Tx("Ska hissarna i de bl\232ta schakten k\232ra?");
	knapp(k, GK_LACKA, LK_STOP, Tx("Stoppa de bl\232ta hissarna"), S.leak.mode == LK_STOP, 0); varfor(k, Tx("De tas ur drift tills kranen \212r st\212ngd \320 s\212kert, men k\232erna v\212xer och fler tar trappan"));
	knapp(k, GK_LACKA, LK_RUN, Tx("K\232r vidare"), S.leak.mode == LK_RUN, 0); varfor(k, Tx("B\212ttre fl\232de \320 men vattnet kan kortsluta styrningen och ge ett riktigt hissfel"));
	visa(k, KV_VANING, V_DOCK, Tx("Visa pannrummet")); visa_tips(k, Tx("Kameran visar pannrummet d\212r huvudkranen sitter"));
	k->tips = Tx("Vattnet rinner en v\214ning ned\214t var {0}:e sekund tills huvudkranen \212r st\212ngd. Det \212r halt p\214 de bl\232ta golven.", "24");
}

static void krasch(void)
{
	Kort *k;
	if (!S.crash.finns) return;
	k = nytt("crash", S.crash.ph == KR_NOD, Tx("Hiss-O-Matic har kraschat"));
	if (!k) return;
	if (S.crash.ph == KR_BOOT) rad(k, Tx("Hiss-O-Matic startar om \320 alla hissar st\214r still. Uppe {0}.", nedrakning(S.crash.bootEnd - S.t)));
	else rad(k, Tx("Hissarna g\214r i n\232dl\212ge: de pendlar och stannar p\214 varje v\214ning, och folk kliver p\214 den f\232rsta som \232ppnar \214t r\212tt h\214ll. Stopp hittills: {0}.", taltext(S.crash.stops)));
	if (S.crash.failed) rad(k, Tx("Omstarten misslyckades \320 {0}.", "bl\214 sk\212rm"));
	k->fraga = Tx("Vad g\232r vi med styrsystemet?");
	knapp(k, GK_KRASCH, KR_NODMODE, Tx("K\232r i n\232dl\212ge"), S.crash.mode == KR_NODMODE, S.crash.ph == KR_BOOT); varfor(k, Tx("Hissarna forts\212tter stanna \232verallt tills supporten har hittat felet \320 l\214ngsamt, men inget st\214r still"));
	knapp(k, GK_KRASCH, KR_BOOTMODE, Tx("Starta om"), S.crash.mode == KR_BOOTMODE, S.crash.ph == KR_BOOT); varfor(k, Tx("Alla hissar st\214r still i {0} s medan systemet startar \320 och det \212r inte s\212kert att det lyckas", "22"));
	k->tips = Tx("Supporten \212r i telefonen. N\232dl\212get \212r l\214ngsamt men s\212kert; en omstart g\214r fort om den lyckas.");
}

static void tunnel(void)
{
	Kort *k;
	if (!S.tunnel.finns || S.tunnel.ph != TU_STUCK) return;
	k = nytt("tunnel", 1, Tx("T\214get st\214r i tunneln"));
	if (!k) return;
	k->vaning = V_STATION;
	visa_namn(k, Tx("Visa perrongen"), Tx("Kameran g\214r ner till perrongen"));
	rad(k, Tx("Signalfel \320 inga t\214g kommer p\214 en stund. P\214 perrongen: {0}.{1}", taltext(pa_perrongen()),
		S.tunnel.mode == TU_BUS ? T_in(Tx(" Ers\212ttningsbussarna har tagit {0} upp genom huset.", taltext(S.tunnel.bussed)))
		: S.tunnel.gaveUp ? T_in(Tx(" {0} har tr\232ttnat och g\214tt upp till gatan.", taltext(S.tunnel.gaveUp))) : ""));
	k->fraga = Tx("V\212nta p\214 t\214get eller s\212tta in bussar?");
	knapp(k, GK_TUNNEL, TU_WAIT, Tx("V\212nta p\214 t\214get"), S.tunnel.mode == TU_WAIT, 0); varfor(k, Tx("Folk st\214r kvar p\214 perrongen \320 den som tr\232ttnar g\214r upp till gatan sj\212lv"));
	knapp(k, GK_TUNNEL, TU_BUS, Tx("Ers\212ttningsbussar"), S.tunnel.mode == TU_BUS, 0); varfor(k, Tx("Alla som ska med t\214get g\214r upp genom huset till entr\216n direkt \320 en rusning upp\214t"));
	k->tips = Tx("N\212r t\214get till slut kommer kliver alla av som har samlats l\212ngs linjen \320 en klump som ska upp genom huset.");
}

static void panik(void)
{
	Kort *k;
	Hiss *e;
	Person *who;
	if (!S.panic.finns || S.panic.ph != PN_ON) return;
	e = &S.elevators[S.panic.car];
	who = personById(S.panic.who);
	k = nytt("panic", 1, Tx("Panik i {0}", e->name));
	if (!k) return;
	k->hiss = S.panic.car;
	rad(k, Tx("{0} har panik i {1} mellan tv\214 v\214ningar (vid {2}). Larmet har ringt {3} g\214nger och {4} knappar \212r intryckta. {5}", who ? who->name : "N\214gon", e->name,
		vaning_et((int)floor(e->pos)), taltext(S.panic.alarms), taltext(S.panic.npressed),
		oversatt(S.panic.level > 0.6 ? "Paniken sprider sig i korgen." : S.panic.level > 0.25 ? "Det \212r oroligt i korgen." : "Det har lugnat sig lite.")));
	k->fraga = Tx("Hur f\214r vi ut dem?");
	knapp(k, GK_PANIK, PN_TALK, Tx("Prata med dem"), S.panic.mode == PN_TALK, 0); varfor(k, Tx("Driftcentralen lugnar dem i n\232dtelefonen tills hissen \212r lagad \320 men sedan stannar den p\214 alla v\214ningar hen tryckte p\214"));
	knapp(k, GK_PANIK, PN_CRANK, Tx("Veva ner korgen"), S.panic.mode == PN_CRANK, 0); varfor(k, Tx("Teknikern vevar ner korgen till n\212rmaste v\214ning s\214 fort hen \212r d\212r och sl\212pper ut dem \320 lagningen f\214r v\212nta"));
	k->tips = Tx("{0} sitter fast. Hissteknikern \212r p\214 v\212g.", taltext(S.panic.n));
}

static void fest(void)
{
	Kort *k;
	int i, framme = 0;
	if (!S.party.finns) return;
	for (i = 0; i < S.party.nguests; i++) { Person *p = personById(S.party.guests[i]); if (p && p->floor == S.party.f && p->state == P_OFFICE) framme++; }
	k = nytt("party", S.party.ph == PF_ON && S.party.mode == PF_INGEN, Tx("Firmafest hos {0}", vaningsdata[S.party.f].namn));
	if (!k) return;
	k->vaning = S.party.f;
	visa_namn(k, Tx("Visa festen"), Tx("Kameran g\214r till festv\214ningen"));
	if (S.party.ph == PF_ON) rad(k, Tx("{0} av {1} g\212ster \212r framme{2}.", taltext(framme), taltext(S.party.nguests), S.party.caked ? " och t\214rtan har kommit" : " \320 t\214rtan \212r p\214 v\212g i varuhissen"));
	else rad(k, Tx("Festen \212r slut \320 g\212sterna g\214r tillbaka med ballongerna."));
	if (S.party.stuck) rad(k, Tx("Ballongerna har fastnat i d\232rrarna {0} g\214nger{1}.", taltext(S.party.stuck), S.party.popped ? T_in(Tx(" ({0} sm\212llde)", taltext(S.party.popped))) : ""));
	k->fraga = Tx("Vilken hiss tar ballongerna?");
	knapp(k, GK_FEST, PF_VARU, Tx("Varuhissen"), S.party.mode == PF_VARU, 0); varfor(k, Tx("Breda d\232rrar \320 inget fastnar. Men den \212r l\214ngsam och delas med godset"));
	knapp(k, GK_FEST, PF_ALLA, Tx("Vilken hiss som helst"), S.party.mode == PF_ALLA, 0); varfor(k, Tx("Fortare \320 men ballongerna fastnar i d\232rrarna och h\214ller upp alla andra"));
	k->tips = Tx("T\214rtan v\212ger 25 kg och \214ker alltid varuhissen.");
}

static void rulltrappa(void)
{
	Kort *k;
	Person *jan;
	Text status, nu;
	int n;
	if (!escalatorStopped()) return;
	jan = S.rulltrappa.jan >= 0 ? personById(S.rulltrappa.jan) : 0;
	n = onEscalator(0);
	if (!jan) status = Tx("Vaktm\212staren \212r p\214 v\212g.");
	else if (jan->floor == V_LOBBY && jan->state == P_OFFICE) status = Tx("{0} letar efter det som l\232ste ut n\232dstoppet.", jan->name);
	else status = Tx("{0} \212r p\214 v\212g till rulltrappan.", jan->name);
	nu = S.rulltrappa.mode == RT_CLOSE ? Tx("Den \212r avsp\212rrad \320 alla tar expressens nedre d\212ck.") : n ? Tx("{0} g\214r i den just nu.", taltext(n)) : Tx("");
	k = nytt("rulltrappa", 1, Tx("Rulltrappan har stannat"));
	if (!k) return;
	k->vaning = V_LOBBY;
	visa_namn(k, Tx("Visa rulltrappan"), Tx("Kameran visar entr\216n och rulltrappan"));
	rad(k, S.rulltrappa.stumbled ? Tx("N\232dstoppet l\232ste ut \320 {0} snubblade till.", taltext(S.rulltrappa.stumbled)) : Tx("N\232dstoppet l\232ste ut."));
	if (nu.mall && nu.mall[0]) rad(k, nu);
	rad(k, status);
	k->fraga = Tx("G\214 i den eller sp\212rra av?");
	knapp(k, GK_RULLTRAPPA, RT_WALK, Tx("G\214 i den"), S.rulltrappa.mode == RT_WALK, 0); varfor(k, Tx("B\214da d\212cken p\214 expressen anv\212nds \320 men det g\214r l\214ngsamt och blir tr\214ngt i trappan"));
	knapp(k, GK_RULLTRAPPA, RT_CLOSE, Tx("Sp\212rra av"), S.rulltrappa.mode == RT_CLOSE, 0); varfor(k, Tx("Alla fr\214n entr\216n tar nedre d\212cket \320 l\212ngre k\232 d\212r, men ingen snubblar"));
	k->tips = Tx("Rulltrappan g\214r mellan entr\216n och mellanplanet, d\212r expressens \232vre d\212ck stannar.");
}

/* informationsrutorna (hud.js): linbrottet, flyttdagen och ambulansen – de berättar bara, spelaren väljer inget */
static void linbrott(void)
{
	int i;
	for (i = 0; i < HISSAR; i++)
	{
		Hiss *e = &S.elevators[i];
		Kort *k;
		char nyckel[12];
		if (!(e->mode == M_SNAPPED || (e->mode == M_BROKEN && e->hasFault && e->fault.cable))) continue;
		strcpy(nyckel, "cable"); nyckel[5] = (char)('0' + i); nyckel[6] = 0;   /* (en per hiss: fälls ut var för sig) */
		k = nytt(nyckel, 0, Tx("Linbrott i {0}", e->name));
		if (!k) return;
		k->hiss = e->id;
		rad(k, Tx(e->mode == M_SNAPPED && e->snap.ph == SN_FALL ? "B\212rlinorna har g\214tt av \320 korgen faller!"
			: e->mode == M_SNAPPED ? "B\212rlinorna gick av och f\214ngapparaten stoppade fallet. Korgen st\214r fast mellan tv\214 v\214ningar."
			: "Alla \212r ute. Hissen st\214r avst\212ngd medan nya b\212rlinor dras i schaktet \320 det tar n\214gra timmar."));
		rad(k, hiss_linstatus(e));
	}
}
static void flyttdag(void)
{
	Text rubrik, rader[KORT_RADER];
	int n, f, h, i;
	Kort *k;
	FlyttVal v;
	if (!flytt_ruta(&rubrik, rader, &n, &f, &h) || !(k = nytt("move", 0, rubrik))) return;
	for (i = 0; i < n; i++) rad(k, rader[i]);
	k->vaning = f;
	flytt_val(&v);
	/* kameran: varuhissen, våningen och lastkajen */
	if (h >= 0) visa(k, KV_HISS, h, Tx("F\232lj varuhissen"));
	visa(k, KV_VANING, f, Tx("Visa v\214ningen"));
	visa(k, KV_VANING, V_DOCK, Tx("Lastkajen"));
	if (!v.planerad && !v.pagar) return;
	k->fraga = Tx("V\212lj v\212g f\232r m\232blerna:");
	knapp(k, GK_FLYTTVAG, MR_AUTO, Tx("L\214t styrningen planera"), v.route == MR_AUTO, 0);
	knapp(k, GK_FLYTTVAG, MR_VARU, Tx("Allt i varuhissen"), v.route == MR_VARU, 0);
	if (v.hoist) knapp(k, GK_FLYTTVAG, MR_BALK, Tx("Tungt utanp\214"), v.route == MR_BALK, 0);
	if (v.planerad) knapp(k, GK_FILTAR, !v.blankets, v.blankets ? Tx("Skyddsfiltar: ja") : Tx("Skyddsfiltar: nej"), v.blankets, 0);
	if (v.windy)
	{
		knapp(k, GK_BLAST, WIND_WAIT, Tx("V\212nta ut bl\214sten"), v.wind == WIND_WAIT, 0);
		knapp(k, GK_BLAST, WIND_VARU, Tx("Ta varuhissen"), v.wind == WIND_VARU, 0);
	}
}
static void ambulans(void)
{
	Text rader[4];
	int n, f, i;
	long p;
	Kort *k;
	if (!ambulans_ruta(rader, &n, &f, &p) || !(k = nytt("medic", 0, Tx("Ambulans")))) return;
	for (i = 0; i < n; i++) rad(k, rader[i]);
	k->vaning = f;
	if (p >= 0) visa(k, KV_PERSON, p, Tx("F\232lj ambulansen"));
	{
		int j;
		for (j = 0; j < HISSAR; j++) if (S.elevators[j].freight) visa(k, KV_HISS, j, Tx("F\232lj varuhissen"));
	}
}

int kort_bygg(Kort *ut, int max)
{
	K = ut; nk = 0; maxk = max;
	/* (de farligaste först: brand, strömavbrott, kuppen, panoramahissen – sedan registrets ordning) */
	brand(); kort_strom(); kuppVantar(); kupp(); pano();
	storm(); varme(); gondol(); hund(); lacka(); krasch(); tunnel(); panik(); fest(); rulltrappa();
	linbrott(); flyttdag(); ambulans();   /* (informationsrutorna efter incidenterna, som i hud.js) */
	return nk;
}

void kort_gor(int g, int arg, const char *nyckel)
{
	switch (g)
	{
	case GK_BRAND: act_brandlage(arg); break;
	case GK_RESERV: act_reservkraft(); break;
	case GK_AUTO: act_autoraddning(); break;
	case GK_NODSANK: act_nodsank(arg); break;
	case GK_STORM: act_storm(arg); break;
	case GK_FLAKT: act_flakt(arg); break;
	case GK_PANO: act_pano(arg); break;
	case GK_KUPP: act_kupp(arg); break;
	case GK_GONDOL: act_gondol(arg); break;
	case GK_HUND: act_hund(arg); break;
	case GK_LACKA: act_lacka(arg); break;
	case GK_KRASCH: act_krasch(arg); break;
	case GK_TUNNEL: act_tunnel(arg); break;
	case GK_PANIK: act_panik(arg); break;
	case GK_FEST: act_fest(arg); break;
	case GK_RULLTRAPPA: act_rulltrappa(arg); break;
	case GK_TILLBAKA: act_tillbaka(nyckel); break;
	case GK_FLYTTVAG: act_flyttvag(arg); break;
	case GK_FILTAR: act_filtar(arg); break;
	case GK_BLAST: act_blast(arg); break;
	}
}
