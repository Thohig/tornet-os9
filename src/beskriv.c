/*
 * Personens läge i ord och färg (stateInfo och noteDetail i describe.js), för panelen och spårlappen i bilden.
 * Ren C utan Toolbox: läser simuleringen men ändrar den aldrig.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "beskriv.h"
#include "karna/data.h"

/* personens läge (stateInfo i describe.js): etiketten för personalen på sin plats, och färgen */
unsigned long person_lage(Person *p, const char **etikett)
{
	*etikett = 0;
	if (p->dead) return 0x8d96c9;
	switch (p->state)
	{
	case P_TOQUEUE: return 0x9fb3ff;
	case P_WAIT: return p->mood == 2 ? 0xff5d52 : 0xffe14d;
	case P_BOARDING: case P_RIDE: return p->car ? hissdata[p->car->id].farg : 0xffffff;
	case P_EXITING: return 0x7cf06b;
	case P_STAIRS: case P_INSTAIRS: return 0x22c55e;
	case P_OFFICE:
		if (p->crewId >= 0 && p->spot)
		{
			int post = p->spot->post;
			if (post == POST_CHIEF) { *etikett = "VID KONTROLLBORDET"; return 0x2a5db0; }
			if (post == POST_PRODUCER) { *etikett = "VID BEVAKNINGEN"; return 0x2a5db0; }
			if (post == POST_RECEPTION) { *etikett = "I RECEPTIONEN"; return 0xbd6d91; }
			if (post == POST_GONDOLA) { *etikett = "I GONDOLEN"; return 0x2a5db0; }
			if (post == POST_TERRACE) { *etikett = "P\201 TERRASSEN"; return 0xff8c42; }
			if (p->onBreak)
			{
				int w = p->breakWhere;
				*etikett = w == MAL_CAFE ? "RAST I SKY CAF\203" : w == MAL_KIOSK ? "LUNCH I KIOSKEN" : w == MAL_PLATFORM ? "P\201 PERRONGEN"
					: w == MAL_VENDING ? "VID AUTOMATEN" : w == MAL_ROOF ? "RAST P\201 TAKET" : "FIKAR";
				return 0xbd913b;
			}
			*etikett = p->spot->brk ? "I PERSONALRUMMET" : "ST\201R OCH V\200NTAR";
			return p->spot->brk ? 0xbd913b : 0xb388ff;
		}
		return 0xb388ff;
	case P_AWAY: return 0x8d96c9;
	case P_ASSEMBLY: return 0xff8c42;
	case P_INCAR: return 0x94a3b8;
	case P_ROPE: return 0xff8c42;
	}
	return 0xffffff;
}
/* personens läge (stateInfo): etiketten för alla lägen */
const char *person_lagestext(Person *p, char *buf)
{
	const char *et;
	if (p->dead) return "HAR G\201TT";
	switch (p->state)
	{
	case P_TOQUEUE: return "G\201R TILL HISSARNA";
	case P_WAIT: return p->mood == 2 ? "V\200NTAR \320 ARG!" : "V\200NTAR";
	case P_BOARDING: { Text t = Tx("KLIVER P\201 {0}", p->car ? p->car->name : ""); strcpy(buf, T_str(&t)); return buf; }
	case P_RIDE:
	{
		Hiss *e = p->car;
		Text t = e && ((!S.power && e->mode == M_NORMAL) || (e->mode == M_BROKEN && e->hasFault && e->fault.trapped)) ? Tx("INST\200NGD I {0}!", e->name) : Tx("\201KER I {0}", e ? e->name : "");
		strcpy(buf, T_str(&t)); return buf;
	}
	case P_EXITING: return "KLIVER AV";
	case P_STAIRS: case P_INSTAIRS: return "TAR TRAPPAN";
	case P_OFFICE: person_lage(p, &et); return et ? et : p->sleeping ? "SOVER" : "INNE";
	case P_AWAY: return "BORTA";
	case P_ASSEMBLY: return "UTE \320 \201TERSAMLING";
	case P_INCAR: return "K\205R BIL";
	case P_ROPE: return S.pano.finns && S.pano.setup == PH_LADDER ? "KL\200TTRAR NER" : "FIRAS NER";
	}
	return "?";
}
/* vad någon gör inne på en våning: platsens text (roomDesc) */
static const char *rumstext(Person *p)
{
	if (p->spot && p->spot->desc && p->spot->desc[0]) return p->spot->desc;
	if (p->mover) return p->loader ? "Lastar flyttbilen" : "St\212ller av lasset vid flyttbilen";
	return "Inne p\214 v\214ningen";
}
/* en rad om vad personen gör just nu – till spårlappen (noteDetail) */
void person_detalj(Person *p, char *ut, int max)
{
	Text t;
	const char *via = p->goal != p->dest && p->state != P_OFFICE ? T_in(Tx(" (byter p\214 {0})", vaning_et(p->dest))) : "";
	ut[0] = 0;
	if (p->dead) { snprintf(ut, max, "%s", oversatt("Har l\212mnat huset")); return; }
	switch (p->state)
	{
	case P_TOQUEUE: t = Tx("Ska till {0}{1}", vaning_et(p->goal), via); break;
	case P_WAIT:
	{
		char s[300];
		t = Tx("-> {0}{1} \341 v\212ntat {2} s", vaning_et(p->goal), via, taltext(jsround(S.t - p->waitStart)));
		snprintf(s, sizeof(s), "%s", T_str(&t));
		if (p->assigned != SAKNAS)
		{
			Hiss *e = &S.elevators[p->assigned];
			Text u = Tx(" \341 {0} om ~{1} s", e->name, taltext(jsround(eta(e, p->floor, p->dir))));
			strncat(s, T_str(&u), sizeof(s) - strlen(s) - 1);
		}
		snprintf(ut, max, "%s", s);
		return;
	}
	case P_BOARDING: case P_RIDE:
		t = Tx("-> {0}{1} \341 \214kt {2} s", vaning_et(p->dest), p->goal != p->dest ? T_in(Tx(" (sedan {0})", vaning_et(p->goal))) : "",
			taltext(jsround(S.t - (p->rideStart ? p->rideStart : S.t))));
		break;
	case P_EXITING: snprintf(ut, max, "%s", oversatt(p->spot && p->spot->desc && p->spot->desc[0] ? p->spot->desc : "P\214 v\212g ut")); return;
	case P_STAIRS: case P_INSTAIRS: t = Tx("Trappan till {0}", vaning_et(p->dest)); break;
	case P_OFFICE: snprintf(ut, max, "%s (%s)", oversatt(rumstext(p)), oversatt(vaningsdata[p->floor].kort)); return;
	case P_AWAY: snprintf(ut, max, "%s", oversatt("Inte i huset just nu")); return;
	case P_ASSEMBLY: snprintf(ut, max, "%s", oversatt("V\212ntar p\214 \214tersamlingsplatsen utanf\232r entr\216n")); return;
	case P_INCAR: t = Tx("K\232r in i garaget p\214 {0}", vaning_et(p->floor)); break;
	case P_ROPE: snprintf(ut, max, "%s", oversatt(S.pano.finns && S.pano.setup == PH_LADDER ? "P\214 stegbilens stege, p\214 v\212g ner till gatan" : "H\212nger i selen l\212ngs fasaden")); return;
	default: return;
	}
	snprintf(ut, max, "%s", T_str(&t));
}

/* teknikern som har hissen som jobb (techOf), annars någon tekniker (tech); min = hissen är hens jobb */
static Person *tekniker_for(Hiss *e, int *min)
{
	Person *any = 0;
	int i;
	*min = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		if (p->dead || p->role != ROLL_HISSTEKNIKER) continue;
		if (p->job == e->id) { *min = 1; return p; }
		if (!any) any = p;
	}
	return any;
}
/* linbrottet och linbytet (cableStatus) */
Text hiss_linstatus(Hiss *e)
{
	int min;
	Person *t = tekniker_for(e, &min);
	if (e->mode == M_SNAPPED)
	{
		Text who;
		if (e->snap.ph == SN_FALL) return Tx("Korgen faller \320 f\214ngapparaten griper strax!");
		if (e->snap.ph == SN_EVAC && min) return Tx("{0} tar ut folk genom takluckan till {1} \320 {2} ute, {3} kvar", t->name, vaning_et(e->snap.exitF), taltext(e->snap.out), taltext(e->npass));
		who = min ? Tx("{0} \212r p\214 v\212g till {1}", t->name, vaning_et(e->snap.exitF)) : t ? Tx("Teknikern {0} g\232r klart ett annat jobb f\232rst", t->name)
			: DEF(S.techCallAt) ? Tx("Hissjouren \212r larmad") : Tx("V\212ntar p\214 hissjouren{0}", S.fire.finns ? " (brand)" : "");
		return Tx("{0} inst\212ngda i {1} s \341 {2}", taltext(e->npass), taltext(jsround(S.t - e->snap.t0)), T_in(who));
	}
	if (min && t->state == P_OFFICE)
	{
		double left = e->fault.need - t->workT;
		char kvar[24];
		if (left < 0) left = 0;
		if (left < 1) sprintf(kvar, "%ld min", (long)(jsround(left * 60) > 1 ? jsround(left * 60) : 1)); else sprintf(kvar, "%s h", taltext1(left));
		return Tx("{0} byter linor i schaktet ({1} %) \341 klar om ~{2} speltid", t->name, taltext(jsround(100 * (t->workT / e->fault.need < 1 ? t->workT / e->fault.need : 1))), kvar);
	}
	return min ? Tx("{0} \212r p\214 v\212g f\232r att byta linorna", t->name) : Tx("Linorna ska bytas \320 v\212ntar p\214 hissteknikern");
}
