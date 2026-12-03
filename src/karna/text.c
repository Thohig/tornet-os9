/*
 * Texterna (sv.js och lang.js): mallarna översätts med tabellen som tools/sprak.mjs gör ur lang-en.js. Ingen
 * Toolbox här – samma kod körs på macOS i verktygen.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "karna.h"
#include "text.h"
#include "../sprak_en.h"

int sprak_en;

static char buf[32][512];   /* (roterande: T_in i T_in i samma anrop tar flera) */
static int nb;
static char *nasta(void) { nb = (nb + 1) & 31; return buf[nb]; }

static int jamfor(const char *a, const char *b) { return strcmp(a, b); }

static const char *sok(const char *sv)
{
	int lo = 0, hi = SPRAK_EN - 1;
	while (lo <= hi)
	{
		int m = (lo + hi) / 2, c = jamfor(sprak_tabell[m][0], sv);
		if (!c) return sprak_tabell[m][1];
		if (c < 0) lo = m + 1; else hi = m - 1;
	}
	return 0;
}
/* stor bokstav först i Mac Roman (även å, ä och ö), och tillbaka */
static int versal(unsigned char c) { return (c >= 'A' && c <= 'Z') || c == 0x81 || c == 0x80 || c == 0x85; }
static char gemen(unsigned char c) { return (char)(c >= 'A' && c <= 'Z' ? c + 32 : c == 0x81 ? 0x8C : c == 0x80 ? 0x8A : c == 0x85 ? 0x9A : c); }
static char stor(unsigned char c) { return (char)(c >= 'a' && c <= 'z' ? c - 32 : c == 0x8C ? 0x81 : c == 0x8A ? 0x80 : c == 0x9A ? 0x85 : c); }
const char *oversatt(const char *sv)
{
	int n = 0, cap = 0;
	const char *r;
	char *ut;
	if (!sprak_en || !sv) return sv;
	while (sv[n] == ' ') n++;   /* (tabellens mallar börjar aldrig med mellanslag – de som står först behålls) */
	r = sok(sv + n);
	if (!r && versal((unsigned char)sv[n]) && sv[n + 1])   /* (inte en ensam bokstav: tabellen har "a" -> "") */
	{
		/* "Ett piano" som "ett piano" med stor bokstav (direct i lang.js) */
		size_t len = strlen(sv + n);
		if (len > 511) len = 511;
		ut = nasta();
		memcpy(ut, sv + n, len); ut[len] = 0;   /* (inte strncpy, som fyller ut alla 512 byte: oversatt anropas ofta) */
		ut[0] = gemen((unsigned char)ut[0]);
		r = sok(ut);
		if (r && !r[0]) r = 0;
		cap = r != 0;
	}
	if (!r) return sv;
	if (!n && !cap) return r;
	ut = nasta();
	memset(ut, ' ', n); strncpy(ut + n, r, 511 - n); ut[511] = 0;
	if (cap) ut[n] = stor((unsigned char)ut[n]);
	return ut;
}

/* text i bilden (tr i pixart.js): hela texten som mall, eller en skylt i versaler */
const char *oversatt_bild(const char *sv)
{
	const char *t;
	int lo = 0, hi = SPRAK_VERSAL - 1;
	if (!sprak_en || !sv || !sv[0]) return sv;
	t = oversatt(sv);
	if (t != sv) return t;
	while (lo <= hi)
	{
		int m = (lo + hi) / 2, c = strcmp(sprak_versal[m][0], sv);
		if (!c) return sprak_versal[m][1];
		if (c < 0) lo = m + 1; else hi = m - 1;
	}
	return sv;
}

/* hur många värden mallen har: det högsta {n} + 1 */
static int antal(const char *m)
{
	int n = 0;
	for (; *m; m++) if (m[0] == '{' && m[1] >= '0' && m[1] <= '9' && m[2] == '}' && m[1] - '0' + 1 > n) n = m[1] - '0' + 1;
	return n;
}

void T_vsatt(Text *t, const char *mall, va_list ap)
{
	int n = antal(mall), i;
	t->mall = mall;
	for (i = 0; i < TEXT_VARDEN; i++)
	{
		const char *v = i < n ? va_arg(ap, const char *) : "";
		strncpy(t->v[i], v ? v : "", TEXT_VARDE - 1);
		t->v[i][TEXT_VARDE - 1] = 0;
	}
}
void T_satt(Text *t, const char *mall, ...)
{
	va_list ap;
	va_start(ap, mall);
	T_vsatt(t, mall, ap);
	va_end(ap);
}

/* ---------- loggen (log i state.js): husets händelser, och driftradion (chefens beslut och husets larm) ---------- */
Logg loggen[LOGG_MAX];
int nlogg, logg_forsta;    /* (en ring: den senaste på logg_forsta, n stycken bakåt) */
long logg_nr;              /* räknas upp för varje rad (panelen ser när något nytt kommit) */
void logg(int sort, int hiss, long pid, const char *mall, ...)
{
	va_list ap;
	Logg *L;
	logg_forsta = (logg_forsta + LOGG_MAX - 1) % LOGG_MAX;
	if (nlogg < LOGG_MAX) nlogg++;
	L = &loggen[logg_forsta];
	L->t = S.t; L->h = hour(); L->sort = sort; L->hiss = hiss; L->pid = pid; L->nr = ++logg_nr;
	L->skal.mall = 0; L->vem[0] = 0;
	va_start(ap, mall);
	T_vsatt(&L->text, mall, ap);
	va_end(ap);
}
void logg_beslut(const char *vem, int hiss, const Text *text, const Text *skal)
{
	Logg *L;
	logg(LOGG_CHIEF, hiss, -1, "{0}", "");
	L = &loggen[logg_forsta];
	L->text = *text;
	if (skal) L->skal = *skal;
	strncpy(L->vem, vem, sizeof(L->vem) - 1); L->vem[sizeof(L->vem) - 1] = 0;
}
const Logg *logg_rad(int i) { return i < nlogg ? &loggen[(logg_forsta + i) % LOGG_MAX] : 0; }
int logg_radio(const Logg *L) { return L->sort == LOGG_CHIEF || (L->sort == LOGG_ALERT && L->pid < 0); }
void logg_tom(void) { nlogg = 0; }

void incidentOver(int type);
/* ---------- informationsrutorna och dygnets händelser ---------- */
static Notis notiser[NOTIS_MAX];
static int nnotis;
static long notis_id;
void notis(int kind, Text title, Text text, int floor, int car)
{
	Notis *n;
	if (nnotis == NOTIS_MAX) { memmove(notiser, notiser + 1, (NOTIS_MAX - 1) * sizeof(Notis)); nnotis--; }
	n = &notiser[nnotis++];
	n->id = ++notis_id; n->kind = kind; n->title = title; n->text = text; n->t0 = S.t; n->floor = floor; n->car = car; n->stangd = 0; n->act = NA_INGEN; n->actArg = 0;
}
const Notis *notis_rad(int i)
{
	int k;
	for (k = nnotis - 1; k >= 0; k--) if (!notiser[k].stangd && i-- == 0) return &notiser[k];
	return 0;
}
void notis_stang(long id) { int k; for (k = 0; k < nnotis; k++) if (notiser[k].id == id) notiser[k].stangd = 1; }
void notis_tom(void) { nnotis = 0; }
void notis_knapp(int act, long arg) { if (nnotis) { notiser[nnotis - 1].act = act; notiser[nnotis - 1].actArg = arg; } }

static Handelse handelser[HANDELSE_MAX];
static int nhandelse;
void dag_handelse(int kind, Text title, Text text)
{
	Handelse *h;
	if (nhandelse == HANDELSE_MAX) return;
	h = &handelser[nhandelse++];
	h->h = hour(); h->kind = kind; h->title = title; h->text = text;
}
const Handelse *handelse_rad(int i) { return i >= 0 && i < nhandelse ? &handelser[i] : 0; }
void handelse_tom(void) { nhandelse = 0; }

void incidentOverT(int type, Text title, Text text, int floor, int car)
{
	notis(type, title, text, floor, car);
	dag_handelse(type, title, text);
	incidentOver(type);
}

/* ---------- dagböckerna ---------- */
/* kompakt: värdena efter varandra, åtskilda av \037 (en Text är nästan 400 byte, de flesta rader har ett värde) */
#define DAGBOK_V 104
static struct { long pid; float h; const char *mall; char v[DAGBOK_V]; } dagbok[DAGBOK_MAX];
static int ndagbok, dagbok_forsta;
void pev(Person *p, const char *mall, ...)
{
	va_list ap;
	Text t;
	int i, k = 0, n;
	dagbok_forsta = (dagbok_forsta + DAGBOK_MAX - 1) % DAGBOK_MAX;
	if (ndagbok < DAGBOK_MAX) ndagbok++;
	va_start(ap, mall);
	T_vsatt(&t, mall, ap);
	va_end(ap);
	dagbok[dagbok_forsta].pid = p->id; dagbok[dagbok_forsta].h = (float)hour(); dagbok[dagbok_forsta].mall = mall;
	n = antal(mall);
	for (i = 0; i < n && i < TEXT_VARDEN; i++)
	{
		const char *v = t.v[i];
		if (i && k < DAGBOK_V - 1) dagbok[dagbok_forsta].v[k++] = '\037';
		while (*v && k < DAGBOK_V - 1) dagbok[dagbok_forsta].v[k++] = *v++;
	}
	dagbok[dagbok_forsta].v[k] = 0;
}
const Dagbok *dagbok_rad(long pid, int i)
{
	static Dagbok ut;
	int k;
	for (k = 0; k < ndagbok; k++)
	{
		int j = (dagbok_forsta + k) % DAGBOK_MAX, n = 0, m = 0;
		const char *v;
		if (dagbok[j].pid != pid || i-- != 0) continue;
		ut.pid = pid; ut.h = dagbok[j].h; ut.text.mall = dagbok[j].mall;
		memset(ut.text.v, 0, sizeof(ut.text.v));
		for (v = dagbok[j].v; *v; v++)
		{
			if (*v == '\037') { n++; m = 0; if (n >= TEXT_VARDEN) break; continue; }
			if (m < TEXT_VARDE - 1) ut.text.v[n][m++] = *v;
		}
		return &ut;
	}
	return 0;
}
void dagbok_tom(void) { ndagbok = 0; }
const char *pnamn(Person *p) { char *ut = nasta(); snprintf(ut, 512, "%s (%ld)", p->name, p->id); return ut; }

/* ---------- inbäddade texter: en mall som värde i en annan (sv`… ${sv`…`}` i JS) ----------
 * Värdet blir "\001nr\002svensk text": nr pekar in i en ring av texter, och den svenska texten (kortad) står
 * kvar om ringen hunnit runt. Ringen sparar värdena kompakt (efter varandra, åtskilda av \037, som dagböckerna),
 * så att den räcker länge: styrlogikens förklaringar tar de flesta platserna, och en tekniker har samma uppdrag
 * (med hissens namn) en lång stund. */
#define INRE_MAX 1024
#define INRE_V 232
static struct { const char *mall; char v[INRE_V]; } inre[INRE_MAX];
static long inre_nr[INRE_MAX], inre_n;
const char *T_in(Text t)
{
	char *ut = nasta();
	int i = (int)(inre_n % INRE_MAX), n = antal(t.mall), j, k = 0, kort = 0, len = 0;
	if (n > TEXT_VARDEN) n = TEXT_VARDEN;
	for (j = 0; j < n; j++) len += (int)strlen(t.v[j]) + 1;
	kort = len > INRE_V;   /* (för långt: inbäddade värden behåller bara sitt nr, inte den svenska texten) */
	inre[i].mall = t.mall; inre_nr[i] = ++inre_n;
	for (j = 0; j < n; j++)
	{
		const char *v = t.v[j], *slut = kort && v[0] == '\001' ? strchr(v, '\002') : 0;
		if (j && k < INRE_V - 1) inre[i].v[k++] = '\037';
		while (*v && k < INRE_V - 1 && (!slut || v <= slut)) inre[i].v[k++] = *v++;
	}
	inre[i].v[k] = 0;
	sprintf(ut, "\001%ld\002", inre_n);
	{
		int m = (int)strlen(ut), was = sprak_en;
		sprak_en = 0;
		strncpy(ut + m, T_str(&t), TEXT_VARDE - 1 - m); ut[TEXT_VARDE - 1] = 0;
		sprak_en = was;
	}
	return ut;
}
static const char *varde(const char *v);
const char *T_varde(const char *v) { return v ? varde(v) : v; }
static const char *varde(const char *v)
{
	long nr;
	const char *s;
	if (v[0] != '\001') return oversatt(v);
	nr = atol(v + 1);
	s = strchr(v, '\002');
	if (nr > 0 && inre_nr[(nr - 1) % INRE_MAX] == nr)
	{
		Text t;
		const char *q;
		int j = 0, m = 0;
		t.mall = inre[(nr - 1) % INRE_MAX].mall;
		memset(t.v, 0, sizeof(t.v));
		for (q = inre[(nr - 1) % INRE_MAX].v; *q; q++)
		{
			if (*q == '\037') { j++; m = 0; if (j >= TEXT_VARDEN) break; continue; }
			if (m < TEXT_VARDE - 1) t.v[j][m++] = *q;
		}
		return T_str(&t);
	}
	return s ? s + 1 : "";
}

const char *T_str(const Text *t)
{
	char *ut = nasta();
	const char *m;
	int k = 0;
	if (!t->mall) { ut[0] = 0; return ut; }
	for (m = oversatt(t->mall); *m && k < 511; m++)
	{
		if (m[0] == '{' && m[1] >= '0' && m[1] <= '9' && m[2] == '}' && m[1] - '0' < TEXT_VARDEN)
		{
			const char *v = varde(t->v[m[1] - '0']);
			while (*v && k < 511) ut[k++] = *v++;
			m += 2;
			continue;
		}
		ut[k++] = *m;
	}
	ut[k] = 0;
	return ut;
}

const char *taltext(long n) { char *ut = nasta(); sprintf(ut, "%ld", n); return ut; }
const char *taltext1(double x)
{
	char *ut = nasta();
	long t = jsround(x * 10);
	if (t % 10 == 0) sprintf(ut, "%ld", t / 10); else sprintf(ut, "%s%ld.%ld", t < 0 ? "-" : "", labs(t) / 10, labs(t) % 10);
	return ut;
}
const char *vaning_et(int f) { return f >= 0 && f < V_FLOORS ? vaningsdata[f].etikett : "?"; }
const char *klocka(double h)
{
	char *ut = nasta();
	long m = (long)floor(h * 60);
	sprintf(ut, "%02ld:%02ld", (m / 60) % 24, m % 60);
	return ut;
}

Text Tx(const char *mall, ...)
{
	Text t;
	va_list ap;
	va_start(ap, mall);
	T_vsatt(&t, mall, ap);
	va_end(ap);
	return t;
}

/* ---------- driftchefens beslut ---------- */
static Beslut blogg[BESLUT_MAX];
static int nbeslut, bforsta;
static struct { char nyckel[12]; int rad; long nr; char manuell, spelare; } gallande[24];   /* nr = beslutets nummer (bnr), 0 = inget */
static int ngallande;
static long bnr;
static long radnr[BESLUT_MAX];
ChefSay chef_say;

const char *chef_namn(double h)
{
	int k, forsta = -1, andra = -1;
	for (k = 0; k < PERSONAL; k++) if (personal[k].post == POST_CHIEF) { if (forsta < 0) forsta = k; else if (andra < 0) andra = k; }
	if (forsta < 0) return "";
	return andra >= 0 && h >= personal[andra].from ? personal[andra].namn : personal[forsta].namn;
}
static int plats(const char *nyckel, int skapa)
{
	int i;
	for (i = 0; i < ngallande; i++) if (!strcmp(gallande[i].nyckel, nyckel)) return i;
	if (!skapa || ngallande >= 24) return -1;
	memset(&gallande[ngallande], 0, sizeof(gallande[0]));
	strncpy(gallande[ngallande].nyckel, nyckel, sizeof(gallande[0].nyckel) - 1);
	return ngallande++;
}
static void spara(const char *nyckel, int inc, int hiss, int info, Text *text, Text *skal, Text *say, int spelare);
int har_beslut(const char *nyckel) { int i = plats(nyckel, 0); return i >= 0 && gallande[i].nr != 0; }
int chef_fri(const char *nyckel) { int i = plats(nyckel, 0); return i < 0 || !gallande[i].manuell; }
int spelaren_bestammer(const char *nyckel) { return !chef_fri(nyckel); }
/* spelaren tog ett beslut (playerChose i chief.js): det gäller tills incidenten är över */
void spelaren_valde(const char *nyckel, int inc, int hiss, Text text)
{
	Text tom;
	int i;
	tom.mall = 0;
	spara(nyckel, inc, hiss, 0, &text, &tom, &tom, 1);
	i = plats(nyckel, 1);
	if (i >= 0) { gallande[i].manuell = 1; gallande[i].spelare = 1; }
	chef_say.until = S.chiefOn ? S.t + 4 : 0; chef_say.text = Tx("Okej \320 du best\212mmer!"); chef_say.dec = 0; chef_say.who[0] = 0;
}
/* spelaren lämnar tillbaka beslutet till chefen */
void chef_tillbaka(const char *nyckel)
{
	int i = plats(nyckel, 0);
	if (i < 0 || !gallande[i].manuell) return;
	gallande[i].manuell = 0;
	if (gallande[i].spelare) { gallande[i].nr = 0; gallande[i].spelare = 0; }
	if (S.chiefOn) { chef_say.text = Tx("Tack \320 jag tar det h\212rifr\214n."); chef_say.t0 = S.t; chef_say.until = S.t + 4; chef_say.dec = 0; }
}
static const char *sparaVem;   /* (beslut_av: någon annan än chefen) */
static void spara(const char *nyckel, int inc, int hiss, int info, Text *text, Text *skal, Text *say, int spelare)
{
	Beslut *b;
	int i;
	bforsta = (bforsta + BESLUT_MAX - 1) % BESLUT_MAX;
	if (nbeslut < BESLUT_MAX) nbeslut++;
	b = &blogg[bforsta]; radnr[bforsta] = ++bnr;
	strncpy(b->nyckel, nyckel, sizeof(b->nyckel) - 1); b->nyckel[sizeof(b->nyckel) - 1] = 0;
	b->inc = inc; b->hiss = hiss; b->info = info; b->t = S.t; b->h = hour(); b->text = *text; b->skal = *skal;
	strcpy(b->vem, spelare ? "Du" : sparaVem ? sparaVem : chef_namn(hour()));
	if (!info && (i = plats(nyckel, 1)) >= 0) { gallande[i].nr = bnr; gallande[i].spelare = 0; }
	if (spelare) return;
	chef_say.text = say->mall ? *say : *text; chef_say.t0 = S.t; chef_say.until = S.t + 10; chef_say.dec = !info;
	strcpy(chef_say.who, sparaVem ? sparaVem : "");
	logg_beslut(b->vem, hiss, text, skal);
}
void beslut(const char *nyckel, int inc, int hiss, Text text, Text skal, Text say) { spara(nyckel, inc, hiss, 0, &text, &skal, &say, 0); }
void beslut_info(const char *nyckel, int inc, int hiss, Text text, Text skal, Text say) { spara(nyckel, inc, hiss, 1, &text, &skal, &say, 0); }
void beslut_av(const char *who, const char *nyckel, int inc, int hiss, Text text, Text skal, Text say) { sparaVem = who; spara(nyckel, inc, hiss, 0, &text, &skal, &say, 0); sparaVem = 0; }
const char *chef_say_vem(void) { return chef_say.who[0] ? chef_say.who : chef_namn(hour()); }
const Beslut *beslut_rad(int i) { return i < nbeslut ? &blogg[(bforsta + i) % BESLUT_MAX] : 0; }
const Beslut *beslut_nu(const char *nyckel)
{
	int i, k;
	for (i = 0; i < ngallande; i++)
		if (!strcmp(gallande[i].nyckel, nyckel) && gallande[i].nr)
			for (k = 0; k < nbeslut; k++) if (radnr[(bforsta + k) % BESLUT_MAX] == gallande[i].nr) return &blogg[(bforsta + k) % BESLUT_MAX];
	return 0;
}
void beslut_slut(const char *nyckel)
{
	int i;
	for (i = 0; i < ngallande; i++) if (!strcmp(gallande[i].nyckel, nyckel)) { gallande[i].nr = 0; gallande[i].manuell = 0; gallande[i].spelare = 0; }
}
void beslut_tom(void) { nbeslut = 0; ngallande = 0; chef_say.until = 0; }
