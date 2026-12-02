/*
 * Kontrollpanelen till vänster om bilden (#side i panels.js): klockan och farten, incidentkorten med driftchefens
 * beslut, det man följer och driftradion. Ritas med QuickDraw-text (Geneva 9) i en egen offscreen-bild i
 * Kontor 95-färger och kopieras till fönstret när den har ritats om. Knapparna träffas med panel_klick.
 */
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Fonts.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#include "panel.h"
#include "../regi.h"
#include "../karna/drift.h"
#include "../kort.h"

#define RAD 11            /* radhöjden */
#define KANT 4

static GWorldPtr pg;
static short ph;          /* panelens höjd */
static short y;           /* nästa rad */
static Knapp knappar[PANEL_KNAPPAR];
static int nknappar;

static void farg(unsigned long c)
{
	RGBColor r;
	r.red = (unsigned short)(((c >> 16) & 255) * 257); r.green = (unsigned short)(((c >> 8) & 255) * 257); r.blue = (unsigned short)((c & 255) * 257);
	RGBForeColor(&r);
}
static void ruta(short x0, short y0, short x1, short y1, unsigned long c)
{
	Rect r;
	SetRect(&r, x0, y0, x1, y1);
	farg(c);
	PaintRect(&r);
}
/* upphöjd (ut = 1) eller nedsänkt kant, som Kontor 95 */
static void kant(short x0, short y0, short x1, short y1, int ut)
{
	farg(ut ? 0xffffff : 0x808080);
	MoveTo(x0, y1 - 1); LineTo(x0, y0); LineTo(x1 - 1, y0);
	farg(ut ? 0x404040 : 0xffffff);
	MoveTo(x0 + 1, y1 - 1); LineTo(x1 - 1, y1 - 1); LineTo(x1 - 1, y0 + 1);
}
static void skriv(short x, short yb, const char *s, unsigned long c)
{
	farg(c);
	MoveTo(x, yb);
	DrawText(s, 0, (short)strlen(s));
}
static short bredd(const char *s, int n) { return TextWidth(s, 0, (short)n); }

/* en text radbruten i bredden w; returnerar raderna den tog */
static int stycke(short x, short w, const char *s, unsigned long c)
{
	int n = (int)strlen(s), start = 0, rader = 0;
	while (start < n)
	{
		int slut = start, sista = -1;
		while (slut < n && bredd(s + start, slut - start + 1) <= w) { if (s[slut] == ' ') sista = slut; slut++; }
		if (slut < n && sista > start) slut = sista;
		y += RAD;
		if (y < ph) { farg(c); MoveTo(x, y - 2); DrawText(s, (short)start, (short)(slut - start)); }
		rader++;
		start = slut;
		while (start < n && s[start] == ' ') start++;
	}
	return rader;
}

static Knapp *knapp(short x, short w, const char *s, int handling, int arg, int pa)
{
	short y0 = y + 2, y1 = y + 15;
	ruta(x, y0, x + w, y1, pa ? 0xd8d8d8 : 0xc0c0c0);
	kant(x, y0, x + w, y1, !pa);
	skriv(x + (w - bredd(s, (int)strlen(s))) / 2, y1 - 4, s, 0x000000);
	if (nknappar < PANEL_KNAPPAR)
	{
		Knapp *k = &knappar[nknappar++];
		SetRect(&k->r, x, y0, x + w, y1); k->handling = handling; k->arg = arg; k->g = 0; k->nyckel[0] = 0;
		return k;
	}
	return 0;
}
/* en rad knappar som bryts när den blir för bred; off = grå och går inte att trycka på */
static short kx;
static void knapprad_borja(void) { kx = KANT + 4; }
static void knapprad_slut(void) { if (kx > KANT + 4) y += 16; }
static void kortknapp(const char *s, int g, int arg, int pa, int off, const char *nyckel)
{
	short w = bredd(s, (int)strlen(s)) + 10;
	Knapp *k;
	if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
	if (off)
	{
		short y0 = y + 2, y1 = y + 15;
		ruta(kx, y0, kx + w, y1, 0xc0c0c0); kant(kx, y0, kx + w, y1, 1);
		skriv(kx + 5, y1 - 4, s, 0x808080);
	}
	else if ((k = knapp(kx, w, s, PK_KORT, arg, pa)) != 0) { k->g = g; strcpy(k->nyckel, nyckel); }
	kx += w + 3;
}

static void titel(const char *s, unsigned long c)
{
	ruta(KANT, y, PANEL_B - KANT, ph, 0xc0c0c0);   /* (blockets grå bakgrund – det som blir över målas över efteråt) */
	ruta(KANT, y, PANEL_B - KANT, y + RAD + 2, c);
	skriv(KANT + 3, y + RAD - 1, s, 0xffffff);
	y += RAD + 2;
}
static void block_slut(short y0)
{
	y += 3;
	kant(KANT - 1, y0 - 1, PANEL_B - KANT + 1, y, 1);
	ruta(0, y, PANEL_B, ph, 0x008080);
	y += 4;
}

/* ---------- blocken ---------- */
/* regissören (crewNow i director.js): knappen, vem som klipper, vad som visas och vad hen tänker */
static void regin(const PanelLage *L)
{
	char s[400];
	const Tagning *t = L->regi ? regi_tagning() : 0;
	const char *rn = oversatt("Regiss\232ren");
	short w = bredd(rn, (int)strlen(rn)) + 10;
	knapp(KANT + 4, w, rn, PK_REGI, 0, regi_pa);
	if (L->regi) snprintf(s, sizeof(s), "\245 LIVE \341 %s", regi_vem());
	else snprintf(s, sizeof(s), "%s", oversatt(regi_pa ? "Du har kameran" : "Fri kamera \320 du scrollar sj\212lv"));
	TextFace(bold);
	skriv(KANT + 8 + w, y + 11, s, L->regi ? 0xc81e3a : 0x404040);
	TextFace(normal);
	y += 17;
	if (t) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&t->why), 0x000000);
	if (L->regi) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, regi_tanke(), 0x606060);
	else if (regi_pa) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("S\212g till n\212r jag ska ta \232ver bilden igen (A)."), 0x606060);
}

static const char *const FART[4] = { "1/4", "1/2", "1x", "2x" };
static void huvud(const PanelLage *L)
{
	short y0 = y;
	int i;
	titel("TORNET", 0x000080);
	{
		Text t = Tx("Dag {0} \341 {1} i huset \341 fr\232 {2}", taltext(S.day), taltext(S.npeople), taltext((long)S.seed));
		TextFace(bold);
		skriv(KANT + 4, y + RAD, klocka(hour()), 0x000000);
		TextFace(normal);
		skriv(KANT + 40, y + RAD, T_str(&t), 0x000000);
	}
	y += RAD + 2;
	knapp(KANT + 4, 34, L->paus ? ">" : "||", PK_PAUS, 0, L->paus);
	for (i = 0; i < 4; i++) knapp(KANT + 42 + i * 30, 28, FART[i], PK_FART, i, !L->paus && L->fart == i);
	knapp(PANEL_B - KANT - 34, 30, sprak_en ? "SV" : "EN", PK_SPRAK, 0, 0);
	y += 17;
	regin(L);
	block_slut(y0);
}

static void kortet(const Kort *k)
{
	const Beslut *b = beslut_nu(k->nyckel);
	short y0 = y;
	int i;
	titel(T_str(&k->rubrik), k->larm ? 0xc81e3a : 0x008080);
	ruta(KANT, y, PANEL_B - KANT, y + 2, 0xc0c0c0);
	for (i = 0; i < k->nrad; i++) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&k->rad[i]), 0x000000);
	if (spelaren_bestammer(k->nyckel))
	{
		char s[600];
		snprintf(s, sizeof(s), "%s %s", oversatt("Du best\212mmer:"), b ? T_str(&b->text) : "");
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, 0x7a2033);
		knapprad_borja();
		kortknapp(oversatt("L\214t driftchefen best\212mma"), GK_TILLBAKA, 0, 0, 0, k->nyckel);
		knapprad_slut();
	}
	else if (S.chiefOn && b)
	{
		char s[700];
		const char *t = T_str(&b->text), *w = T_str(&b->skal);
		if (w[0]) snprintf(s, sizeof(s), "%s: %s \320 %s", b->vem, t, w); else snprintf(s, sizeof(s), "%s: %s", b->vem, t);
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, 0x2a3f7a);
	}
	else if (k->fraga.mall) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&k->fraga), 0x404040);
	knapprad_borja();
	for (i = 0; i < k->nknapp; i++) kortknapp(T_str(&k->knapp[i].t), k->knapp[i].g, k->knapp[i].arg, k->knapp[i].on, k->knapp[i].off, k->nyckel);
	if (k->hiss >= 0 || k->vaning >= 0)
	{
		const char *s = oversatt(k->hiss >= 0 ? "Visa hissen" : "Visa v\214ningen");
		short w = bredd(s, (int)strlen(s)) + 10;
		if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
		knapp(kx, w, s, k->hiss >= 0 ? PK_VISA_HISS : PK_VISA_VANING, k->hiss >= 0 ? k->hiss : k->vaning, 0);
		kx += w + 3;
	}
	knapprad_slut();
	block_slut(y0);
}

static void foljer(const PanelLage *L)
{
	short y0 = y;
	char s[120];
	if (L->hiss >= 0)
	{
		Hiss *e = &S.elevators[L->hiss];
		{
			Text t = Tx("F\232ljer hiss {0}", e->name);
			titel(T_str(&t), 0x000080);
		}
		sprintf(s, "%s \245 %s kg \245 %d", vaning_et((int)floor(e->pos + 0.5)), taltext(jsround(cabinKg(e))), e->npass);
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, 0x000000);
		block_slut(y0);
	}
	else if (L->person >= 0)
	{
		Person *p = personById(L->person);
		if (!p) return;
		{
			Text t = Tx("F\232ljer {0}", p->name);
			titel(T_str(&t), 0x000080);
		}
		if (p->title) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt(p->title), 0x404040);
		if (p->why) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt(p->why), 0x000000);
		else if (p->task) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt(p->task), 0x000000);
		/* dagboken (pev): de senaste raderna */
		{
			int i;
			for (i = 0; i < 6 && y < ph - 60; i++)
			{
				const Dagbok *d = dagbok_rad(L->person, i);
				char rad[600];
				if (!d) break;
				snprintf(rad, sizeof(rad), "%s %s", klocka(d->h), T_str(&d->text));
				stycke(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x2a3f7a);
			}
		}
		block_slut(y0);
	}
	(void)s;
}

/* Framkalla (trig i incui.js): incidenten bryter ut direkt */
static const struct { int typ; const char *namn; } TRIG[16] = {
	{ INC_FIRE, "Brand" },
	{ INC_POWER, "Str\232mavbrott" },
	{ INC_STORM, "Storm" },
	{ INC_FAULT, "Hissfel" },
	{ INC_HEAT, "Het motor" },
	{ INC_CABLE, "Linbrott" },
	{ INC_PANO, "Fast p\214 fasaden" },
	{ INC_HEIST, "Kupp!" },
	{ INC_GONDOLA, "Gondolen k\212rvar" },
	{ INC_DOG, "Hunden rymmer" },
	{ INC_LEAK, "Vattenl\212cka" },
	{ INC_CRASH, "Hiss-O-Matic kraschar" },
	{ INC_TUNNEL, "T\214get st\214r i tunneln" },
	{ INC_PANIC, "Panik i hissen" },
	{ INC_PARTY, "Firmafest" },
	{ INC_RULLTRAPPA, "Rulltrappan stannar" },
};
static void framkalla(void)
{
	short y0 = y;
	int i;
	titel(oversatt("Framkalla"), 0x000080);
	kx = KANT + 4;
	for (i = 0; i < 16; i++)
	{
		const char *s = oversatt(TRIG[i].namn);
		short w = bredd(s, (int)strlen(s)) + 10;
		if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
		knapp(kx, w, s, PK_FRAMKALLA, TRIG[i].typ, 0);
		kx += w + 3;
	}
	y += 17;
	block_slut(y0);
}
/* styrlogiken, slumpen och driftchefen */
static void installningar(void)
{
	static const char *const NIVA[4] = { "Av", "Lugnt", "Normalt", "Kaos" };
	short y0 = y;
	int i;
	titel(oversatt("Styrlogik"), 0x000080);
	knapp(KANT + 4, 60, "SMART", PK_STYRLOGIK, STRAT_SMART, S.strategy == STRAT_SMART);
	knapp(KANT + 68, 70, "RUSNING", PK_STYRLOGIK, STRAT_PEAK, S.strategy == STRAT_PEAK);
	y += 17;
	skriv(KANT + 4, y + RAD, oversatt("Slumpen"), 0x000000);
	y += RAD + 1;
	for (i = 0; i < 4; i++) knapp(KANT + 4 + i * 54, 51, oversatt(NIVA[i]), PK_SLUMPEN, i, S.incLevel == i);
	y += 17;
	skriv(KANT + 4, y + RAD, oversatt("Driftchefen"), 0x000000);
	y += RAD + 1;
	knapp(KANT + 4, 100, oversatt("Sk\232ter huset"), PK_CHEF, 1, S.chiefOn);
	knapp(KANT + 108, 110, oversatt("Rast \320 jag best\212mmer"), PK_CHEF, 0, !S.chiefOn);
	y += 17;
	block_slut(y0);
}

/* informationsrutorna (notice i state.js): det som tog slut, med en sammanfattning – stängs med knappen */
#define NOTIS_VISAS 240.0
static void notiserna(void)
{
	int i;
	for (i = 0; i < 2 && y < ph - 80; i++)
	{
		const Notis *n = notis_rad(i);
		short y0 = y;
		const char *s;
		short w;
		Knapp *k;
		if (!n || S.t - n->t0 > NOTIS_VISAS) break;
		titel(T_str(&n->title), 0x008080);
		ruta(KANT, y, PANEL_B - KANT, y + 2, 0xc0c0c0);
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&n->text), 0x000000);
		s = oversatt("St\212ng");
		w = bredd(s, (int)strlen(s)) + 10;
		k = knapp(KANT + 4, w, s, PK_NOTIS, (int)n->id, 0);
		(void)k;
		y += 17;
		block_slut(y0);
	}
}

static void radion(void)
{
	short y0 = y;
	int i, n = 0;
	titel(oversatt("Driftradion"), 0x000080);
	for (i = 0; i < LOGG_MAX && n < 8 && y < ph - RAD; i++)
	{
		const Logg *L = logg_rad(i);
		char s[700];
		if (!L) break;
		if (!logg_radio(L)) continue;
		if (L->vem[0])
		{
			const char *w = L->skal.mall ? T_str(&L->skal) : "";
			if (w[0]) snprintf(s, sizeof(s), "%s %s: %s \320 %s", klocka(L->h), L->vem, T_str(&L->text), w);
			else snprintf(s, sizeof(s), "%s %s: %s", klocka(L->h), L->vem, T_str(&L->text));
		}
		else snprintf(s, sizeof(s), "%s %s", klocka(L->h), T_str(&L->text));
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, L->sort == LOGG_CHIEF ? 0x2a3f7a : 0x7a2033);
		n++;
	}
	if (!n) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("Lugnt. N\212stan f\232r lugnt."), 0x404040);
	block_slut(y0);
}

/* ---------- ytan ---------- */
int panel_init(short hojd)
{
	Rect r;
	SetRect(&r, 0, 0, PANEL_B, hojd);
	ph = hojd;
	if (NewGWorld(&pg, 16, &r, NULL, NULL, 0) != noErr && NewGWorld(&pg, 16, &r, NULL, NULL, useTempMem) != noErr) return 0;
	return 1;
}

void panel_rita(WindowPtr win, const PanelLage *L)
{
	CGrafPtr gammal;
	GDHandle gd;
	PixMapHandle pm = GetGWorldPixMap(pg);
	Rect r, dst;
	RGBColor svart = { 0, 0, 0 }, vit = { 0xFFFF, 0xFFFF, 0xFFFF };
	static Kort kort[KORT_MAX];   /* (statisk: korten är för stora för Mac OS 9:s stack) */
	int n, i;
	GetGWorld(&gammal, &gd);
	LockPixels(pm);
	SetGWorld(pg, NULL);
	TextFont(kFontIDGeneva); TextSize(9); TextFace(normal);
	SetRect(&r, 0, 0, PANEL_B, ph);
	ruta(0, 0, PANEL_B, ph, 0x008080);   /* (skrivbordet bakom blocken) */
	nknappar = 0;
	y = KANT;
	huvud(L);
	n = kort_bygg(kort, KORT_MAX);
	for (i = 0; i < n && y < ph - 40; i++) kortet(&kort[i]);
	foljer(L);
	notiserna();
	if (!n) { framkalla(); installningar(); }
	if (y < ph - 30) radion();
	SetGWorld(gammal, gd);
	SetPort(win);
	RGBForeColor(&svart); RGBBackColor(&vit);
	SetRect(&dst, 0, 0, PANEL_B, ph);
	CopyBits((BitMap *)*pm, &((GrafPtr)win)->portBits, &r, &dst, srcCopy, NULL);
	UnlockPixels(pm);
}

const Knapp *panel_klick(Point p)
{
	int i;
	for (i = 0; i < nknappar; i++) if (PtInRect(p, &knappar[i].r)) return &knappar[i];
	return 0;
}
