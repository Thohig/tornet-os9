/*
 * Incidentkorten (incui.js): ett kort per incident som pågår, i JS-versionens ordning (de farligaste först).
 */
#include <string.h>
#include <math.h>

#include "kort.h"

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
	k->knapp[k->nknapp].on = on; k->knapp[k->nknapp].off = off; k->nknapp++;
}

const char *nedrakning(double sek)
{
	double s = ceil(sek);
	return oversatt(s <= 0 ? "nu" : s < 15 ? "alldeles strax" : s < 45 ? "om en halv minut" : s < 100 ? "om n\214gon minut" : "om en stund");
}

static void brand(void)
{
	Kort *k;
	int ute = 0, i;
	Text status;
	char extra[48];
	if (!S.fire.finns) return;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_ASSEMBLY) ute++;
	if (!S.fire.brigade) status = Tx("Brandk\214ren \212r p\214 v\212g \320 framme {0}", nedrakning(S.fire.brigadeAt - S.t));
	else if (!DEF(S.fire.outAt)) status = Tx("Brandm\212nnen \212r p\214 v\212g upp{0}", S.brigade.finns && S.brigade.car != SAKNAS ? "" : oversatt(" i trapphuset"));
	else status = Tx("Brandk\214ren sl\212cker \320 klart {0}", nedrakning(S.fire.outAt - S.t));
	k = nytt("fire", 1, Tx("Brand p\214 v\214ning {0}", vaning_et(S.fire.floor)));
	if (!k) return;
	k->vaning = S.fire.floor;
	rad(k, Tx("{0}. V\214ning {1}\320{2} utryms.", T_str(&status), vaning_et(S.fire.floor - 1), vaning_et(V_TOP)));
	extra[0] = 0;
	if (ute) { Text x = Tx(" \341 P\214 \214tersamlingsplatsen: {0}", taltext(ute)); strcpy(extra, T_str(&x)); }
	rad(k, Tx("R\232kexponerade: {0} \341 Utrymda: {1}{2}", taltext(S.fire.smoked), taltext(S.fire.evac), extra));
	k->fraga = Tx("Larmet \214terkallade hissarna \320 vill du k\232ra dem annorlunda?");
	knapp(k, GK_BRAND, FM_RECALL, Tx("Brand\214terkallning"), S.fire.mode == FM_RECALL, 0);
	knapp(k, GK_BRAND, FM_ZONE, Tx("Bara E\320{0}", vaning_et(S.fire.floor - 2 > 0 ? S.fire.floor - 2 : 0)), S.fire.mode == FM_ZONE, 0);
	knapp(k, GK_BRAND, FM_NONE, Tx("Normal drift"), S.fire.mode == FM_NONE, 0);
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
	if (S.outage.busy != SAKNAS) rad(k, Tx("N\232ds\212nker hiss {0} just nu\311", S.elevators[S.outage.busy].name));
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
}

static void storm(void)
{
	Kort *k;
	char extra[40];
	if (!S.storm.finns) return;
	k = nytt("storm", 1, Tx("Storm \320 {0} m/s", taltext((long)windMs())));
	if (!k) return;
	extra[0] = 0;
	if (S.storm.faults) { Text x = Tx(" Vajerlarm: {0}", taltext(S.storm.faults)); strcpy(extra, T_str(&x)); }
	rad(k, Tx("De h\232ga schakten och panoramahissen p\214 fasaden svajar. Bedarrar {0}.{1}", nedrakning(S.storm.t0 + S.storm.len - S.t), extra));
	k->fraga = Tx("Hur ska hissarna k\232ras?");
	knapp(k, GK_STORM, SM_SWAY, Tx("Svajl\212ge"), S.storm.mode == SM_SWAY, 0);
	knapp(k, GK_STORM, SM_NONE, Tx("K\232r som vanligt"), S.storm.mode == SM_NONE, 0);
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
	}
}

static void pano(void)
{
	Kort *k;
	Hiss *e;
	if (!S.pano.finns || S.pano.ph == PA_DONE) return;
	e = &S.elevators[S.pano.car];
	k = nytt("pano", 1, Tx("{0} sitter fast p\214 fasaden", e->name));
	if (!k) return;
	k->hiss = e->id;
	if (!S.pano.crew) rad(k, Tx("R\212ddningstj\212nsten \212r p\214 v\212g \320 framme {0}.", nedrakning(S.pano.crewAt - S.t)));
	else if (!S.pano.how) rad(k, Tx("R\212ddningstj\212nsten \212r p\214 plats och v\212ntar p\214 besked."));
	else rad(k, Tx("{0}/{1} ute.", taltext(S.pano.out), taltext(S.pano.n)));
	k->fraga = Tx("Hur ska de inst\212ngda ut?");
	knapp(k, GK_PANO, PH_ROPE, Tx("Rep fr\214n taket"), S.pano.how == PH_ROPE, 0);
	knapp(k, GK_PANO, PH_LADDER, Tx("Stegbilen"), S.pano.how == PH_LADDER, !ladderReach(e));
}

/* framkallad men lastkajen var upptagen: skåpbilen kör runt kvarteret (heist-wait i incui.js) */
static void kuppVantar(void)
{
	Kort *k;
	if (!heist_vantar()) return;
	k = nytt("heistwait", 0, Tx("En sk\214pbil k\232r runt kvarteret"));
	if (!k) return;
	k->vaning = V_DOCK;
	rad(k, Tx("Fem m\212n i overall fr\214n {0} v\212ntar {1}. Sedan backar de in vid lastkajen.", "Fasad & F\232nster AB", heistBlock()));
}
static void kupp(void)
{
	Kort *k;
	int gang = 0, host = 0, i;
	if (!S.heist.finns || S.heist.ph == KU_DONE) return;
	for (i = 0; i < S.npeople; i++) { if (S.people[i]->robber && !S.people[i]->dead) gang++; if (S.people[i]->hostage) host++; }
	k = nytt("heist", 1, Tx("R\214n i Tornet \320 {0} r\214nare, {1} gisslan", taltext(gang), taltext(host)));
	if (!k) return;
	rad(k, S.heist.police ? Tx("Polisen sp\212rrar gatan \320 insatsstyrkan g\214r in via {0} {1}.", oversatt(S.heist.plan == KP_GARAGE ? "garaget" : "taket"), nedrakning(S.heist.stormAt - S.t)) : Tx("Polisen \212r p\214 v\212g."));
	k->fraga = Tx("Vad ska polisen g\232ra?");
	knapp(k, GK_KUPP, KH_WAIT, Tx("V\212nta ut dem"), 0, !S.heist.police);
	knapp(k, GK_KUPP, KH_CUT, Tx("Klipp str\232mmen"), !S.power, !S.heist.police || !S.power);
	knapp(k, GK_KUPP, KH_GARAGE, Tx("In via garaget"), S.heist.plan == KP_GARAGE, !S.heist.police);
	knapp(k, GK_KUPP, KH_TAK, Tx("In via taket"), S.heist.plan == KP_TAK, !S.heist.police);
	knapp(k, GK_KUPP, KH_STORM, Tx("G\214 in nu!"), 0, !S.heist.police);
	knapp(k, GK_KUPP, KH_STOP, Tx("Stoppa t\214get"), S.heist.trainStop, !S.heist.police || S.heist.trainStop);
}

static void gondol(void)
{
	Kort *k;
	if (!gondolaStuck()) return;
	k = nytt("gondola", 1, Tx("{0} sitter fast i gondolen", "Hasse"));
	if (!k) return;
	rad(k, Tx("Vinschen har k\212rvat och gondolen h\212nger utanf\232r v\214ning {0}. Stegbilen n\214r inte s\214 h\232gt, och takskenan \212r upptagen s\214 l\212nge \320 hissbalken kan inte k\232ra. {1}", vaning_et(S.gondola.f), ""));
	k->fraga = Tx("Hur ska han ner?");
	knapp(k, GK_GONDOL, GO_CRANK, Tx("Veva upp"), S.gondola.how == GO_CRANK, 0);
	knapp(k, GK_GONDOL, GO_HATCH, Tx("Lastluckan"), S.gondola.how == GO_HATCH, S.gondola.hatchF < 0);
	knapp(k, GK_GONDOL, GO_ROPE, Tx("R\212ddningstj\212nsten"), S.gondola.how == GO_ROPE, 0);
}

static void hund(void)
{
	Kort *k;
	if (!S.dog.finns || S.dog.ph == DG_DONE) return;
	k = nytt("dog", 1, Tx("{0} \212r l\232s i huset", dogName()));
	if (!k) return;
	k->vaning = S.dog.f;
	k->fraga = Tx("Ska hissarna sp\212rras d\212r hunden \212r?");
	knapp(k, GK_HUND, 0, Tx("L\214t henne \214ka"), !S.dog.lock, 0);
	knapp(k, GK_HUND, 1, Tx("Sp\212rra hissarna p\214 {0}", vaning_et(S.dog.f)), S.dog.lock, 0);
}

static void lacka(void)
{
	Kort *k;
	if (!S.leak.finns) return;
	k = nytt("leak", !S.leak.shut, Tx("Vattenl\212cka p\214 {0}", vaning_et(S.leak.src)));
	if (!k) return;
	k->vaning = S.leak.src;
	if (S.leak.shut) rad(k, Tx("Hissarna k\232r som vanligt igen."));
	k->fraga = Tx("Ska hissarna i de bl\232ta schakten k\232ra?");
	if (!S.leak.shut)
	{
		knapp(k, GK_LACKA, LK_STOP, Tx("Stoppa de bl\232ta hissarna"), S.leak.mode == LK_STOP, 0);
		knapp(k, GK_LACKA, LK_RUN, Tx("K\232r vidare"), S.leak.mode == LK_RUN, 0);
	}
}

static void krasch(void)
{
	Kort *k;
	if (!S.crash.finns) return;
	k = nytt("crash", S.crash.ph == KR_NOD, Tx("Hiss-O-Matic har kraschat"));
	if (!k) return;
	if (S.crash.ph == KR_BOOT) rad(k, Tx("Hiss-O-Matic startar om \320 alla hissar st\214r still. Uppe {0}.", nedrakning(S.crash.bootEnd - S.t)));
	k->fraga = Tx("Vad g\232r vi med styrsystemet?");
	knapp(k, GK_KRASCH, KR_NODMODE, Tx("K\232r i n\232dl\212ge"), S.crash.mode == KR_NODMODE, S.crash.ph == KR_BOOT);
	knapp(k, GK_KRASCH, KR_BOOTMODE, Tx("Starta om"), S.crash.mode == KR_BOOTMODE, S.crash.ph == KR_BOOT);
}

static void tunnel(void)
{
	Kort *k;
	if (!S.tunnel.finns || S.tunnel.ph != TU_STUCK) return;
	k = nytt("tunnel", 1, Tx("T\214get st\214r i tunneln"));
	if (!k) return;
	k->vaning = V_STATION;
	k->fraga = Tx("V\212nta p\214 t\214get eller s\212tta in bussar?");
	knapp(k, GK_TUNNEL, TU_WAIT, Tx("V\212nta p\214 t\214get"), S.tunnel.mode == TU_WAIT, 0);
	knapp(k, GK_TUNNEL, TU_BUS, Tx("Ers\212ttningsbussar"), S.tunnel.mode == TU_BUS, 0);
}

static void panik(void)
{
	Kort *k;
	if (!S.panic.finns || S.panic.ph != PN_ON) return;
	k = nytt("panic", 1, Tx("Panik i {0}", S.elevators[S.panic.car].name));
	if (!k) return;
	k->hiss = S.panic.car;
	rad(k, Tx("{0} sitter fast. Hissteknikern \212r p\214 v\212g.", taltext(S.panic.n)));
	k->fraga = Tx("Hur f\214r vi ut dem?");
	knapp(k, GK_PANIK, PN_TALK, Tx("Prata med dem"), S.panic.mode == PN_TALK, 0);
	knapp(k, GK_PANIK, PN_CRANK, Tx("Veva ner korgen"), S.panic.mode == PN_CRANK, 0);
}

static void fest(void)
{
	Kort *k;
	if (!S.party.finns) return;
	k = nytt("party", 0, Tx("Firmafest hos {0}", vaningsdata[S.party.f].namn));
	if (!k) return;
	k->vaning = S.party.f;
	knapp(k, GK_FEST, PF_VARU, Tx("Varuhissen"), S.party.mode == PF_VARU, 0);
	knapp(k, GK_FEST, PF_ALLA, Tx("Vilken hiss som helst"), S.party.mode == PF_ALLA, 0);
}

static void rulltrappa(void)
{
	Kort *k;
	if (!escalatorStopped()) return;
	k = nytt("rulltrappa", 1, Tx("Rulltrappan har stannat"));
	if (!k) return;
	k->vaning = V_LOBBY;
	knapp(k, GK_RULLTRAPPA, RT_WALK, Tx("G\214 i den"), S.rulltrappa.mode == RT_WALK, 0);
	knapp(k, GK_RULLTRAPPA, RT_CLOSE, Tx("Sp\212rra av"), S.rulltrappa.mode == RT_CLOSE, 0);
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
	}
}
static void flyttdag(void)
{
	Text rubrik, rader[4];
	int n, f, h, i;
	Kort *k;
	FlyttVal v;
	if (!flytt_ruta(&rubrik, rader, &n, &f, &h) || !(k = nytt("move", 0, rubrik))) return;
	for (i = 0; i < n; i++) rad(k, rader[i]);
	k->vaning = f;
	flytt_val(&v);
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
