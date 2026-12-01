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
		rad(k, Tx("\205verhettningsskyddet har l\232st ut ({0} \241C): {1} k\232r klart sina passagerare men tar inga nya f\232rr\212n motorn har svalnat.", taltext(jsround(35 + e->heat * 65)), e->name));
		k->fraga = Tx("Starta extrafl\212kten?");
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
}

static void gondol(void)
{
	Kort *k;
	if (!gondolaStuck()) return;
	k = nytt("gondola", 1, Tx("{0} sitter fast i gondolen", "Hasse"));
	if (!k) return;
	rad(k, Tx("Vinschen har k\212rvat och gondolen h\212nger utanf\232r v\214ning {0}. Stegbilen n\214r inte s\214 h\232gt, och takskenan \212r upptagen s\214 l\212nge \320 hissbalken kan inte k\232ra. {1}", vaning_et(S.gondola.f), ""));
	k->fraga = Tx("Hur ska han ner?");
}

static void hund(void)
{
	Kort *k;
	if (!S.dog.finns || S.dog.ph == DG_DONE) return;
	k = nytt("dog", 1, Tx("{0} \212r l\232s i huset", dogName()));
	if (!k) return;
	k->vaning = S.dog.f;
	k->fraga = Tx("Ska hissarna sp\212rras d\212r hunden \212r?");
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
}

static void krasch(void)
{
	Kort *k;
	if (!S.crash.finns) return;
	k = nytt("crash", S.crash.ph == KR_NOD, Tx("Hiss-O-Matic har kraschat"));
	if (!k) return;
	if (S.crash.ph == KR_BOOT) rad(k, Tx("Hiss-O-Matic startar om \320 alla hissar st\214r still. Uppe {0}.", nedrakning(S.crash.bootEnd - S.t)));
	k->fraga = Tx("Vad g\232r vi med styrsystemet?");
}

static void tunnel(void)
{
	Kort *k;
	if (!S.tunnel.finns || S.tunnel.ph != TU_STUCK) return;
	k = nytt("tunnel", 1, Tx("T\214get st\214r i tunneln"));
	if (!k) return;
	k->vaning = V_STATION;
	k->fraga = Tx("V\212nta p\214 t\214get eller s\212tta in bussar?");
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
}

static void fest(void)
{
	Kort *k;
	if (!S.party.finns) return;
	k = nytt("party", 0, Tx("Firmafest hos {0}", vaningsdata[S.party.f].namn));
	if (!k) return;
	k->vaning = S.party.f;
}

static void rulltrappa(void)
{
	Kort *k;
	if (!escalatorStopped()) return;
	k = nytt("rulltrappa", 1, Tx("Rulltrappan har stannat"));
	if (!k) return;
	k->vaning = V_LOBBY;
}

int kort_bygg(Kort *ut, int max)
{
	K = ut; nk = 0; maxk = max;
	/* (de farligaste först: brand, strömavbrott, kuppen, panoramahissen – sedan registrets ordning) */
	brand(); kort_strom(); kupp(); pano();
	storm(); varme(); gondol(); hund(); lacka(); krasch(); tunnel(); panik(); fest(); rulltrappa();
	return nk;
}
