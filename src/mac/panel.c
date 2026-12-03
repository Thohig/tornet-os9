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
#include <stdlib.h>

#include "panel.h"
#include "tal_mac.h"
#include "../regi.h"
#include "../karna/drift.h"
#include "../kort.h"
#include "../ritintern.h"
#include "../karna/tid.h"
#include "../beskriv.h"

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
static void klipp_panel(short x, short y0, short w, short h)
{
	Rect r;
	RgnHandle g = NewRgn();
	SetRect(&r, x, y0, x + w, y0 + h);
	RectRgn(g, &r);
	SetClip(g);
	DisposeRgn(g);
}
static void klipp_panel_av(void) { klipp_panel(0, 0, PANEL_B, 2000); }

/* en text radbruten i bredden w; returnerar raderna den tog */
static short port_y1, port_w;   /* (porträttet: raderna ovanför port_y1 är port_w smalare) */
static int stycke(short x, short w, const char *s, unsigned long c)
{
	int n = (int)strlen(s), start = 0, rader = 0;
	while (start < n)
	{
		int slut = start, sista = -1;
		short lw = y < port_y1 ? w - port_w : w;
		while (slut < n && bredd(s + start, slut - start + 1) <= lw) { if (s[slut] == ' ') sista = slut; slut++; }
		if (slut < n && sista > start) slut = sista;
		y += RAD;
		if (y < ph) { farg(c); MoveTo(x, y - 2); DrawText(s, (short)start, (short)(slut - start)); }
		rader++;
		start = slut;
		while (start < n && s[start] == ' ') start++;
	}
	return rader;
}

/* som stycke, men de första gra tecknen ritas grå (det guiden redan har sagt, mark() i intro.js) */
static void stycke_sagt(short x, short w, const char *s, unsigned long c, long gra)
{
	int n = (int)strlen(s), start = 0;
	while (start < n)
	{
		int slut = start, sista = -1;
		short lw = y < port_y1 ? w - port_w : w;
		while (slut < n && bredd(s + start, slut - start + 1) <= lw) { if (s[slut] == ' ') sista = slut; slut++; }
		if (slut < n && sista > start) slut = sista;
		y += RAD;
		if (y < ph)
		{
			int g = gra <= start ? 0 : gra >= slut ? slut - start : (int)(gra - start);
			MoveTo(x, y - 2);
			if (g) { farg(0x909090); DrawText(s, (short)start, (short)g); }
			if (slut - start - g > 0) { farg(c); DrawText(s, (short)(start + g), (short)(slut - start - g)); }
		}
		start = slut;
		while (start < n && s[start] == ' ') start++;
	}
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
		SetRect(&k->r, x, y0, x + w, y1); k->handling = handling; k->arg = arg; k->g = 0; k->nyckel[0] = 0; k->tips[0] = 0;
		return k;
	}
	return 0;
}
/* verktygstipset (data-hint): namnet (fetstil i rutan), förklaringen och varför knappen är grå */
static void tips(Knapp *k, const char *namn, const char *hint, const char *varfor)
{
	char g[200];
	if (!k) return;
	g[0] = 0;
	if (varfor && varfor[0]) { Text t = Tx("G\214r inte just nu: {0}", varfor); snprintf(g, sizeof(g), "%s", T_str(&t)); }
	snprintf(k->tips, sizeof(k->tips), "%s\n%s%s%s", namn ? namn : "", hint ? hint : "", g[0] ? "\n" : "", g);
}
/* en grå knapp har ingen handling, men verktygstipset säger varför (en yta utan något att göra) */
static Knapp *gra_yta(short x0, short y0, short x1, short y1)
{
	Knapp *k;
	if (nknappar >= PANEL_KNAPPAR) return 0;
	k = &knappar[nknappar++];
	SetRect(&k->r, x0, y0, x1, y1); k->handling = PK_INGEN; k->arg = 0; k->g = 0; k->nyckel[0] = 0; k->tips[0] = 0;
	return k;
}
/* en rad knappar som bryts när den blir för bred; off = grå och går inte att trycka på */
static short kx;
static void knapprad_borja(void) { kx = KANT + 4; }
static void knapprad_slut(void) { if (kx > KANT + 4) y += 16; }
static const char *kortTips;   /* (förklaringen till nästa kortknapp: choice(…, { why })) */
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
		if (kortTips) tips(gra_yta(kx, y0, kx + w, y1), s, kortTips, 0);
	}
	else if ((k = knapp(kx, w, s, g < 0 ? PK_VISNING : PK_KORT, arg, pa)) != 0)   /* (g < 0: rundvisningens knappar) */
	{
		k->g = g; strcpy(k->nyckel, nyckel);
		if (kortTips) tips(k, s, kortTips, 0);
	}
	kortTips = 0;
	kx += w + 3;
}

static void titel(const char *s, unsigned long c)
{
	ruta(KANT, y, PANEL_B - KANT, ph, 0xc0c0c0);   /* (blockets grå bakgrund – det som blir över målas över efteråt) */
	ruta(KANT, y, PANEL_B - KANT, y + RAD + 2, c);
	skriv(KANT + 3, y + RAD - 1, s, 0xffffff);
	y += RAD + 2;
}
/* en liten knapp längst till höger i rubriken som just ritades (✕ eller ▁ i JS: Mac Roman har dem inte) */
static void rubrikknapp(int nr, const char *s, int handling, int arg, const char *nyckel)
{
	short x1 = PANEL_B - KANT - 2 - nr * 15, x0 = x1 - 13, y1 = y - 2, y0 = y1 - RAD + 1;
	ruta(x0, y0, x1, y1, 0xc0c0c0);
	kant(x0, y0, x1, y1, 1);
	skriv(x0 + (13 - bredd(s, (int)strlen(s))) / 2, y1 - 3, s, 0x000000);
	if (nknappar < PANEL_KNAPPAR)
	{
		Knapp *k = &knappar[nknappar++];
		SetRect(&k->r, x0, y0, x1, y1); k->handling = handling; k->arg = arg; k->g = 0;
		if (nyckel) { strncpy(k->nyckel, nyckel, 11); k->nyckel[11] = 0; } else k->nyckel[0] = 0;
	}
}
/* rundvisningen lyfter fram blocket (focus i intro.js): en gul ram runt det som just ritades */
static void fokusram(short y0, int flagga)
{
	short y1 = y - 4;
	if (!(visning_fokus() & flagga) || y1 <= y0) return;
	ruta(KANT - 2, y0 - 2, PANEL_B - KANT + 2, y0, 0xffe14d); ruta(KANT - 2, y1, PANEL_B - KANT + 2, y1 + 2, 0xffe14d);
	ruta(KANT - 2, y0 - 2, KANT, y1 + 2, 0xffe14d); ruta(PANEL_B - KANT, y0 - 2, PANEL_B - KANT + 2, y1 + 2, 0xffe14d);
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
	{
		Text tt = L->regi ? Tx("{0} klipper bilden till det mest sev\212rda. Klicka i bilden f\232r att ta kameran sj\212lv \320 {1} tar den igen n\212r du sl\212pper den. (A) st\212nger av regiss\232ren.", regi_vem(), regi_vem())
			: regi_pa ? Tx("Du har kameran \320 {0} tar den igen n\212r du slutar f\232lja eller har l\214tit bli att scrolla en stund. (A) st\212nger av regiss\232ren.", regi_vem())
			: Tx("Du har kameran. Klicka (A) s\214 klipper {0} bilden \214t dig.", regi_vem());
		tips(knapp(KANT + 4, w, rn, PK_REGI, 0, regi_pa), rn, T_str(&tt), 0);
	}
	{
		/* kamerans verktyg (camTools i panels.js): biografläget, namnbrickorna och hjälpen */
		const char *bi = sprak_en ? "Cinema" : "Bio", *nb = sprak_en ? "Tags" : "Namn";
		short x = KANT + 4 + w + 3, wb = bredd(bi, (int)strlen(bi)) + 10, wn = bredd(nb, (int)strlen(nb)) + 10;
		tips(knapp(x, wb, bi, PK_BIO, 0, 0), oversatt("Biografl\212get"), oversatt("Bara bilden och textskylten (H)"), 0); x += wb + 2;
		tips(knapp(x, wn, nb, PK_BRICKOR, 0, L->brickor), oversatt("Namnbrickor"), oversatt("Namnen \232ver alla i bild (T)"), 0); x += wn + 2;
		tips(knapp(x, 16, "?", PK_HJALP, 0, 0), oversatt("Hj\212lp"), oversatt("Vad du tittar p\214 \320 och varf\232r Tornet g\232r sig b\212st p\214 en dator"), 0);
	}
	{
		const char *lj = oversatt("Ljud"), *mu = oversatt("Musik ");
		short wm = bredd(mu, (int)strlen(mu)) + 10, wl = bredd(lj, (int)strlen(lj)) + 10;
		knapp(PANEL_B - KANT - 4 - wm, wm, mu, PK_MUSIK, 0, L->musik);
		tips(knapp(PANEL_B - KANT - 7 - wm - wl, wl, lj, PK_LJUD, 0, L->ljud), lj, oversatt(L->ljud ? "Ljudet \212r p\214 (M)" : "Ljudet \212r av (M)"), 0);
	}
	y += 17;
	if (L->regi) snprintf(s, sizeof(s), "\245 LIVE \341 %s", regi_vem());
	else snprintf(s, sizeof(s), "%s", oversatt(regi_pa ? "Du har kameran" : "Fri kamera \320 du scrollar sj\212lv"));
	TextFace(bold);
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, L->regi ? 0xc81e3a : 0x404040);
	TextFace(normal);
	if (t) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, regi_visar(t), 0x000000);
	if (L->regi) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, regi_tanke(), 0x606060);
	else if (regi_pa) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt(L->paus ? "Pausat. Jag h\212mtar mer kaffe." : "S\212g till n\212r jag ska ta \232ver bilden igen (A)."), 0x606060);
}

/* rundvisningen (paint i intro.js): guidens replik, var de är och knapparna */
static void rundvisningen(const PanelLage *L)
{
	int fas = visning_fas();
	short y0 = y;
	char rad[700];
	const char *vem = guideName(), *say;
	if (fas < 0 && !L->erbjud) return;
	if (fas == VP_DONE) return;
	if (fas < 0)
	{
		Text t = Tx("Hej och v\212lkommen till Tornet! Jag heter {0} och sitter i receptionen. Vill du att jag visar dig runt? Huset forts\212tter som vanligt under tiden \320 h\212nder det n\214got g\214r vi och tittar.", vem);
		titel(oversatt("Rundvisning"), 0x008080);
		snprintf(rad, sizeof(rad), "%s: %s", vem, T_str(&t));
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x000000);
		knapprad_borja();
		{ Text h = Tx("{0} sitter kvar i receptionen \320 du kan fr\214ga henne sedan (?)", vem); kortTips = T_str(&h); }
		kortknapp(oversatt("Nej tack"), -1, VK_NEJ, 0, 0, "");
		{ Text h = Tx("{0} ringer efter en vikarie och visar sedan runt", vem); kortTips = T_str(&h); }
		kortknapp(oversatt("Ja tack!"), -1, VK_JA, 1, 0, "");
		knapprad_slut();
		block_slut(y0);
		return;
	}
	if (fas == VP_ORDER)
	{
		say = visning_bestalld(&vem);
		titel(oversatt("Rundvisning"), 0x008080);
		{
			Text t = Tx("{0}", say);
			snprintf(rad, sizeof(rad), "%s: %s", vem, T_str(&t));
		}
	}
	else
	{
		const Text *t = visning_line();
		Text h = Tx("Rundvisning \341 {0}{1}", visning_stopTitle(), fas == VP_GO ? oversatt(" \341 p\214 v\212g") : "");
		titel(T_str(&h), 0x008080);
		snprintf(rad, sizeof(rad), "%s: %s", vem, t ? T_str(t) : "\311");
		{ char *q = strstr(rad, ".."); if (q) memmove(q, q + 1, strlen(q)); }   /* (driftText: replace('..', '.')) */
	}
	{
		long sagt = fas != VP_ORDER ? tal_sagt() : -1;
		if (sagt > 0) stycke_sagt(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x000000, (long)strlen(vem) + 2 + sagt);
		else stycke(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x000000);
	}
	if (fas != VP_ORDER)
	{
		/* prickarna: stoppen som visats, stoppet nu och de som är kvar (tour-dots) */
		int j;
		for (j = 0; j < visning_nstopp(); j++)
		{
			short px = KANT + 6 + j * 12;
			Rect pr;
			int v = visning_prick(j);
			SetRect(&pr, px, y + 4, px + 8, y + 12);
			farg(v == 2 ? 0x606060 : v == 1 ? 0x008080 : 0xffffff); PaintOval(&pr);
			farg(0x404040); FrameOval(&pr);
		}
		y += 14;
	}
	knapprad_borja();
	if (fas == VP_ORDER) { kortTips = oversatt("Ingen rundvisning den h\212r g\214ngen"); kortknapp(oversatt("Avbest\212ll"), -1, VK_SLUT, 0, 0, ""); }
	else
	{
		/* (verktygstipsen som i intro.js; "Säg det igen" och "Avsluta rundvisningen" har tipset som namn) */
		{ Text h = Tx("F\232lj {0} med kameran", vem); kortTips = T_str(&h); }
		kortknapp(oversatt("F\232lj"), -1, VK_FOLJ, 0, 0, "");
		kortknapp(oversatt("S\212g det igen"), -1, VK_IGEN, 0, !visning_line(), "");
		if (fas == VP_GO || fas == VP_AT) { Text h = Tx("{0} slutar prata och g\214r till n\212sta stopp", vem); kortTips = T_str(&h); kortknapp(oversatt("G\214 vidare "), -1, VK_NASTA, 0, !visning_kanGaVidare(), ""); }
		kortknapp(oversatt("Avsluta rundvisningen"), -1, VK_SLUT, 0, 0, "");
	}
	knapprad_slut();
	block_slut(y0);
}

static const char *const FART[4] = { "1/4", "1/2", "1x", "2x" };
static void lankar(void);
static void forvarning(void);
static void tidslinje(void);
static void dagensRad(void);
static void huvud(const PanelLage *L)
{
	short y0 = y;
	int i;
	titel("TORNET", 0x000080);
	tips(gra_yta(KANT, y - RAD - 2, KANT + 60, y), "TORNET", oversatt("Hissarna styrs av Hiss-O-Matic 3000"), 0);
	{
		Text t = Tx("Dag {0} \341 {1} i huset \341 fr\232 {2}", taltext(S.day), taltext(S.npeople), taltext((long)S.seed));
		TextFace(bold);
		skriv(KANT + 4, y + RAD, klocka(hour()), 0x000000);
		TextFace(normal);
		skriv(KANT + 40, y + RAD, T_str(&t), 0x000000);
	}
	y += RAD + 2;
	{
		/* dygnets fas och vädret (playHtml) */
		static const double GR[7] = { 7, 9.5, 11.2, 13.4, 15.8, 18.5, 22 };
		static const char *const FAS[8] = { "Tidig morgon", "Morgonrusning", "F\232rmiddag", "Lunchrusning", "Eftermiddag", "Hemg\214ng", "Kv\212ll", "Natt" };
		double h = hour();
		int i2 = 0;
		char vader[60];
		const char *fas;
		while (i2 < 7 && h >= GR[i2]) i2++;
		fas = oversatt(FAS[i2]);
		snprintf(vader, sizeof(vader), " \341 %ld \241C%s", (long)jsround(S.weatherTemp), S.storm.finns ? " \341 storm" : "");
		TextFace(bold); skriv(KANT + 4, y + RAD - 1, fas, 0x000000); TextFace(normal);
		TextFace(bold); i2 = bredd(fas, (int)strlen(fas)); TextFace(normal);
		skriv(KANT + 4 + i2, y + RAD - 1, vader, S.weatherCold > 0 ? 0x2a5db0 : 0x404040);
		y += RAD;
	}
	tips(knapp(KANT + 4, 34, L->paus ? ">" : "||", PK_PAUS, 0, L->paus), oversatt(L->paus ? "Spela" : "Paus"), oversatt("Mellanslag"), 0);
	for (i = 0; i < 4; i++)
	{
		Text tt = Tx("Fart {0}", FART[i]);
		tips(knapp(KANT + 42 + i * 30, 28, FART[i], PK_FART, i, !L->paus && !L->spola && L->fart == i), T_str(&tt), oversatt("Snabbare och l\214ngsammare med + och -"), 0);
	}
	if (L->spola || L->kanSpola)   /* (spola fram natten, N) */
	{
		Text tt = L->spola ? Tx("Spolar natten i {0}x \320 tryck f\232r att sluta (N)", "12") : Tx("Spola fram natten i {0}x \320 stannar p\214 morgonen eller n\212r n\214got h\212nder (N)", "12");
		tips(knapp(KANT + 163, 22, ">>", PK_SPOLA, 0, L->spola), oversatt(L->spola ? "Sluta spola" : "Till morgonen"), T_str(&tt), 0);
	}
	{
		/* språkflaggorna (flagBtn i panels.js): svenska och engelska, den valda intryckt */
		int en;
		for (en = 0; en < 2; en++)
		{
			short bx = (short)(PANEL_B - KANT - 4 - 22 - (en ? 0 : 24)), fx0 = bx + 3, fy0 = y + 4, i2;
			Knapp *k = knapp(bx, 22, "", PK_INST, 20 + en, sprak_en == en);
			if (!en)
			{
				ruta(fx0, fy0, fx0 + 16, fy0 + 10, 0x006aa7);
				ruta(fx0 + 5, fy0, fx0 + 7, fy0 + 10, 0xfecc00); ruta(fx0, fy0 + 4, fx0 + 16, fy0 + 6, 0xfecc00);
			}
			else
			{
				ruta(fx0, fy0, fx0 + 16, fy0 + 10, 0x012169);
				for (i2 = 0; i2 < 16; i2++)
				{
					short dy = (short)(i2 * 10 / 16);
					ruta(fx0 + i2, fy0 + dy, fx0 + i2 + 1, fy0 + dy + 2, 0xffffff); ruta(fx0 + i2, fy0 + 9 - dy - 1, fx0 + i2 + 1, fy0 + 9 - dy + 1, 0xffffff);
					ruta(fx0 + i2, fy0 + dy, fx0 + i2 + 1, fy0 + dy + 1, 0xc8102e); ruta(fx0 + i2, fy0 + 9 - dy, fx0 + i2 + 1, fy0 + 10 - dy, 0xc8102e);
				}
				ruta(fx0 + 6, fy0, fx0 + 10, fy0 + 10, 0xffffff); ruta(fx0, fy0 + 3, fx0 + 16, fy0 + 7, 0xffffff);
				ruta(fx0 + 7, fy0, fx0 + 9, fy0 + 10, 0xc8102e); ruta(fx0, fy0 + 4, fx0 + 16, fy0 + 6, 0xc8102e);
			}
			tips(k, en ? "English" : "Svenska", en ? "The game in English" : "Spelet p\214 svenska", 0);
		}
	}
	y += 17;
	regin(L);
	y += 2;
	lankar();
	y += 16;
	tidslinje();
	dagensRad();
	block_slut(y0);
}

/* informationsrutorna bland korten (linbrott, flytt, ambulans) är ihopfällda medan en incident pågår (incIsOpen i
 * hud.js) – ett klick på rubriken fäller ut dem */
static char kortOppna[8][12];
static int nkortOppna;
static char kortIhop[8][12];
static int nkortIhop;
static int kortVisas(const char *nyckel);
static void laggTill(char (*l)[12], int *n, const char *k);
static void taBort(char (*l)[12], int *n, const char *k);
/* fäll ut eller ihop kortet (foldInc): ett utfällt kort fälls ihop och tvärtom */
void panel_kort_oppna(const char *nyckel)
{
	int i;
	if (kortVisas(nyckel)) { laggTill(kortIhop, &nkortIhop, nyckel); for (i = 0; i < nkortOppna; i++) if (!strcmp(kortOppna[i], nyckel)) strcpy(kortOppna[i], kortOppna[--nkortOppna]); return; }
	taBort(kortIhop, &nkortIhop, nyckel);
	if (nkortOppna < 8) { strncpy(kortOppna[nkortOppna], nyckel, 11); kortOppna[nkortOppna][11] = 0; nkortOppna++; }
}
static int kortOppen(const char *nyckel)
{
	int i;
	for (i = 0; i < nkortOppna; i++) if (!strcmp(kortOppna[i], nyckel)) return 1;
	return 0;
}
/* korten spelaren har fällt ihop (incFolded) och informationskorten hen har stängt (S.dismissed); ett kort som
 * försvinner glöms, så att nästa gång det kommer är det utfällt igen */
static char kortStangt[8][12];
static int nkortStangt;
static int finnsI(char (*l)[12], int n, const char *k) { int i; for (i = 0; i < n; i++) if (!strcmp(l[i], k)) return i; return -1; }
static void laggTill(char (*l)[12], int *n, const char *k) { if (*n < 8 && finnsI(l, *n, k) < 0) { strncpy(l[*n], k, 11); l[*n][11] = 0; (*n)++; } }
static void taBort(char (*l)[12], int *n, const char *k) { int i = finnsI(l, *n, k); if (i < 0) return; (*n)--; if (i != *n) memcpy(l[i], l[*n], 12); }
void panel_kort_stang(const char *nyckel) { laggTill(kortStangt, &nkortStangt, nyckel); }
static void glom_kort(const Kort *kort, int n)
{
	int i, k;
	for (i = nkortIhop - 1; i >= 0; i--) { for (k = 0; k < n && strcmp(kort[k].nyckel, kortIhop[i]); k++) ; if (k == n) taBort(kortIhop, &nkortIhop, kortIhop[i]); }
	for (i = nkortStangt - 1; i >= 0; i--) { for (k = 0; k < n && strcmp(kort[k].nyckel, kortStangt[i]); k++) ; if (k == n) taBort(kortStangt, &nkortStangt, kortStangt[i]); }
}
/* är kortet utfällt? (incIsOpen: ihopfällt av spelaren nej, utfällt av spelaren ja, annars incidenter och kort med
 * val utfällda, informationen bara när ingen incident pågår) */
static int kortVisas_(const Kort *k, int incident)
{
	if (finnsI(kortIhop, nkortIhop, k->nyckel) >= 0) return 0;
	return kortOppen(k->nyckel) || !incident || k->larm || k->nknapp;
}
static const Kort *visadeKort;
static int nvisadeKort, visadeInc;
static int kortVisas(const char *nyckel)
{
	int i;
	for (i = 0; i < nvisadeKort; i++) if (!strcmp(visadeKort[i].nyckel, nyckel)) return kortVisas_(&visadeKort[i], visadeInc);
	return 0;
}
static void kortet(const Kort *k, int incident)
{
	const Beslut *b = beslut_nu(k->nyckel);
	short y0 = y;
	int i;
	if (finnsI(kortStangt, nkortStangt, k->nyckel) >= 0) return;
	if (!kortVisas_(k, incident))
	{
		char rad[200];
		snprintf(rad, sizeof(rad), "\xC8 %s", T_str(&k->rubrik));
		titel(rad, 0x008080);
		if (nknappar < PANEL_KNAPPAR)
		{
			Knapp *kn = &knappar[nknappar++];
			SetRect(&kn->r, KANT, y0, PANEL_B - KANT, y);
			kn->handling = PK_KORT_VIK; kn->arg = 0; kn->g = 0; strcpy(kn->nyckel, k->nyckel);
		}
		block_slut(y0);
		return;
	}
	/* (en incident som spelaren kan åtgärda blinkar – inte när driftchefen sköter den) */
	titel(T_str(&k->rubrik), !k->larm ? 0x008080 : !S.chiefOn && ((long)(TickCount() / 30) & 1) ? 0x7a0f1f : 0xc81e3a);
	rubrikknapp(0, "_", PK_KORT_VIK, 0, k->nyckel);
	if (!k->larm) rubrikknapp(1, "x", PK_KORT_STANG, 0, k->nyckel);
	ruta(KANT, y, PANEL_B - KANT, y + 2, 0xc0c0c0);
	for (i = 0; i < k->nrad; i++) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&k->rad[i]), 0x000000);
	if (spelaren_bestammer(k->nyckel))
	{
		char s[600];
		snprintf(s, sizeof(s), "%s %s", oversatt("Du best\212mmer:"), b ? T_str(&b->text) : "");
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, 0x7a2033);
		knapprad_borja();
		kortTips = oversatt("Driftchefen tar \232ver beslutet igen");
		kortknapp(oversatt("L\214t driftchefen best\212mma"), GK_TILLBAKA, 0, 0, 0, k->nyckel);
		knapprad_slut();
	}
	else if ((S.chiefOn || !strcmp(k->nyckel, "heist")) && b)
	{
		char s[700];
		const char *t = T_str(&b->text), *w = T_str(&b->skal);
		if (w[0]) snprintf(s, sizeof(s), "%s: %s \320 %s", b->vem, t, w); else snprintf(s, sizeof(s), "%s: %s", b->vem, t);
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, 0x2a3f7a);
		if (k->nknapp) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("Ta \232ver beslutet:"), 0x404040);
	}
	else if ((S.chiefOn || !strcmp(k->nyckel, "heist")) && k->nknapp)
	{
		/* chefen har inte bestämt något än (chiefLine i hud.js); under kuppen bestämmer polisens insatsledare */
		char s[200];
		if (!strcmp(k->nyckel, "heist")) snprintf(s, sizeof(s), "%s %s", oversatt("Insatsledaren"), oversatt("\212r p\214 v\212g\311"));
		else snprintf(s, sizeof(s), "%s %s", chef_namn(hour()), oversatt("h\214ller \232gonen p\214 sk\212rmarna\311"));
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, s, 0x2a3f7a);
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("Ta \232ver beslutet:"), 0x404040);
	}
	else if (k->fraga.mall) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&k->fraga), 0x404040);
	knapprad_borja();
	for (i = 0; i < k->nknapp; i++)
	{
		char namn[80];
		snprintf(namn, sizeof(namn), "%s", T_str(&k->knapp[i].t));
		kortTips = k->knapp[i].why.mall ? T_str(&k->knapp[i].why) : 0;
		kortknapp(namn, k->knapp[i].g, k->knapp[i].arg, k->knapp[i].on, k->knapp[i].off, k->nyckel);
	}
	if (k->hiss >= 0 || k->vaning >= 0)
	{
		char s[80];
		short w;
		Knapp *kn;
		snprintf(s, sizeof(s), "%s", k->vnamn.mall ? T_str(&k->vnamn) : oversatt(k->hiss >= 0 ? "Visa hissen" : "Visa v\214ningen"));
		w = bredd(s, (int)strlen(s)) + 10;
		if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
		kn = knapp(kx, w, s, k->hiss >= 0 ? PK_VISA_HISS : PK_VISA_VANING, k->hiss >= 0 ? k->hiss : k->vaning, 0);
		if (k->vtips.mall) tips(kn, s, T_str(&k->vtips), 0);
		kx += w + 3;
	}
	for (i = 0; i < k->nvisa; i++)
	{
		/* knappar som visar något: valvet, hjälten, hunden, pannrummet … */
		const char *s = T_str(&k->visa[i].t);
		short w = bredd(s, (int)strlen(s)) + 10;
		int h = k->visa[i].typ == KV_HISS ? PK_VISA_HISS : k->visa[i].typ == KV_VANING ? PK_VISA_VANING : PK_KAMERA_MED;
		Knapp *kn;
		if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
		kn = knapp(kx, w, s, h, (int)k->visa[i].arg, 0);
		if (k->visa[i].tips.mall) tips(kn, s, T_str(&k->visa[i].tips), 0);
		kx += w + 3;
	}
	knapprad_slut();
	if (k->tips.mall) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&k->tips), 0x606060);
	block_slut(y0);
}

/* Framkalla (trig i incui.js): incidenten bryter ut direkt */
#define NTRIG 26
static const struct { int typ; const char *namn, *hint; } TRIG[NTRIG] = {
	{ INC_FIRE, "Brand", "Det b\232rjar brinna \320 p\214 vald v\214ning eller en slumpad" },
	{ INC_POWER, "Str\232mavbrott", "Str\232mmen g\214r i hela huset" },
	{ INC_STORM, "Storm", "Ett ov\212der: de h\232ga schakten svajar" },
	{ INC_FAULT, "Hissfel", "En slumpad hiss g\214r s\232nder" },
	{ INC_HEAT, "Het motor", "En motor \232verhettas" },
	{ INC_CABLE, "Linbrott", "Linorna g\214r av i en hiss" },
	{ INC_PANO, "Fast p\214 fasaden", "Panoramahissen fastnar utanf\232r huset \320 de inst\212ngda m\214ste firas ner" },
	{ INC_HEIST, "Kupp!", "Ett r\214narg\212ng tar \232ver huset f\232r att t\232mma valvet p\214 5:an. \200r lastkajen upptagen v\212ntar g\212nget tills den \212r ledig" },
	{ INC_GONDOLA, "Gondolen k\212rvar", "F\232nsterputsarens gondol fastnar mitt p\214 fasaden \320 bara n\212r han \212r ute och putsar (ungef\212r 08\32016)" },
	{ INC_DOG, "Hunden rymmer", "En pudel sliter sig ur kopplet (eller smiter ut ur kenneln p\214 Vovve Spa) och springer runt i huset" },
	{ INC_LEAK, "Vattenl\212cka", "Ett vattenr\232r spricker p\214 en slumpad v\214ning \320 vattnet rinner ned\214t och in i hisschakten" },
	{ INC_CRASH, "Hiss-O-Matic kraschar", "Styrsystemet g\214r ner: hissarna g\214r i n\232dl\212ge och stannar p\214 varje v\214ning" },
	{ INC_TUNNEL, "T\214get st\214r i tunneln", "Signalfel: t\214get fastnar i tunneln och perrongen fylls" },
	{ INC_PANIC, "Panik i hissen", "En fullsatt hiss tv\212rstannar mellan tv\214 v\214ningar \320 och n\214gon f\214r cellskr\212ck" },
	{ INC_PARTY, "Firmafest", "Ett f\232retag har fest: kollegor med ballonger och en t\214rta p\214 v\212g genom huset (eftermiddag, en g\214ng per dygn)" },
	{ INC_RULLTRAPPA, "Rulltrappan stannar", "N\232dstoppet l\232ser ut och rulltrappan till mellanplanet tv\212rstannar" },
	{ TRIG_BLIXT, "Blixt", "Blixten sl\214r ner (och ibland ut str\232mmen)" },
	{ TRIG_AMBULANS, "Ambulans", "N\214gon svimmar" },
	{ TRIG_FLYTT, "Flytt", "Ett hush\214ll flyttar" },
	{ TRIG_VIP, "VIP", "VIP-helikoptern landar" },
	{ TRIG_TAG, "T\214gst\232rning", "T\214get blir f\232rsenat" },
	{ TRIG_KYLA, "Kyla", "En kall dag: d\232rrarna i entr\216n tar emot" },
	{ TRIG_VARME, "V\212rmeb\232lja", "Motorerna kyls s\212mre" },
	{ TRIG_BUSS, "Turistbuss!", "Stadsturen: en guide och fjorton turister ska se takterrassen och Sky Caf\216. Kommer bara n\212r de har \232ppet" },
	{ TRIG_VISNING, "Rundvisning", 0 },
	{ TRIG_KAOS, "Murphys lag", 0 },
};
/* turistbussen: när den kan komma (Sky Café och takterrassen måste ha öppet – busBtn i panels.js) */
static void bussNar(char *hint, size_t max)
{
	double h = busFrom(hour());
	char nar[120];
	nar[0] = 0;
	if (h < 0) snprintf(nar, sizeof(nar), "%s", oversatt("St\212ngt f\232r i dag \320 bussen kommer i morgon"));
	else if (h > hour()) { Text t = Tx("Kommer f\232rst kl {0}", klocka(h)); snprintf(nar, sizeof(nar), "%s", T_str(&t)); }
	if (nar[0]) { strncat(hint, "\n", max - strlen(hint) - 1); strncat(hint, nar, max - strlen(hint) - 1); }
}
/* varför en framkalla-knapp är grå (trig.why i incui.js) */
static const char *trig_varfor(int typ)
{
	const char *brand = "det brinner i huset";
	int k;
	Hiss *P = 0;
	switch (typ)
	{
	case INC_FIRE: return "det brinner redan";
	case INC_PANO:
		for (k = 0; k < HISSAR; k++) if (S.elevators[k].facade) P = &S.elevators[k];
		return S.pano.finns ? "panoramahissen sitter redan fast" : P && P->panoNext ? "den hackar redan \320 den fastnar n\212sta g\214ng den k\232r med folk" : "panoramahissen k\232r inte som vanligt just nu";
	case INC_HEIST: return S.heist.finns ? "kuppen p\214g\214r redan" : "g\212nget v\212ntar redan p\214 sin chans";
	case INC_GONDOLA: return S.gondola.finns ? "gondolen sitter redan fast" : S.fire.finns ? brand : !S.power ? "str\232mmen \212r borta" : "f\232nsterputsaren \212r inte ute och putsar just nu";
	case INC_DOG: return S.dog.finns ? "en hund \212r redan l\232s" : S.fire.finns ? brand : "str\232mmen \212r borta";
	case INC_LEAK: return "en l\212cka p\214g\214r redan";
	case INC_CRASH: return S.crash.finns ? "systemet ligger redan nere" : S.fire.finns ? brand : "str\232mmen \212r borta";
	case INC_TUNNEL: return S.tunnel.finns ? "t\214get st\214r redan i tunneln" : S.fire.finns ? brand : "inga t\214g g\214r just nu";
	case INC_PANIC: return S.panic.finns ? "n\214gon har redan panik" : S.fire.finns ? brand : "ingen hiss \212r fullsatt och p\214 v\212g just nu";
	case INC_PARTY: return S.party.finns ? "festen p\214g\214r redan" : S.partyDay == S.day ? "det har redan varit fest i dag" : "det \212r inte eftermiddag p\214 kontoren";
	case INC_RULLTRAPPA: return S.rulltrappa.finns ? "rulltrappan st\214r redan still" : V_MEZZ < 0 ? "huset har ingen rulltrappa" : S.fire.finns ? brand : "str\232mmen \212r borta";
	case TRIG_BUSS: return S.fire.finns ? brand : "bussen \212r redan h\212r";
	}
	return "den p\214g\214r redan";
}
static void framkalla(const PanelLage *L)
{
	short y0 = y;
	int i;
	titel(oversatt("Framkalla"), 0x000080);
	kx = KANT + 4;
	for (i = 0; i < NTRIG; i++)
	{
		const char *s = oversatt(TRIG[i].namn);
		short w = bredd(s, (int)strlen(s)) + 10;
		int av = trig_av(TRIG[i].typ);
		if (TRIG[i].typ == TRIG_KAOS) continue;   /* (Murphys lag har en egen rad med sitt lock) */
		if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
		{
			Knapp *kn;
			char hint[300];
			hint[0] = 0;
			if (TRIG[i].hint) snprintf(hint, sizeof(hint), "%s", oversatt(TRIG[i].hint));
			if (TRIG[i].typ == TRIG_VISNING) { Text t = Tx("{0} ringer efter en vikarie till disken och visar en g\212st runt i huset \320 du f\232ljer med", guideName()); snprintf(hint, sizeof(hint), "%s", T_str(&t)); }
			if (TRIG[i].typ == TRIG_BUSS && !av) bussNar(hint, sizeof(hint));
			if (av)
			{
				/* (grå: det går inte just nu – tipset säger varför) */
				short a = y + 2, b = y + 15;
				ruta(kx, a, kx + w, b, 0xc0c0c0); kant(kx, a, kx + w, b, 1);
				skriv(kx + 5, b - 4, s, 0x808080);
				kn = gra_yta(kx, a, kx + w, b);
				tips(kn, s, hint, TRIG[i].typ == TRIG_VISNING ? 0 : oversatt(trig_varfor(TRIG[i].typ)));
			}
			else { kn = knapp(kx, w, s, PK_FRAMKALLA, TRIG[i].typ, 0); tips(kn, s, hint, 0); }
		}
		kx += w + 3;
		if (TRIG[i].typ == INC_FIRE)
		{
			/* brandvåningen: slumpad eller vald (select i trigHtml), ett klick tar nästa */
			char v[64];
			short wv;
			if (L->brandval >= 0) snprintf(v, sizeof(v), "%s \341 %s", vaning_et(L->brandval), oversatt(vaningsdata[L->brandval].kort)); else snprintf(v, sizeof(v), "%s", oversatt("slumpad"));
			wv = bredd(v, (int)strlen(v)) + 8;
			if (kx + wv > PANEL_B - KANT - 4) { y += 16; kx = KANT + 4; }
			tips(knapp(kx, wv, v, PK_BRANDVAL, 0, L->brandval >= 0), oversatt("Brandv\214ning"), oversatt("V\214ningen som b\232rjar brinna"), 0);
			kx += wv + 3;
		}
	}
	y += 17;
	/* Murphys lag under sitt plastlock: första klicket fäller upp det, ett andra inom tre sekunder utlöser (chaosBtn) */
	{
		const char *s, *mn = oversatt("Murphys lag");
		const char *hint = "Allt som kan g\214 fel g\214r fel \320 det ena efter det andra: storm, blixt, str\232mavbrott, hissfel, linbrott, brand, kupp \311 G\214r bara att trycka en g\214ng per dygn";
		short w;
		int av = 0;
		if (chaosOn()) { s = oversatt("Murphys lag p\214g\214r\311"); av = 1; }
		else if (!chaosReady()) { s = oversatt("Murphys lag \341 anv\212nd i dag"); av = 1; }
		else if (L->kaosArmad) s = oversatt("TRYCK F\205R KAOS!");
		else s = oversatt("Murphys lag");
		w = bredd(s, (int)strlen(s)) + 14;
		if (av)
		{
			ruta(KANT + 4, y + 2, KANT + 4 + w, y + 15, 0xc0c0c0); kant(KANT + 4, y + 2, KANT + 4 + w, y + 15, 1);
			skriv(KANT + 11, y + 11, s, 0x808080);
			tips(gra_yta(KANT + 4, y + 2, KANT + 4 + w, y + 15), mn, oversatt(chaosOn() ? "Kedjan p\214g\214r \320 huset f\214r klara sig s\214 gott det g\214r" : "Redan anv\212nd i dag \320 locket plomberas om kl 06"), 0);
		}
		else
		{
			Knapp *k = knapp(KANT + 4, w, s, PK_KAOS, 0, L->kaosArmad);
			Text t = L->kaosArmad ? Tx("Locket \212r uppf\212llt \320 tryck igen f\232r att utl\232sa! ({0})", oversatt(hint)) : Tx("F\212ll upp locket \320 och tryck en g\214ng till inom tre sekunder. {0}", oversatt(hint));
			if (L->kaosArmad) { ruta(KANT + 5, y + 3, KANT + 3 + w, y + 14, 0xff5d52); skriv(KANT + 11, y + 11, s, 0xffffff); }
			tips(k, mn, T_str(&t), 0);
		}
		y += 17;
	}
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("F\232lj en hiss eller v\214ning f\232r att framkalla n\214got just d\212r."), 0x606060);
	y += 2;
	block_slut(y0);
}
/* styrlogiken, slumpen och driftchefen */
static void installningar(void)
{
	static const char *const NIVA[4] = { "Av", "Lugnt", "Normalt", "Kaos" };
	short y0 = y;
	int i;
	titel(oversatt("Styrlogik"), 0x000080);
	{
		static const char *const STRAT[6] = { "SMART", "RUSNING", "ENERGISN\201L", "N\200RMAST", "KAOS", "KNAPPAR" };
		int k;
		for (k = 0; k < 6; k++)
		{
			short bx = KANT + 4 + (k % 3) * 70;
			if (k == 3) y += 16;
			knapp(bx, 67, oversatt_bild(STRAT[k]), PK_STYRLOGIK, k, S.strategy == k);
		}
	}
	y += 17;
	{
		/* hur den valda styrlogiken tänker (STRAT_HINT): namnet fett och resten för sig, som i JS */
		static const char *const NAMN[6] = { "Smart:", "Rusning:", "Energisn\214l:", "N\212rmast:", "Kaos:", "Knappar:" };
		static const char *const TEXT[6] = {
			"varje person f\214r den hiss som snabbast kan h\212mta hen", "som Smart, men k\212nner av trafikm\232nstret. P\214 morgonen (UPP) k\232r lediga hissar direkt tillbaka till entr\216n och v\212ntar en stund i d\232rren s\214 att fler hinner med. Vid hemg\214ng (NED) v\212ntar de h\232gst upp i sin zon.",
			"som Smart, men r\212knar ocks\214 str\232m. Varje h\212mtning kostar kWh efter lasten mot motvikten \320 en tom hiss som k\232r ner drar str\232m, en tom hiss som k\232r upp \214termatar. V\212ljer helst hissar som redan \212r p\214 v\212g, parkerar aldrig och l\214ter lediga hissar sova \212ven p\214 dagen. Lite l\212ngre v\212ntan, mindre el.",
			"varje person f\214r den hiss som \212r n\212rmast just nu \320 oavsett riktning, m\214l eller last.", "varje person f\214r en slumpad hiss. Hur illa kan det g\214?",
			"vanliga hissknappar som i ett \212ldre hus. Styrsystemet ser bara ^/v i hallen och v\214ningsknapparna i korgen \320 inte vart folk ska. Alla kliver p\214 f\232rsta hissen \214t r\212tt h\214ll." };
		char rad[900];
		int s2 = S.strategy >= 0 && S.strategy < 6 ? S.strategy : 0;
		if (s2 == 0) snprintf(rad, sizeof(rad), "%s %s %s %s", oversatt(NAMN[0]), oversatt(TEXT[0]), oversatt("och"),
			oversatt("k\232ra till m\214let (resv\212g, stopp, last \320 rabatt om hissen redan ska dit). Omf\232rdelar och parkerar lediga hissar smart."));
		else snprintf(rad, sizeof(rad), "%s %s", oversatt(NAMN[s2]), oversatt(TEXT[s2]));
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x404040);
		y += 2;
	}
	skriv(KANT + 4, y + RAD, oversatt("Slumpen"), 0x000000);
	y += RAD + 1;
	for (i = 0; i < 4; i++) tips(knapp(KANT + 4 + i * 54, 51, oversatt(NIVA[i]), PK_SLUMPEN, i, S.incLevel == i), oversatt(NIVA[i]), oversatt("Hur ofta incidenter och hissfel kommer av sig sj\212lva"), 0);
	y += 17;
	skriv(KANT + 4, y + RAD, oversatt("Driftchefen"), 0x000000);
	y += RAD + 1;
	tips(knapp(KANT + 4, 100, oversatt("Sk\232ter huset"), PK_CHEF, 1, S.chiefOn), oversatt("Sk\232ter huset"), oversatt("Driftchefen tar alla beslut och ber\212ttar varf\232r"), 0);
	tips(knapp(KANT + 108, 110, oversatt("Rast \320 jag best\212mmer"), PK_CHEF, 0, !S.chiefOn), oversatt("Rast \320 jag best\212mmer"), oversatt("Incidentkorten fr\214gar dig"), 0);
	y += 17;
	block_slut(y0);
}

/* ---------- vyerna (VIEWS i panels.js): Register, Logg, Inställningar och Resultat ----------
 * En öppen vy tar platsen där Framkalla, styrlogiken och driftradion annars står. Länkarna till vyerna ligger i
 * huvudblocket överst (i JS längst ner – men där täcker Control Strip panelen på en skärm som är 600 hög). */
enum { VY_INGEN, VY_REGISTER, VY_LOGG, VY_INST, VY_RESULTAT };
static int vy, rfilter, lfilter;
void panel_vy(int v) { vy = vy == v ? VY_INGEN : v; }
int panel_stang_vy(void) { int v = vy != VY_INGEN; vy = VY_INGEN; return v; }
void panel_filter(int f) { if (vy == VY_REGISTER) rfilter = f; else lfilter = f; }

static void filterrad(const char *const *namn, int n, int valt)
{
	int i;
	knapprad_borja();
	for (i = 0; i < n; i++)
	{
		const char *s = oversatt(namn[i]);
		short w = bredd(s, (int)strlen(s)) + 8;
		if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
		knapp(kx, w, s, PK_FILTER, i, valt == i);
		kx += w + 2;
	}
	knapprad_slut();
	y += 2;
}
/* en klickbar yta (raden i registret eller loggen): följ personen */
static void personyta(short y0, short y1, long pid)
{
	Knapp *k;
	if (pid < 0 || nknappar >= PANEL_KNAPPAR) return;
	k = &knappar[nknappar++];
	SetRect(&k->r, KANT, y0, PANEL_B - KANT, y1); k->handling = PK_PERSON; k->arg = (int)pid; k->g = 0; k->nyckel[0] = 0;
}
/* gemener i Mac Roman (även Å, Ä och Ö) */
static void gemener(char *s)
{
	for (; *s; s++)
	{
		unsigned char c = (unsigned char)*s;
		if (c >= 'A' && c <= 'Z') *s = (char)(c + 32);
		else if (c == 0x81) *s = (char)0x8C; else if (c == 0x80) *s = (char)0x8A; else if (c == 0x85) *s = (char)0x9A;
	}
}
static int ordning(int st)
{
	switch (st)
	{
	case P_WAIT: return 0; case P_TOQUEUE: return 1; case P_BOARDING: return 2; case P_RIDE: case P_ROPE: return 3;
	case P_STAIRS: case P_INSTAIRS: case P_PLATFORM: return 4; case P_EXITING: return 5; case P_OFFICE: return 6;
	case P_INCAR: return 7; case P_AWAY: case P_ASSEMBLY: return 8;
	}
	return 9;
}
static int jamfor_folk(const void *a, const void *b)
{
	const Person *p = *(Person *const *)a, *q = *(Person *const *)b;
	int d = ordning(p->state) - ordning(q->state);
	if (d) return d;
	if (p->state == P_WAIT && p->waitStart != q->waitStart) return p->waitStart < q->waitStart ? -1 : 1;
	return p->id < q->id ? -1 : p->id > q->id;
}
static int iRegistret(Person *p)
{
	switch (rfilter)
	{
	case 1: return p->state == P_WAIT || p->state == P_TOQUEUE;
	case 2: return p->state == P_RIDE || p->state == P_BOARDING;
	case 3: return p->state == P_OFFICE || p->state == P_EXITING;
	case 4: return p->crewId >= 0 || p->role == ROLL_ARBETSLEDARE;
	}
	return 1;
}
static void registret(const PanelLage *L)
{
	static const char *const F[5] = { "Alla", "V\212ntar", "\201ker", "Inne", "Personalen" };
	static Person *lista[600];
	int n = 0, i;
	filterrad(F, 5, rfilter);
	for (i = 0; i < S.npeople && n < 600; i++) if (iRegistret(S.people[i])) lista[n++] = S.people[i];
	qsort(lista, (size_t)n, sizeof(lista[0]), jamfor_folk);
	for (i = 0; i < n && y < ph - RAD - 2; i++)
	{
		Person *p = lista[i];
		const char *et;
		unsigned long c = person_lage(p, &et);
		char var[64], namn[48], t[16];
		Text tv;
		const char *gal = p->car ? p->car->name : "";
		short y0 = y;
		t[0] = 0;
		if (p->state == P_OFFICE && p->crewId >= 0 && et) { strncpy(var, oversatt_bild(et), 40); var[40] = 0; gemener(var); strcat(var, " "); strcat(var, vaning_et(p->floor)); }
		else if (p->state == P_OFFICE) snprintf(var, sizeof(var), "%s %s", oversatt(p->sleeping ? "sover" : "inne"), vaning_et(p->floor));
		else if (p->state == P_AWAY) snprintf(var, sizeof(var), "%s", oversatt("borta"));
		else if (p->state == P_ASSEMBLY) snprintf(var, sizeof(var), "%s", oversatt("ute (brand)"));
		else if (p->state == P_INCAR) snprintf(var, sizeof(var), "%s", (tv = Tx("bil {0}", vaning_et(p->floor)), T_str(&tv)));
		else if (p->state == P_RIDE || p->state == P_BOARDING) snprintf(var, sizeof(var), "%s >%s", gal, vaning_et(p->dest));
		else if (p->state == P_WAIT)
		{
			char byte[12];
			byte[0] = 0;
			if (p->goal != p->dest) snprintf(byte, sizeof(byte), "/%s", vaning_et(p->goal));
			snprintf(var, sizeof(var), "%s>%s%s %s", vaning_et(p->floor), vaning_et(p->dest), byte, p->assigned != SAKNAS ? S.elevators[p->assigned].name : "?");
			snprintf(t, sizeof(t), "%lds", (long)jsround(S.t - p->waitStart));
		}
		else if (p->state == P_STAIRS || p->state == P_INSTAIRS) snprintf(var, sizeof(var), "%s", (tv = Tx("trappa->{0}", vaning_et(p->dest)), T_str(&tv)));
		else snprintf(var, sizeof(var), "%s>%s", vaning_et(p->floor), vaning_et(p->dest));
		snprintf(namn, sizeof(namn), "%s%s", p->cast >= 0 ? "* " : "", p->name);
		if (p->id == L->person) ruta(KANT + 1, y + 1, PANEL_B - KANT - 1, y + RAD + 1, 0xffffff);
		ruta(KANT + 4, y + 3, KANT + 10, y + 9, c);
		klipp_panel(KANT + 13, y, 84, RAD + 1);
		skriv(KANT + 13, y + RAD - 2, namn, 0x000000);
		klipp_panel(KANT + 100, y, PANEL_B - KANT - 28 - (KANT + 100), RAD + 1);
		skriv(KANT + 100, y + RAD - 2, var, 0x404040);
		klipp_panel_av();
		if (t[0]) skriv(PANEL_B - KANT - 4 - bredd(t, (int)strlen(t)), y + RAD - 2, t, 0x7a2033);
		y += RAD;
		personyta(y0, y, p->id);
	}
	if (!n) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, "\320", 0x404040);
}
static void loggvyn(const PanelLage *L)
{
	static const char *const F[5] = { "Allt", "Hissar", "Personer", "Knappar", "F\232ljd" };
	int i, n = 0;
	filterrad(F, 5, lfilter);
	for (i = 0; i < LOGG_MAX && n < 80 && y < ph - RAD - 2; i++)
	{
		const Logg *g = logg_rad(i);
		char s[700];
		short y0 = y;
		int ok;
		if (!g) break;
		ok = lfilter == 0 || (lfilter == 1 ? g->sort != LOGG_PERSON && g->sort != LOGG_BUTTON : lfilter == 2 ? g->sort == LOGG_PERSON
			: lfilter == 3 ? g->sort == LOGG_BUTTON : g->pid >= 0 && g->pid == L->person);
		if (!ok) continue;
		if (g->vem[0])
		{
			const char *w = g->skal.mall ? T_str(&g->skal) : "";
			if (w[0]) snprintf(s, sizeof(s), "%s %s: %s \320 %s", klocka(g->h), g->vem, T_str(&g->text), w);
			else snprintf(s, sizeof(s), "%s %s: %s", klocka(g->h), g->vem, T_str(&g->text));
		}
		else snprintf(s, sizeof(s), "%s %s", klocka(g->h), T_str(&g->text));
		if (g->pid >= 0 && g->pid == L->person) ruta(KANT + 1, y + 1, PANEL_B - KANT - 1, y + RAD + 1, 0xffffff);
		/* hissens färg som en prick före raden (ld i panels.js) */
		if (g->hiss >= 0 && g->hiss < HISSAR) ruta(KANT + 4, y + 4, KANT + 10, y + 10, hissdata[g->hiss].farg);
		stycke(KANT + 13, PANEL_B - 2 * KANT - 17, s, g->sort == LOGG_ALERT ? 0x7a2033 : g->sort == LOGG_CHIEF ? 0x2a3f7a
			: g->sort == LOGG_PERSON ? 0x404040 : g->sort == LOGG_BUTTON ? 0x6b4a2b : 0x000000);
		personyta(y0, y, g->pid);
		n++;
	}
	if (!n) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, "\320", 0x404040);
}
static void etikettrad(const char *s)
{
	TextFace(bold);
	skriv(KANT + 4, y + RAD, oversatt(s), 0x000000);
	TextFace(normal);
	y += RAD + 1;
}
static void instknapp(const char *s, int nyckel, int v, int pa)
{
	const char *t = oversatt(s);
	short w = bredd(t, (int)strlen(t)) + 10;
	if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
	knapp(kx, w, t, PK_INST, nyckel * 10 + v, pa);
	kx += w + 3;
}
static void installningsvyn(const PanelLage *L)
{
	etikettrad("Felknappar");
	knapprad_borja();
	instknapp("Av", 0, 0, S.mistakes == 0); instknapp("Lite", 0, 1, S.mistakes == 1); instknapp("Mycket", 0, 2, S.mistakes == 2);
	knapprad_slut();
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("Hur ofta folk trycker p\214 fel knapp (och barn p\214 alla) \320 syns med styrlogiken Knappar."), 0x606060);
	etikettrad("Underh\214ll");
	knapprad_borja();
	instknapp("Nattservice", 1, 1, S.maint == 1); instknapp("Bara vid fel", 1, 0, S.maint != 1);
	knapprad_slut();
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("Nattservice h\214ller nere slitaget \320 utan den slits hissarna dag f\232r dag och g\214r oftare s\232nder."), 0x606060);
	etikettrad("Language / Spr\214k");
	knapprad_borja();
	instknapp("English", 2, 1, sprak_en); instknapp("Svenska", 2, 0, !sprak_en);
	knapprad_slut();
	etikettrad("Visa");
	knapprad_borja();
	{
		const char *lj = oversatt("Ljud"), *mu = oversatt("Musik ");
		short wl = bredd(lj, (int)strlen(lj)) + 10, wm = bredd(mu, (int)strlen(mu)) + 10;
		knapp(kx, wl, lj, PK_LJUD, 0, L->ljud); kx += wl + 3;
		knapp(kx, wm, mu, PK_MUSIK, 0, L->musik); kx += wm + 3;
	}
	knapprad_slut();
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("N\212r ljudet \212r p\214: husmusiken f\232ljer dygnet (ragtime i rusningen, vals p\214 f\232rmiddagen, jazz till lunch, lounge p\214 kv\212llen, speldosa p\214 natten) med korta inslag n\212r n\214got h\212nder. F\232ljer du en hiss h\232rs i st\212llet kassetten i korgen."), 0x606060);
}
/* dagens siffror (STATS i summary.js): grupp, etikett, vikt och format (0 = heltal, 1 = s, 2 = s med en decimal, 3 = kWh) */
typedef struct { int g; const char *namn; int w, fmt; } Stat;
static double statv(int i, const Siffror *st)
{
	switch (i)
	{
	case 0: return st->served; case 1: return st->waitN ? st->waitSum / st->waitN : 0; case 2: return st->waitMax;
	case 3: return st->rideN ? st->rideSum / st->rideN : 0; case 4: return st->angry; case 5: return st->overloads; case 6: return st->stairs;
	case 7: return st->stairsChoice; case 8: return st->crowdSkips; case 9: return st->transfers; case 10: return st->upperDeck;
	case 11: return st->escalator; case 12: return st->trainIn; case 13: return st->trainOut; case 14: return st->wrongPress;
	case 15: return st->kidPresses; case 16: return st->ghostStops; case 17: return st->nuisance;
	case 18: return st->energy; case 19: return st->energyRun; case 20: return st->regen; case 21: return st->downSec; case 22: return st->faults;
	case 23: return st->cables; case 24: return st->repairs; case 25: return st->serviced; case 26: return st->extraTechs; case 27: return st->heatStops;
	case 28: return st->stormFaults; case 29: return st->relevels; case 30: return st->learnedParks;
	case 31: return st->incidents; case 32: return st->smoked; case 33: return st->evacuated; case 34: return st->trappedSec; case 35: return st->medical;
	case 36: return st->moveLoads; case 37: return st->stumbles; case 38: return st->doorFights;
	case 39: return st->gripes; case 40: return st->cups; case 41: return st->chats; case 42: return st->holds; case 43: return st->closePresses;
	case 44: return st->carsIn; case 45: return st->deliveries; case 46: return st->vips; case 47: return st->trains;
	}
	return 0;
}
#define NSTAT 48
static const Stat STATS[NSTAT] = {
	{ 0, "Resor klara", 3, 0 }, { 0, "Snittv\212ntan", 3, 2 }, { 0, "L\212ngsta v\212ntan", 3, 1 }, { 0, "Snitt \214ktid", 1, 2 },
	{ 0, "Arga resen\212rer", 2, 0 }, { 0, "\205verlaster", 1, 0 }, { 0, "Trapp-resor", 1, 0 }, { 0, "\311varav frivilliga ", 1, 0 },
	{ 0, "Avstod \320 f\232r tr\214ngt", 1, 0 }, { 0, "Hissbyten", 1, 0 }, { 0, "\205vre d\212cket", 1, 0 }, { 0, "Rulltrappan", 1, 0 },
	{ 0, "Av t\214get ", 1, 0 }, { 0, "P\214 t\214get ", 1, 0 }, { 0, "Felknappar", 1, 0 }, { 0, "Barn p\214 alla knappar", 1, 0 },
	{ 0, "Sp\232kstopp ", 1, 0 }, { 0, "Bus rensat", 1, 0 },
	{ 1, "Energi ", 3, 3 }, { 1, "\311varav k\232rning", 1, 3 }, { 1, "\201termatat ", 1, 3 }, { 1, "Stillest\214nd", 3, 1 }, { 1, "Hissfel", 2, 0 },
	{ 1, "Linbrott", 2, 0 }, { 1, "Lagade", 1, 0 }, { 1, "Servade p\214 natten", 1, 0 }, { 1, "Extra tekniker", 1, 0 },
	{ 1, "\205verhettade motorer ", 2, 0 }, { 1, "Vajerlarm i storm ", 1, 0 }, { 1, "Niv\214justeringar", 1, 0 }, { 1, "Inl\212rda parkeringar ", 1, 0 },
	{ 2, "Incidenter", 2, 0 }, { 2, "R\232kexponerade", 2, 0 }, { 2, "Utrymda", 2, 0 }, { 2, "Inst\212ngda", 2, 1 }, { 2, "Ambulans", 1, 0 },
	{ 2, "Flyttlass ", 1, 0 }, { 2, "Snubblade ", 1, 0 }, { 2, "D\232rren tog emot ", 1, 0 },
	{ 3, "* Gunnar gn\212llde", 1, 0 }, { 3, "* Kurts kaffekoppar ", 1, 0 }, { 3, "* Majken pratade ", 1, 0 }, { 3, "H\232ll upp d\232rren", 1, 0 },
	{ 3, "Tryckte p\214 ST\200NG", 1, 0 },
	{ 4, "Bilar in i garaget", 1, 0 }, { 4, "Paketleveranser", 1, 0 }, { 4, "VIP-bes\232k ", 1, 0 }, { 4, "T\214g vid perrongen", 1, 0 },
};
static const char *const GRUPPER[5] = { "Trafiken", "Driften", "Incidenter", "* Folket", "Huset" };
static void statrad(const char *namn, const char *v)
{
	skriv(KANT + 8, y + RAD - 2, namn, 0x000000);
	TextFace(bold);
	skriv(PANEL_B - KANT - 6 - bredd(v, (int)strlen(v)), y + RAD - 2, v, 0x000000);
	TextFace(normal);
	y += RAD;
}
static const char *betyg(double avg, const char **msg);
static const char *sakerhet(const Siffror *st);
/* gårdagen (saveDay i summary.js): de två senaste dygnens ögonblicksbilder, för sammanfattningen och jämförelsen */
typedef struct { double h; Text text, skal; char vem[16]; } GarBeslut;
typedef struct
{
	long day; Siffror st; int nh; Handelse h[HANDELSE_MAX]; int strategy; long temp; const char *worst; long wpct;
	int nb, mine; GarBeslut b[BESLUT_MAX];
} Dygn;
static struct { int finns, visas, beslut, alla; Dygn d[2]; } gar;   /* d[0] = gårdagen, d[1] = dagen innan */
static const Dygn *gar_innan(void) { return gar.finns > 1 && gar.d[1].day == gar.d[0].day - 1 ? &gar.d[1] : 0; }
static void resultatvyn(void)
{
	const Siffror *st = &S.stats;
	char v[32];
	int g, i, vantar = 0;
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) vantar++;
	sprintf(v, "%d", vantar);
	statrad(oversatt("V\212ntar nu"), v);
	for (g = 0; g < 5 && y < ph - 40; g++)
	{
		int forsta = 1;
		for (i = 0; i < NSTAT && y < ph - 40; i++)
		{
			double x = statv(i, st);
			if (STATS[i].g != g || (STATS[i].w < 3 && x <= 0.04)) continue;
			if (forsta) { TextFace(italic); skriv(KANT + 4, y + RAD, oversatt(GRUPPER[g]), 0x2a3f7a); TextFace(normal); y += RAD + 1; forsta = 0; }
			if (STATS[i].fmt == 0) sprintf(v, "%ld", (long)jsround(x));
			else if (STATS[i].fmt == 1) sprintf(v, "%ld s", (long)jsround(x));
			else if (STATS[i].fmt == 2) sprintf(v, "%s s", taltext1(x));
			else sprintf(v, "%s kWh", taltext1(x));
			statrad(oversatt(STATS[i].namn), v);
		}
	}
	/* värmekartan över det styrningen har lärt sig (learnMap): köer per våning och timme 07–19 */
	if (y < ph - 50)
	{
		y += 2;
		if (!S.hasLearnMem) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("Styrningen l\212r sig var det brukar bli k\232 \320 kartan fylls i fr\214n dag 2."), 0x606060);
		else
		{
			double max = 1;
			int f, hh, nu = (int)floor(hour() - 6), cellh;
			skriv(KANT + 4, y + RAD, oversatt("Inl\212rd trafik (k\232 per v\214ning och timme, 07\32019)"), 0x000000);
			y += RAD + 2;
			cellh = (ph - 40 - y) / V_FLOORS;
			if (cellh > 9) cellh = 9;
			if (cellh >= 2)
			{
				int steg = cellh >= 9 ? 1 : (9 + cellh - 1) / cellh;   /* (våningens namn bara där det får plats) */
				for (hh = 7; hh <= 19; hh++) for (f = 0; f < V_FLOORS; f++) if (S.learnMem[hh - 6][f] > max) max = S.learnMem[hh - 6][f];
				TextSize(9);
				for (f = V_FLOORS - 1; f >= 0; f--)
				{
					if (f % steg == 0) skriv(KANT + 4, y + cellh, vaning_et(f), 0x404040);
					for (hh = 7; hh <= 19; hh++)
					{
						double k = 0.06 + S.learnMem[hh - 6][f] / max * 0.94;
						short x0 = KANT + 22 + (hh - 7) * 15;
						ruta(x0, y, x0 + 14, y + cellh, blanda(0xffffff, 0x000080, k));
						if (nu == hh - 6) ruta(x0, y, x0 + 1, y + cellh, 0xc81e3a);
					}
					y += cellh;
				}
				y += 2;
			}
		}
	}
	{
		double avg = st->waitN ? st->waitSum / st->waitN : 0;
		const char *msg, *b = st->waitN ? betyg(avg, &msg) : "\320";
		char rad[120], stj[8];
		int k, n = !st->waitN ? 0 : avg < 10 ? 5 : avg < 17 ? 4 : avg < 26 ? 3 : avg < 40 ? 2 : 1;
		for (k = 0; k < 5; k++) stj[k] = (char)(k < n ? 0xA5 : 0xE1);
		stj[5] = 0;
		{
			Text sak = Tx("\341 S\212kerhet: {0}", sakerhet(st));
			snprintf(rad, sizeof(rad), "Service: %s %s %s", b, st->waitN ? stj : "", T_str(&sak));
		}
		TextFace(bold);
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x000000);
		TextFace(normal);
	}
	if (gar.finns && y < ph - 20)
	{
		Text t = Tx("Dag {0} i sammanfattning", taltext(gar.d[0].day));
		const char *s = T_str(&t);
		knapp(KANT + 4, bredd(s, (int)strlen(s)) + 10, s, PK_GARDAGEN_VISA, 0, 0);
		y += 17;
	}
}
static void vyn(const PanelLage *L)
{
	static const char *const RUBRIK[5] = { "", "Register", "Logg", "Inst\212llningar", "Resultat" };
	short y0 = y;
	titel(oversatt(RUBRIK[vy]), 0x000080);
	rubrikknapp(0, "x", PK_SLUTA, 1, 0);
	if (vy == VY_REGISTER) registret(L);
	else if (vy == VY_LOGG) loggvyn(L);
	else if (vy == VY_INST) installningsvyn(L);
	else resultatvyn();
	block_slut(y0);
}
/* länkarna till vyerna (links i panels.js) */
static void lankar(void)
{
	static const char *const NAMN[4] = { "Register", "Logg", "Inst\212llningar", "Resultat" };
	const char *s[4];
	short w[4], sum = 0, x = KANT + 2, luft;
	int i;
	for (i = 0; i < 4; i++) { s[i] = oversatt(NAMN[i]); w[i] = bredd(s[i], (int)strlen(s[i])); sum += w[i]; }
	luft = (short)((PANEL_B - 2 * KANT - 4 - sum - 3 * 2) / 4);
	if (luft > 14) luft = 14;
	for (i = 0; i < 4; i++) { knapp(x, w[i] + luft, s[i], PK_VY, i + 1, vy == i + 1); x += w[i] + luft + 2; }
	if (visning_fokus() & VF_LANKAR)
	{
		/* (rundvisningens sista stopp lyfter fram länkarna) */
		farg(0xffe14d);
		{ Rect r; SetRect(&r, KANT, y, x, y + 17); PenSize(2, 2); FrameRect(&r); PenSize(1, 1); }
	}
}

/* ---------- det man följer (carHtml och personHtml i hud.js) ---------- */
/* kostnaden per hiss för personen (costLine i dispatch.js): "A 12s \341 B FULL \341 C 30s √" */
static const char *kostrad(Person *p, int vald)
{
	static char s[200];
	int k, n = 0;
	s[0] = 0;
	for (k = 0; k < HISSAR && n < (int)sizeof(s) - 24; k++)
	{
		Hiss *e = &S.elevators[k];
		if (k) n += sprintf(s + n, " \341 ");
		if (!operational(e)) n += sprintf(s + n, "%s \320", e->name);
		else
		{
			double c = personCostPublic(e, p);
			if (c > 99) n += sprintf(s + n, "%s FULL", e->name); else n += sprintf(s + n, "%s %lds", e->name, jsround(c));
			if (k == vald) n += sprintf(s + n, " \303");
		}
	}
	return s;
}
const char *hissFelText(Hiss *e);   /* drift.c: felets text, också panoramahissens hydraulventil */
enum { HK_DRIFT, HK_SERVICE, HK_NODSANK, HK_FEL, HK_VARME, HK_LINA, HK_PANO };   /* PK_HISS: arg = hiss * 10 + HK_* */
/* text på en färgad yta: mörk på ljust, vit på mörkt (PAL.on i pixpal.js) */
static unsigned long ljus_text(unsigned long c)
{
	double l = 0.3 * ((c >> 16) & 255) + 0.59 * ((c >> 8) & 255) + 0.11 * (c & 255);
	return l > 140 ? 0x1a1a1a : 0xffffff;
}
static const char *pilt(int d) { return d > 0 ? "^" : "v"; }
static void textrad(const Text *t, unsigned long c) { stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(t), c); }
/* hissteknikern som har jobbet i hissen e, annars den första i huset (techOf/tech i service.js) */
static Person *teknikern(Hiss *e, int *min)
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
/* hissens läge (stateLabel) */
static const char *hisslage(Hiss *e, char *buf)
{
	if (e->mode == M_SNAPPED) return e->snap.ph == SN_FALL ? "FALLER! " : "LINBROTT ";
	if (e->mode == M_BROKEN && e->hasFault && e->fault.cable) return "LINBYTE ";
	if (e->mode == M_BROKEN) return "TRASIG ";
	if (e->mode == M_SERVICE) return "SERVICE";
	if (e->hold) return "TILL SERVICE";
	if (e->hot) return "\205VERHETTAD ";
	if (e->windLock) return "ST\200NGD \320 STORM ";
	if (e->indep) return "OBEROENDE DRIFT ";
	if (e->medicHold) return "V\200NTAR \320 AMBULANS ";
	if (e->zoneLock) return "SP\200RRAD ";
	if (e->sleep) return "NATTL\200GE ";
	if (e->mode == M_RECALL) return "BRAND\201TERKALLAD";
	if (e->mode == M_LOCKED) return "AVST\200NGD";
	if (e->mode == M_RESCUE) return "N\205DS\200NKS";
	if (e->mode == M_LIFT) return "FLYTTLASS ";
	if (e->liftWant) return "-> FLYTTLASS";
	if (e->mode == M_DEAD) return "UTRYMD";
	if (!S.power) return "STR\205ML\205S";
	if (e->off && e->state != H_MOVING && !e->npass) return "UR DRIFT";
	if (e->state == H_DOORS) return e->doorPhase == D_OPENING ? "\205PPNAR" : e->doorPhase == D_CLOSING ? "ST\200NGER" : "LASTAR";
	if (e->state == H_MOVING)
	{
		Text t = e->targetKind == T_PARK ? Tx("PARKERAR {0}", pilt(e->dir)) : Tx("\201KER {0}", pilt(e->dir));
		strcpy(buf, T_str(&t));
		return buf;
	}
	return "VILAR";
}
/* rutten (plannedRoute i sim.js): bilens anrop och hämtningarna, i färdriktningen först */
static int planeradRutt(Hiss *e, int *ut)
{
	struct { int f, k; } it[96];
	int n = 0, i, j, d = e->dir, m = 0, used[96];
	if (e->mode == M_RECALL) { ut[0] = e->home; return 1; }
	if (e->mode == M_RESCUE) { ut[0] = e->rescueTarget; return 1; }
	if (e->mode == M_LIFT) { ut[0] = e->target != SAKNAS ? e->target : e->terraceF; return 1; }
	for (i = 0; i < e->ncarCalls && n < 96; i++) { it[n].f = e->carCalls[i]; it[n].k = 0; n++; }
	for (i = 0; i < e->npick && n < 96; i++) { it[n].f = e->pick[i].f; it[n].k = e->pick[i].d; n++; }
	if (!n) { if (e->parkTarget != SAKNAS) { ut[0] = e->parkTarget; return 1; } return 0; }
	if (!d)
	{
		int b = 0;
		for (i = 1; i < n; i++) if (fabs(it[i].f - e->pos) < fabs(it[b].f - e->pos)) b = i;
		d = it[b].f > e->pos + 1e-9 ? 1 : it[b].f < e->pos - 1e-9 ? -1 : it[b].k == 0 ? 1 : it[b].k;
	}
	/* först det som ligger åt hållet d (anrop eller hämtning åt d), närmast först; sedan resten, längst bort först */
	for (i = 0; i < n; i++) used[i] = (it[i].f - e->pos) * d > -0.01 && (it[i].k == 0 || it[i].k == d);
	for (j = 0; j < 2; j++)
	{
		int vald[96], nv = 0, a, b;
		for (i = 0; i < n; i++) if (used[i] == !j) vald[nv++] = i;
		for (a = 1; a < nv; a++) for (b = a; b > 0; b--)
		{
			int x = vald[b - 1], y2 = vald[b];
			int fore = j == 0 ? (it[x].f - it[y2].f) * d > 0 : (it[y2].f - it[x].f) * d > 0;
			if (!fore) break;
			vald[b - 1] = y2; vald[b] = x;
		}
		for (a = 0; a < nv; a++) if (!m || ut[m - 1] != it[vald[a]].f) ut[m++] = it[vald[a]].f;
	}
	return m;
}
/* de som väntar på våningen f åt hållet d och har fått hissen e (pickersAt) */
static int vantandeVid(Hiss *e, int f, int d, Person **ut, int max)
{
	int i, n = 0;
	for (i = 0; i < S.npeople && n < max; i++)
	{
		Person *p = S.people[i];
		if (p->assigned == e->id && (p->state == P_WAIT || p->state == P_TOQUEUE) && posOf(e, p->floor) == f && p->dir == d) ut[n++] = p;
	}
	return n;
}
static const char *folklista(Person **l, int n, char *buf)
{
	if (n > 2) { Text t = Tx("{0} st", taltext(n)); strcpy(buf, T_str(&t)); return buf; }
	strcpy(buf, n ? l[0]->name : "");
	if (n == 2) { strcat(buf, " & "); strcat(buf, l[1]->name); }
	return buf;
}
/* varför hissen stannar på f (reasonAt) */
static const char *orsak(Hiss *e, int f, int d, char *buf)
{
	Person *l[64];
	char a[64], b[64], c[160];
	int n = 0, i, nu, nb;
	buf[0] = 0;
	for (i = 0; i < e->npass && n < 64; i++) if (posOf(e, e->passengers[i]->dest) == f) l[n++] = e->passengers[i];
	if (n) { Text t = Tx("{0} ska av", folklista(l, n, a)); strcpy(buf, T_str(&t)); }
	nu = vantandeVid(e, f, d, l, 64);
	if (nu) { Text t = Tx("h\212mtar {0} {1}", folklista(l, nu, b), pilt(d)); strcpy(c, T_str(&t)); }
	else if ((nb = vantandeVid(e, f, -d, l, 64)) != 0) { Text t = Tx("v\212nder & h\212mtar {0} {1}", folklista(l, nb, b), pilt(-d)); strcpy(c, T_str(&t)); }
	else c[0] = 0;
	if (c[0]) { if (buf[0]) strcat(buf, " + "); strcat(buf, c); }
	if (!buf[0]) strcpy(buf, "\320");
	return buf;
}
/* linbrottet och linbytet (cableStatus): beskriv.c */
static Text linstatus(Hiss *e) { return hiss_linstatus(e); }
/* teknikerns tidplan för hissen (serviceStatus): beställd service, nattservice eller hissfel; 0 = ingen på gång.
 * Bara en uppskattning: simuleringen slumpar arbetstiden först när arbetet börjar. (Linbrottet står redan i varför-raden.) */
static double resgissning(int a, int b) { return a == b ? 4 : 12 + abs(b - a) * 2.5; }
static const char *sek(double s) { static char b[4][16]; static int k; char *d = b[k = (k + 1) & 3]; long n = jsround(s); sprintf(d, "%ld s", n > 1 ? n : 1); return d; }
static int servicestatus(Hiss *e, Text *ut)
{
	int min, f, broken = e->mode == M_BROKEN;
	Person *t;
	double work, arrive;
	Text who;
	if (e->mode == M_SNAPPED || (broken && e->hasFault && e->fault.cable)) return 0;
	if (!broken && !e->serviceAsap && !e->hold && e->mode != M_SERVICE) return 0;
	t = teknikern(e, &min);
	f = broken ? (e->hasFault && e->fault.pano ? e->home : e->floor) : e->home;
	work = broken ? e->fault.need : e->mode == M_SERVICE ? e->serviceNeed : 0.4 * 3600 / time_scale(hour());
	if (min && t->state == P_OFFICE && t->floor == f)
	{
		double k = t->workT / work;
		if (e->mode == M_NORMAL) *ut = Tx("{0} v\212ntar p\214 {1} tills hissen har k\232rt hem tom \341 arbetet tar ~{2}", t->name, vaning_et(f), sek(work));
		else *ut = Tx("{0} {1} ({2} %) \341 klar om {3}", t->name, broken ? "lagar" : "servar", taltext(jsround(100 * (k < 1 ? k : 1))), sek(work - t->workT));
		return 1;
	}
	if (min) { arrive = resgissning(t->floor, f); who = Tx("{0} \212r p\214 v\212g till {1}", t->name, vaning_et(f)); }
	else if (t)
	{
		char med[40];
		if (t->job >= 0 && t->job < HISSAR) sprintf(med, " med %s", S.elevators[t->job].name); else med[0] = 0;
		*ut = Tx("Teknikern {0} \212r upptagen{1} \320 {2} st\214r i k\232", t->name, med, e->name);
		return 1;
	}
	else if (DEF(S.techCallAt)) { arrive = (S.techCallAt - S.t > 0 ? S.techCallAt - S.t : 0) + resgissning(V_LOBBY, f); who = Tx("Teknikern \212r larmad"); }
	else { *ut = Tx("V\212ntar p\214 hissteknikern{0}", !S.power ? " (str\232mavbrott)" : S.fire.finns ? " (brand)" : ""); return 1; }
	*ut = Tx("{0} \341 framme om ~{1} \341 klar om ~{2}", T_in(who), sek(arrive), sek(arrive + work));
	return 1;
}
/* vad hissen gör och varför (whyText) */
static Text varfor(Hiss *e)
{
	const char *svc = e->serviceAsap ? "Best\212lld service" : "Nattservice";
	char buf[300];
	if (e->zoneLock) return Tx("N\214r ingen v\214ning utanf\232r brandzonen \320 st\214r sp\212rrad p\214 {0} tills branden \212r sl\212ckt", vaning_et(e->minF));
	if (e->mode == M_SNAPPED || (e->mode == M_BROKEN && e->hasFault && e->fault.cable)) return linstatus(e);
	if (e->mode == M_BROKEN)
	{
		int min;
		Person *t = teknikern(e, &min);
		Text who;
		if (!min) who = Tx("v\212ntar p\214 hisstekniker");
		else if (t->state == P_OFFICE && t->floor == e->floor) who = Tx("{0} lagar den ({1} %)", t->name, taltext(jsround(100 * (t->workT / e->fault.need < 1 ? t->workT / e->fault.need : 1))));
		else who = Tx("{0} \212r p\214 v\212g", t->name);
		return Tx("Trasig p\214 {0}: {1} \341 {2}", vaning_et(e->floor), e->hasFault ? hissFelText(e) : "", T_in(who));
	}
	if (e->mode == M_SERVICE) return Tx("{0} p\214 {1} \320 slitaget nollst\212lls", svc, vaning_et(e->home));
	if (e->hold) { strcpy(buf, oversatt(svc)); gemener(buf); return Tx("Ska p\214 {0} \320 tar inga nya resen\212rer och k\232r hem till {1}", e->serviceAsap ? "best\212lld service" : "nattservice", vaning_et(e->home)); }
	if (e->sleep) return Tx("Sover p\214 {0} f\232r att spara energi \320 vaknar om det bildas k\232", vaning_et((int)jsround(e->pos)));
	if (e->hot) return Tx("Motorn \212r \232verhettad ({0} \241C) \320 k\232r klart sina passagerare men tar inga nya tills den har svalnat{1}", taltext(jsround(35 + e->heat * 65)), e->fan ? " \341 extrafl\212kten g\214r" : "");
	if (e->windLock) return Tx("St\212ngd f\232r stormen \320 parkerar p\214 {0} tills det mojnar", vaning_et(e->home));
	if (e->indep && !e->npass) return Tx("Oberoende drift (flyttdag): nyckelstyrd, svarar inte p\214 anrop \320 bara flyttgubbarna \214ker");
	if (e->medicHold) return Tx("St\214r kvar p\214 {0} med ambulansens nyckel \320 v\212ntar p\214 personalen och b\214ren", vaning_et((int)jsround(e->pos)));
	if (e->mode == M_RECALL) return Tx("Brand\214terkallning: k\232r direkt till {0} utan stopp och sl\212pper ut alla", vaning_et(e->home));
	if (e->mode == M_LOCKED) return Tx("Avst\212ngd i {0} med \232ppna d\232rrar tills branden \212r sl\212ckt", vaning_et(e->home));
	if (e->mode == M_LIFT) return Tx("Lastl\212ge: k\232r flyttlasset fr\214n takterrassen ner till entr\216n \320 tar inga resen\212rer");
	if (e->liftWant) return Tx("K\232r klart sina resen\212rer och h\212mtar sedan ett flyttlass p\214 takterrassen");
	if (e->mode == M_RESCUE) return Tx("Krypk\232r p\214 reservkraft till {0} f\232r att sl\212ppa ut {1} inst\212ngda", vaning_et(e->rescueTarget), taltext(e->npass));
	if (e->mode == M_DEAD) return Tx("Utrymd \320 v\212ntar p\214 att str\232mmen ska komma tillbaka");
	if (!S.power)
	{
		if (!e->npass) return Tx("St\214r still utan str\232m");
		return Tx("St\214r still {0} \320 {1} inst\212ngda!", fabs(e->pos - jsround(e->pos)) > 0.05 ? "mellan v\214ningar" : T_in(Tx("p\214 {0}", vaning_et((int)jsround(e->pos)))), taltext(e->npass));
	}
	if (e->state == H_DOORS)
	{
		char delar[80], s[300];
		Text a, b;
		delar[0] = 0;
		if (e->lastOff) { a = Tx("{0} av", taltext(e->lastOff)); strcpy(delar, T_str(&a)); }
		if (e->lastOn) { b = Tx("{0} p\214", taltext(e->lastOn)); if (delar[0]) strcat(delar, ", "); strcat(delar, T_str(&b)); }
		a = Tx("V\214n {0}: {1}", vaning_et(e->floor), delar[0] ? delar : oversatt("ingen av/p\214 \212n"));
		strcpy(s, T_str(&a));
		if (e->dir) { b = Tx(" \341 k\232r {0} h\212rn\212st", pilt(e->dir)); strcat(s, T_str(&b)); }
		else strcat(s, oversatt(" \341 ingen riktning \320 f\232rsta passageraren best\212mmer"));
		if (isFull(e))
		{
			if (slotsFull(e)) strcat(s, oversatt(" \341 FULLT!"));
			else { b = Tx(" \341 FULL LAST ({0} %)", taltext(jsround(cabinKg(e) / e->ratedKg * 100))); strcat(s, T_str(&b)); }
		}
		return Tx("{0}", s);
	}
	if (e->state == H_MOVING && e->target != SAKNAS)
	{
		if (e->targetKind == T_HALT) return Tx("Inga m\214l {0} l\212ngre \320 bromsar vid {1}", pilt(e->dir), vaning_et(e->target));
		if (isFull(e) && pickTotal(e)) return Tx("FULL LAST {0} % \320 passerar h\212mtningar, stannar bara f\232r avstigning ({1})", taltext(jsround(loadKg(e) / e->ratedKg * 100)), vaning_et(e->target));
		if (e->targetKind == T_PARK) return Tx("Ledig \320 k\232r till parkering {0}", vaning_et(e->target));
		return Tx("N\212sta stopp {0}: {1}", vaning_et(e->target), orsak(e, e->target, e->dir, buf));
	}
	if (e->off) return Tx("Ur drift \320 tar inga nya resen\212rer");
	return Tx("Ledig vid {0} \320 v\212ntar p\214 uppdrag", vaning_et((int)jsround(e->pos)));
}
/* hissens zon (zoneText) */
static Text zon(Hiss *e)
{
	const Hissdata *d = &hissdata[e->id];
	if (d->deck2) return Tx("{0} <-> {1} nedre \341 {2} <-> {3} \232vre \341 dubbeld\212ck", vaning_et(d->minF), vaning_et(d->maxF), vaning_et(d->upper[0]), vaning_et(d->upper[d->nupper - 1]));
	if (d->express) return Tx("{0} <-> {1} \341 express", vaning_et(d->minF), vaning_et(d->maxF));
	if (d->facade) return Tx("{0} \341 panorama i glas", vaning_et(d->minF));
	if (d->freight) { char kg[16]; sprintf(kg, "%ld", (long)jsround(d->ratedKg)); return Tx("{0}\320{1} \341 varuhiss {2} kg", vaning_et(d->minF), vaning_et(d->maxF), kg); }
	return Tx("{0}\320{1} \341 {2} zon", vaning_et(d->minF), vaning_et(d->maxF), grupp_namn[d->grupp]);
}
static void hissknapp(const char *s, int id, int vad, int off)
{
	const char *t = oversatt(s);
	short w = bredd(t, (int)strlen(t)) + 10;
	char hint[200];
	Hiss *e = &S.elevators[id];
	Text ht;
	if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
	/* verktygstipset (carActs i hud.js) */
	hint[0] = 0;
	switch (vad)
	{
	case HK_DRIFT: ht = e->off ? Tx("{0} tar nya resen\212rer igen", e->name) : Tx("{0} l\212mnar av dem som \212r ombord och tar inga nya", e->name); snprintf(hint, sizeof(hint), "%s", T_str(&ht)); break;
	case HK_SERVICE: snprintf(hint, sizeof(hint), "%s", oversatt("Hissteknikern kommer direkt, \212ven p\214 dagen")); break;
	case HK_FEL: snprintf(hint, sizeof(hint), "%s", oversatt("Hissen g\214r s\232nder vid n\212sta stopp (ibland mellan tv\214 v\214ningar med folk i)")); break;
	case HK_VARME: snprintf(hint, sizeof(hint), "%s", oversatt("Kylningen hakar upp sig och motorn blir het")); break;
	case HK_LINA: snprintf(hint, sizeof(hint), "%s", oversatt("Linorna g\214r av p\214 n\212sta \214ktur")); break;
	case HK_PANO: snprintf(hint, sizeof(hint), "%s", oversatt("Hydrauliken l\214ser sig n\212sta g\214ng den k\232r med folk \320 korgen fastnar utanp\214 huset")); break;
	}
	if (off)
	{
		short y0 = y + 2, y1 = y + 15;
		ruta(kx, y0, kx + w, y1, 0xc0c0c0); kant(kx, y0, kx + w, y1, 1);
		skriv(kx + 5, y1 - 4, t, 0x808080);
		if (hint[0]) tips(gra_yta(kx, y0, kx + w, y1), t, hint, 0);
	}
	else { Knapp *k = knapp(kx, w, t, PK_HISS, id * 10 + vad, 0); if (hint[0]) tips(k, t, hint, 0); }
	kx += w + 3;
}
static void foljHiss(Hiss *e)
{
	short y0 = y;
	char buf[400], lb[40];
	int r[32], nr, i;
	unsigned long c = hissdata[e->id].farg;
	double kg = cabinKg(e), pct = kg / e->ratedKg;
	/* rubriken i hissens färg: namnet, läget och våningen */
	ruta(KANT, y, PANEL_B - KANT, ph, 0xc0c0c0);
	ruta(KANT, y, PANEL_B - KANT, y + RAD + 3, c);
	TextFace(bold);
	skriv(KANT + 4, y + RAD, e->name, ljus_text(c));
	skriv(PANEL_B - KANT - 22 - bredd(vaning_et((int)jsround(e->pos)), (int)strlen(vaning_et((int)jsround(e->pos)))), y + RAD, vaning_et((int)jsround(e->pos)), ljus_text(c));
	TextFace(normal);
	skriv(KANT + 30, y + RAD, oversatt_bild(hisslage(e, lb)), ljus_text(c));
	y += RAD + 4;
	rubrikknapp(0, "x", PK_SLUTA, 0, 0);
	{ Text t = zon(e); textrad(&t, 0x404040); }
	/* lastmätaren */
	ruta(KANT + 4, y + 2, PANEL_B - KANT - 4, y + RAD + 1, 0xffffff);
	ruta(KANT + 4, y + 2, KANT + 4 + (short)((PANEL_B - 2 * KANT - 8) * (pct < 1 ? pct : 1)), y + RAD + 1, pct >= K_FULL_LOAD ? 0xff8c42 : blanda(c, 0xffffff, 0.45));
	{
		Text t = Tx("{0} kg ({1} %) \341 {2}/{3} \341 h\212mtar {4}", taltext(jsround(kg)), taltext(jsround(pct * 100)), taltext(e->npass), taltext(e->cap), taltext(pickTotal(e)));
		skriv(KANT + 7, y + RAD - 1, T_str(&t), 0x000000);
		y += RAD + 2;
	}
	nr = planeradRutt(e, r);
	strcpy(buf, oversatt("Plan:")); strcat(buf, " ");
	if (!nr) strcat(buf, "\320");
	for (i = 0; i < nr && strlen(buf) < 300; i++) { if (i) strcat(buf, " > "); strcat(buf, vaning_et(r[i])); }
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, buf, 0x000000);
	{ Text t = varfor(e); textrad(&t, 0x2a3f7a); }
	{ Text t; if (servicestatus(e, &t)) textrad(&t, 0x6a4a00); }
	/* ombord (who i carHtml): namnen går att klicka på – kameran följer personen */
	{
		Text tt = Tx("Ombord: {0}", "");
		const char *pre = T_str(&tt);
		short x = KANT + 4, lim = PANEL_B - KANT - 4;
		y += RAD;
		skriv(x, y - 2, pre, 0x000000);
		x += bredd(pre, (int)strlen(pre));
		if (!e->npass) skriv(x, y - 2, "\320", 0x000000);
		for (i = 0; i < e->npass; i++)
		{
			Person *p = e->passengers[i];
			char rest[40];
			short wn = bredd(p->name, (int)strlen(p->name)), wr;
			snprintf(rest, sizeof(rest), ">%s", vaning_et(p->dest));
			if (p->goal != p->dest && !p->viaStairs) { strcat(rest, "/"); strcat(rest, vaning_et(p->goal)); }
			if (i < e->npass - 1) strcat(rest, ", ");
			wr = bredd(rest, (int)strlen(rest));
			if (x + wn + wr > lim && x > KANT + 8) { y += RAD; x = KANT + 8; }
			if (y < ph)
			{
				skriv(x, y - 2, p->name, 0x1a3fa0);
				ruta(x, y - 1, x + wn, y, 0x1a3fa0);
				if (nknappar < PANEL_KNAPPAR)
				{
					Knapp *k = &knappar[nknappar++];
					SetRect(&k->r, x, y - RAD, x + wn, y); k->handling = PK_PERSON; k->arg = (int)p->id; k->g = 0; k->nyckel[0] = 0;
				}
				skriv(x + wn, y - 2, rest, 0x000000);
			}
			x += wn + wr;
		}
	}
	/* knapparna (carActs) */
	knapprad_borja();
	hissknapp(e->off ? "S\212tt i drift" : "Ta ur drift", e->id, HK_DRIFT, 0);
	if (e->mode == M_NORMAL && !e->serviceAsap && !e->hold) hissknapp("Best\212ll service", e->id, HK_SERVICE, 0);
	if (!S.power && e->mode == M_NORMAL && e->npass && !(e->state == H_DOORS && e->door >= 0.95)) { Text t = Tx("N\232ds\212nk ({0})", taltext(e->npass)); char nb[40]; strcpy(nb, T_str(&t)); hissknapp(nb, e->id, HK_NODSANK, 0); }
	if (e->mode == M_NORMAL)
	{
		hissknapp("Hissfel", e->id, HK_FEL, 0);
		hissknapp("Het motor", e->id, HK_VARME, e->hot);
		if (e->facade) hissknapp("Fast p\214 fasaden", e->id, HK_PANO, e->panoNext || S.pano.finns);
		else hissknapp("Linbrott", e->id, HK_LINA, e->snapNext);
	}
	knapprad_slut();
	{
		const char *kw;
		char kwb[60];
		Text t;
		if (e->kw > 0.05) { t = Tx("drar {0} kW", taltext(jsround(e->kw))); strcpy(kwb, T_str(&t)); kw = kwb; }
		else if (e->kw < -0.05) { t = Tx("\214termatar {0} kW", taltext(jsround(-e->kw))); strcpy(kwb, T_str(&t)); kw = kwb; }
		else kw = e->state == H_MOVING ? "0 kW" : oversatt("vila");
		t = Tx("{0} v\214n \341 {1} stopp \341 slitage {2} % \341 {3} \241C{4} \341 {5} \341 {6} kWh i dag", taltext(jsround(e->distance)), taltext(e->trips),
			taltext(jsround(e->wear * 100)), taltext(jsround(35 + e->heat * 65)), e->fan ? " (fl\212kt)" : "", kw, taltext1(e->kwh));
		textrad(&t, 0x606060);
	}
	block_slut(y0);
}

static const char *const ROLLNAMN[23] = { "", "Vaktm\212stare", "Natt-DJ p\214 Kanal 97", "Nattekniker p\214 Modemkungen", "Driftchef", "Bildproducent",
	"Receptionist", "F\232nsterputsare", "Lastare p\214 Lyft & B\212r", "Vikarie fr\214n Kontorsservice", "Kv\212llsv\212rd", "V\212ktare", "St\212dare", "Bud",
	"Hisstekniker", "Flyttgubbe p\214 Lyft & B\212r", "Ambulanssjukv\214rdare", "Arbetsledare p\214 hissjouren", "R\214nare i overall fr\214n \"Fasad & F\232nster AB\"",
	"", "", "", "" };
static const char *boendetyp(const char *t)
{
	if (!t) return "";
	return !strcmp(t, "worker") ? "jobbar inne i stan" : !strcmp(t, "child") ? "g\214r i skolan" : !strcmp(t, "student") ? "pluggar"
		: !strcmp(t, "pensioner") ? "pension\212r" : !strcmp(t, "vd") ? "VD med l\214nga dagar" : !strcmp(t, "artist") ? "konstn\212r \320 nattuggla" : "";
}
static const char *vTips, *vVarfor;   /* (förklaringen till nästa vknapp, och varför den är grå) */
static void vknapp(const char *s, int handling, int g, int arg, int av);
static void foljPerson(const PanelLage *L, Person *p)
{
	short y0 = y;
	char buf[400], lb[64];
	const char *et;
	unsigned long c = person_lage(p, &et);
	Text t;
	{
		/* följer med kameran, eller spårar bara i panelen (camSel) */
		char h[80];
		snprintf(h, sizeof(h), "%s %s", oversatt(L->kamera ? "F\232ljer" : "Sp\212rar"), p->name);
		titel(h, 0x000080);
		rubrikknapp(0, "x", PK_SLUTA, 0, 0);
	}
	{
		/* porträttet (drawPortrait): figuren framifrån, förstorad, på lägets färg – texten bredvid blir smalare */
		static long pix[PORTRATT_H][PORTRATT_B];
		short px0 = PANEL_B - KANT - 4 - PORTRATT_B * 2, py0 = y + 3;
		int i2, j2;
		rita_portratt(p, pix);
		ruta(px0 - 2, py0 - 2, px0 + PORTRATT_B * 2 + 2, py0 + PORTRATT_H * 2 + 2, blanda(0xc0c0c0, c, 0.25));
		for (j2 = 0; j2 < PORTRATT_H; j2++) for (i2 = 0; i2 < PORTRATT_B; i2++)
			if (pix[j2][i2] >= 0) ruta(px0 + i2 * 2, py0 + j2 * 2, px0 + i2 * 2 + 2, py0 + j2 * 2 + 2, (unsigned long)pix[j2][i2]);
		port_y1 = py0 + PORTRATT_H * 2 + 2; port_w = PORTRATT_B * 2 + 8;
	}
	/* vem: rollen och vikten */
	if (p->crewId >= 0 || p->role == ROLL_ARBETSLEDARE || p->guide) t = Tx("{0}", p->title ? p->title : "");
	else if (p->cast >= 0) t = Tx("* Stamg\212st \341 {0}", p->title ? p->title : "");
	else if (p->tour) t = Tx("Turist p\214 Stadsturen");
	else if (p->kind == SORT_EMP) t = Tx("Anst\212lld \341 {0} ({1}){2}", vaningsdata[p->home].namn, vaning_et(p->home), p->overtime ? " \341 jobbar \232ver" : "");
	else if (p->kind == SORT_RES) t = Tx("Bor p\214 {0} ({1} l\212genhet) \341 {2}", vaning_et(p->home), p->apt ? "h\232ger" : "v\212nster", boendetyp(p->rtype));
	else if (p->vip) t = Tx("VIP-bes\232k med helikopter ");
	else if (p->role > 0 && p->role < 23 && ROLLNAMN[p->role][0]) t = Tx("{0}", ROLLNAMN[p->role]);
	else t = Tx("Bes\232kare");
	strcpy(buf, T_str(&t));
	{
		Text k = Tx(" \341 {0} kg{1}", taltext(jsround(p->kg)), p->cargo.kind ? T_in(Tx(" + {0} {1} kg", last_text(p), taltext(jsround(p->cargo.kg)))) : "");
		int af;
		double ax;
		if (p->autoId && autoPlats(p->autoId, &af, &ax)) { Text b = Tx(" \341 bil p\214 {0}", vaning_et(af)); strcat(buf, T_str(&b)); }
		strcat(buf, T_str(&k));
	}
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, buf, 0x404040);
	/* läget i sin färg */
	{
		const char *s = oversatt_bild(person_lagestext(p, lb));
		short w = bredd(s, (int)strlen(s)) + 8;
		ruta(KANT + 4, y + 2, KANT + 4 + w, y + RAD + 2, c);
		skriv(KANT + 8, y + RAD, s, ljus_text(c));
		y += RAD + 2;
	}
	/* syfte: varför och vart */
	if (p->dead) t = Tx("Har l\212mnat huset");
	else t = Tx("{0} -> v\214ning {1}{2}", p->why ? p->why : p->task ? p->task : "", vaning_et(p->goal),
		p->goal != p->dest && p->state != P_OFFICE ? T_in(Tx(" (byter hiss p\214 {0})", vaning_et(p->dest))) : "");
	snprintf(buf, sizeof(buf), "%s %s", oversatt("SYFTE"), T_str(&t));
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, buf, 0x000000);
	/* läge och logik */
	{
		Text nu = Tx(""), logik = Tx("\320");
		Hiss *e = p->assigned != SAKNAS ? &S.elevators[p->assigned] : 0;
		switch (p->dead ? -1 : p->state)
		{
		case -1: nu = Tx("Ute ur huset"); break;
		case P_TOQUEUE: nu = Tx("G\214r mot hissarna p\214 {0}", vaning_et(p->floor)); logik = Tx("F\214r en hiss tilldelad n\212r hen kommer fram"); break;
		case P_WAIT:
		{
			Text a = Tx("V\212ntar p\214 {0} ({1} mot {2}) i {3}s", vaning_et(p->floor), pilt(p->dir), vaning_et(p->dest), taltext(jsround(S.t - p->waitStart)));
			strcpy(buf, T_str(&a));
			if (buttonsMode() && !p->vip)
			{
				if (p->fixAt) strcat(buf, oversatt(" \341 tryckte fel knapp"));
				else if (p->bank != SAKNAS && p->bank && hallLit(p->bank, p->floor, p->dir)) { Text l = Tx(" \341 knappen {0} lyser", pilt(p->dir)); strcat(buf, T_str(&l)); }
				logik = e ? Tx("Styrsystemet ser bara {0} p\214 {1} \320 inte vart hen ska.{2}", pilt(p->dir), vaning_et(p->floor), T_in(Tx(" {0} tar anropet (~{1}s)", e->name, taltext(jsround(eta(e, p->floor, p->dir))))))
					: Tx("Styrsystemet ser bara {0} p\214 {1} \320 inte vart hen ska.{2}", pilt(p->dir), vaning_et(p->floor), "");
			}
			else if (e)
			{
				Text b = Tx(" \341 {0} \212r h\212r om ~{1}s", e->name, taltext(jsround(eta(e, p->floor, p->dir))));
				strcat(buf, T_str(&b));
				logik = S.strategy == STRAT_NEAREST ? Tx("N\212rmaste hiss: {0} ({1} v\214n bort)", e->name, taltext(labs(jsround(e->pos - p->floor))))
					: S.strategy == STRAT_RANDOM ? Tx("Slumpen valde {0}", e->name) : Tx("Kostnad h\212mtning+resa{0}: {1}", S.strategy == STRAT_ECO ? "+energi" : "", kostrad(p, e->id));
			}
			else if (!liftsAvailable()) { strcat(buf, oversatt(" \341 hissarna g\214r inte")); logik = Tx("Tar trapporna om ~{0}s", taltext((long)(p->patience - (S.t - p->waitStart) > 0 ? ceil(p->patience - (S.t - p->waitStart)) : 0))); }
			else { strcat(buf, oversatt(" \341 alla hissar fulla")); logik = Tx("V\212ntar p\214 att en hiss f\214r plats"); }
			nu = Tx("{0}", buf);
			break;
		}
		case P_BOARDING: nu = Tx("G\214r in i hiss {0}", p->car ? p->car->name : ""); logik = Tx("D\232rrarna h\214lls \232ppna tills hen \212r inne"); break;
		case P_RIDE:
		{
			Hiss *h = p->car;
			if (!h) break;
			if (!S.power && h->mode == M_NORMAL) { nu = Tx("INST\200NGD i hiss {0} i {1}s", h->name, taltext(jsround(p->trapT))); logik = Tx("V\212ntar p\214 str\232m eller n\232ds\212nkning"); }
			else
			{
				int r[32], nr = planeradRutt(h, r), i, idx = -1;
				nu = Tx("I hiss {0} vid v\214ning {1} \341 \214kt {2}s", h->name, vaning_et((int)jsround(h->pos)), taltext(jsround(S.t - p->rideStart)));
				buf[0] = 0;
				for (i = 0; i < nr && strlen(buf) < 300; i++) { if (i) strcat(buf, " > "); strcat(buf, vaning_et(r[i])); if (r[i] == posOf(h, p->dest) && idx < 0) idx = i; }
				logik = Tx("Rutt: {0} \341 {1}", buf, idx <= 0 ? "n\212sta stopp \212r m\214let" : idx == 1 ? "m\214let efter ett stopp" : T_in(Tx("m\214let efter {0} stopp", taltext(idx))));
			}
			break;
		}
		case P_EXITING: nu = Tx("Kliver av p\214 {0}", vaning_et(p->floor)); logik = p->spot && p->spot->desc ? Tx("P\214 v\212g: {0}", p->spot->desc) : Tx("P\214 v\212g ut genom entr\216n"); break;
		case P_STAIRS: nu = Tx("G\214r mot trapphuset p\214 {0}", vaning_et(p->floor)); logik = Tx("Ska g\214 {0} v\214ningar till {1}", taltext(labs((long)(p->dest - p->floor))), vaning_et(p->dest)); break;
		case P_INSTAIRS: nu = Tx("I trapphuset p\214 v\212g till {0}", vaning_et(p->dest)); logik = Tx("Framme om ~{0}s", taltext((long)ceil(p->timer > 0 ? p->timer : 0))); break;
		case P_OFFICE:
			if (p->sleeping && p->spot && p->spot->bed) nu = Tx("Sover i s\212ngen ({0}) ", vaning_et(p->floor));
			else nu = Tx("{0} ({1})", p->spot && p->spot->desc && p->spot->desc[0] ? p->spot->desc : p->mover ? (p->loader ? "Lastar flyttbilen" : "St\212ller av lasset vid flyttbilen") : "Inne p\214 v\214ningen", vaningsdata[p->floor].kort);
			logik = Tx("N\212sta beslut om ~{0}s", taltext(jsround(p->timer / activity_rate(hour()) > 0 ? p->timer / activity_rate(hour()) : 0)));
			break;
		case P_AWAY:
		{
			static const char *const FAS[8] = { "tidig morgon", "morgonrusning", "f\232rmiddag", "lunchrusning", "eftermiddag", "hemg\214ng", "kv\212ll", "natt" };
			double h = p->returnAt;
			int fi = h < 7 ? 0 : h < 9.5 ? 1 : h < 11.2 ? 2 : h < 13.4 ? 3 : h < 15.8 ? 4 : h < 18.5 ? 5 : h < 22 ? 6 : 7;
			nu = Tx("\200r inte i huset just nu");
			logik = Tx("Kommer tillbaka: {0}", FAS[fi]);
			break;
		}
		case P_INCAR: nu = Tx("K\232r in i garaget p\214 {0}", vaning_et(p->floor)); logik = Tx("Parkerar och g\214r sedan till hissarna"); break;
		case P_ASSEMBLY: nu = Tx("V\212ntar p\214 \214tersamlingsplatsen"); logik = Tx("G\214r in igen n\212r branden \212r sl\212ckt"); break;
		}
		snprintf(buf, sizeof(buf), "%s %s", oversatt("L\200GE"), T_str(&nu));
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, buf, 0x000000);
		snprintf(buf, sizeof(buf), "%s %s", oversatt("LOGIK"), T_str(&logik));
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, buf, 0x2a3f7a);
	}
	t = Tx("{0} resor \341 v\212ntat {1}s \341 \214kt {2}s{3}", taltext(p->trips), taltext(jsround(p->totalWait)), taltext(jsround(p->totalRide)), p->smoked ? " \341 fick r\232k" : "");
	snprintf(buf, sizeof(buf), "%s %s", oversatt("IDAG"), T_str(&t));
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, buf, 0x404040);
	/* knapparna: följ med kameran, och guiden kan visa runt */
	if (!L->kamera || (p->crewId >= 0 && personal[p->crewId].guide))
	{
		knapprad_borja();
		if (!L->kamera) { vTips = oversatt("Kameran h\214ller personen i bild (F)"); vknapp(oversatt("F\232lj med kameran"), PK_KAMERA_MED, 0, (int)p->id, 0); }
		if (p->crewId >= 0 && personal[p->crewId].guide)
		{
			Text b = Tx("Be {0} visa runt", guideName());
			char s[60];
			strcpy(s, T_str(&b));
			vknapp(s, PK_VISNING, 0, VK_NU, visning_fas() >= 0);
		}
		knapprad_slut();
	}
	/* dagboken (pev): de senaste raderna */
	{
		int i;
		for (i = 0; i < 12 && y < ph - 60; i++)
		{
			const Dagbok *d = dagbok_rad(L->person, i);
			char rad[600];
			if (!d) break;
			snprintf(rad, sizeof(rad), "%s %s", klocka(d->h), T_str(&d->text));
			stycke(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x2a3f7a);
		}
	}
	if (y < port_y1) y = port_y1;
	port_y1 = 0;
	block_slut(y0);
}
/* inne på våningen: syns inte i hallen (peopleBehindDoor i render.js) */
int panel_inne(int f, long *ut, int max)
{
	int i, n = 0;
	for (i = 0; i < S.npeople && n < max; i++)
	{
		Person *p = S.people[i];
		if (!p->dead && p->floor == f && ((p->state == P_OFFICE && !(p->spot && p->spot->win)) || p->state == P_INSTAIRS)) ut[n++] = p->id;
	}
	return n;
}
static void vknapp(const char *s, int handling, int g, int arg, int av)
{
	short w = bredd(s, (int)strlen(s)) + 10;
	Knapp *k;
	if (kx + w > PANEL_B - KANT - 4 && kx > KANT + 4) { y += 16; kx = KANT + 4; }
	if (av) { ruta(kx, y + 2, kx + w, y + 15, 0xc0c0c0); kant(kx, y + 2, kx + w, y + 15, 1); skriv(kx + 5, y + 11, s, 0x808080); if (vTips) tips(gra_yta(kx, y + 2, kx + w, y + 15), s, vTips, vVarfor); }
	else if ((k = knapp(kx, w, s, handling, arg, 0)) != 0) { k->g = g; if (vTips) tips(k, s, vTips, 0); }
	vTips = vVarfor = 0;
	kx += w + 3;
}
/* våningen man följer (followHtml, kind floor): hur många som väntar och är inne, och vad man kan framkalla där */
static void foljVaning(int f)
{
	short y0 = y;
	long inne[200];
	int ni = panel_inne(f, inne, 200), w = 0, i;
	Text t = Tx("V\214ning {0} \341 {1}", vaning_et(f), vaningsdata[f].namn);
	for (i = 0; i < S.npeople; i++) if (S.people[i]->floor == f && S.people[i]->state == P_WAIT) w++;
	titel(T_str(&t), 0x000080);
	rubrikknapp(0, "x", PK_SLUTA, 0, 0);
	t = Tx("{0} v\212ntar p\214 hiss \341 {1} inne{2}", taltext(w), taltext(ni), f == V_CONTROL ? T_in(Tx(" \341 driftcentralen")) : "");
	textrad(&t, 0x000000);
	knapprad_borja();
	if (ni) { Text tt = Tx("{0} \212r inne p\214 v\214ningen \320 klicka igen f\232r n\212sta", taltext(ni)); vTips = T_str(&tt); vknapp(oversatt("F\232lj n\214gon d\212rinne"), PK_INNE, 0, f, 0); }
	if (f > V_LOBBY && f <= V_TOP && vaningsdata[f].tema != TEMA_ROOF) { vTips = oversatt("Det b\232rjar brinna p\214 den h\212r v\214ningen"); vknapp(oversatt("Brand h\212r"), PK_VANING_TRIG, INC_FIRE, f, S.fire.finns); }
	if (leak_kalla(f)) { vTips = oversatt("Ett vattenr\232r spricker p\214 den h\212r v\214ningen \320 vattnet rinner ned\214t"); vknapp(oversatt("Vattenl\212cka h\212r"), PK_VANING_TRIG, INC_LEAK, f, S.leak.finns); }
	vTips = oversatt("En bes\232kare kommer till v\214ningen");
	vknapp(oversatt("Sl\212pp in en bes\232kare"), PK_BESOK, 0, f, S.fire.finns);
	if (f == V_LOBBY)
	{
		Text b = Tx("Be {0} visa runt", guideName());
		char s[60];
		strcpy(s, T_str(&b));
		vknapp(s, PK_VISNING, 0, VK_NU, visning_fas() >= 0);
		{
			/* (busBtn i panels.js: grå när det brinner eller bussen redan är här, och tipset säger varför) */
			static char bh[300];
			int av = trig_av(TRIG_BUSS);
			snprintf(bh, sizeof(bh), "%s", oversatt("Stadsturen: en guide och fjorton turister ska se takterrassen och Sky Caf\216. Kommer bara n\212r de har \232ppet"));
			if (!av) bussNar(bh, sizeof(bh));
			vTips = bh; vVarfor = av ? oversatt(trig_varfor(TRIG_BUSS)) : 0;
			vknapp(oversatt("Turistbuss!"), PK_FRAMKALLA, 0, TRIG_BUSS, av);
		}
	}
	knapprad_slut();
	block_slut(y0);
}
static void foljer(const PanelLage *L)
{
	if (L->hiss >= 0) foljHiss(&S.elevators[L->hiss]);
	else if (L->vaning >= 0) foljVaning(L->vaning);
	else if (L->person >= 0) { Person *p = personById(L->person); if (p) foljPerson(L, p); }
}


/* ---------- dygnets stapel (timelineHtml i panels.js): banden i den takt dygnet spelas, nu och dagens händelser ---------- */
/* del av dygnet (0–1) i verklig tid vid klockslaget h, med dygnets tempo (dayFrac) */
static double dygnsdel(double h)
{
	const Tempo *tp = &tempon[tempo_nu()];
	double t = 0, tot = 0;
	int i;
	for (i = 0; i < tp->n; i++)
	{
		const Fas *f = &tp->fas[i];
		double sek = (f->to - f->from) * 3600 / f->scale, k = (h - f->from) / (f->to - f->from);
		tot += sek;
		t += sek * (k < 0 ? 0 : k > 1 ? 1 : k);
	}
	return tot ? t / tot : 0;
}
/* en händelse på stapeln: när, bokstaven och färgen, och vad ett klick visar (hiss >= 0, annars våningen) */
typedef struct { double h; char bokstav; unsigned long farg; int hiss, vaning; char text[64]; } Markering;
#define MARK_MAX 40
static Markering mark[MARK_MAX];
static int nmark;
static long markDag = -1;
static char sedd[MARK_MAX * 2][24];
static int nsedd;
static char var_hot[HISSAR], var_flytt, var_heli;
static const char *markText;   /* (vad markeringen heter: verktygstipset) */
static void markera(const char *nyckel, char b, unsigned long c, int hiss, int vaning)
{
	int i;
	for (i = 0; i < nsedd; i++) if (!strcmp(sedd[i], nyckel)) return;
	if (nsedd < MARK_MAX * 2) { strncpy(sedd[nsedd], nyckel, 23); sedd[nsedd][23] = 0; nsedd++; }
	if (nmark >= MARK_MAX) return;
	mark[nmark].h = hour(); mark[nmark].bokstav = b; mark[nmark].farg = c; mark[nmark].hiss = hiss; mark[nmark].vaning = vaning;
	snprintf(mark[nmark].text, sizeof(mark[nmark].text), "%s", markText ? markText : "");
	nmark++;
}
/* dagens händelser samlas när de börjar (scanMarks); det som saknar starttid märks när det slår om till på */
static void hitta_markeringar(void)
{
	char k[24];
	int i;
	double t0;
	int f;
	const char *namn;
	if (S.day != markDag) { nmark = 0; nsedd = 0; markDag = S.day; memset(var_hot, 0, sizeof(var_hot)); var_flytt = var_heli = 0; }
	if (S.fire.finns) { sprintf(k, "fire%.3f", S.fire.t0); { Text tt = Tx("Brand p\214 {0}", vaning_et(S.fire.floor)); markText = T_str(&tt); markera(k, 'B', 0xff2d55, -1, S.fire.floor); } }
	if (S.outage.finns) { sprintf(k, "out%.3f", S.outage.t0); markText = oversatt("Str\232mavbrott"); markera(k, 'S', 0x6366f1, -1, V_LOBBY); }
	if (S.storm.finns) { sprintf(k, "storm%.3f", S.storm.t0); markText = oversatt("Storm"); markera(k, 'V', 0x5b8fb9, -1, V_ROOF); }
	if (S.storm.finns && DEF(S.storm.struck)) { sprintf(k, "strike%.3f", S.storm.struck); markText = oversatt("Blixten slog ner"); markera(k, '!', 0xffd23f, -1, V_ROOF); }
	if (ambulans_larm(&t0, &f, &namn)) { sprintf(k, "medic%.3f", t0); { Text tt = Tx("Ambulans till {0}", namn); markText = T_str(&tt); markera(k, '+', 0x2ec4b6, -1, f); } }
	if (moveOn() && !var_flytt) { sprintf(k, "move%.3f", S.t); markText = oversatt("Flyttdag"); markera(k, 'F', 0xff8c42, -1, V_LOBBY); }
	var_flytt = (char)moveOn();
	if (heli_syns() && !var_heli) { sprintf(k, "heli%.3f", S.t); markText = oversatt("VIP-helikopter"); markera(k, 'H', 0xd4a017, -1, V_ROOF); }
	var_heli = (char)heli_syns();
	for (i = 0; i < HISSAR; i++)
	{
		Hiss *e = &S.elevators[i];
		if (e->mode == M_SNAPPED) { sprintf(k, "snap%d:%.3f", i, e->snap.t0); { Text tt = Tx("Linbrott i {0}", e->name); markText = T_str(&tt); markera(k, 'L', 0xc81e3a, i, -1); } }
		if (e->mode == M_BROKEN && e->hasFault && !e->fault.cable) { sprintf(k, "fault%d:%.3f", i, e->fault.t0); { Text tt = e->fault.trapped ? Tx("{0} stannade mellan tv\214 v\214ningar", e->name) : Tx("{0} gick s\232nder", e->name); markText = T_str(&tt); markera(k, 'X', 0xffe14d, i, -1); } }
		if (e->hot && !var_hot[i]) { sprintf(k, "hot%d:%.3f", i, S.t); { Text tt = Tx("{0} \232verhettad", e->name); markText = T_str(&tt); markera(k, 'T', 0xff5d52, i, -1); } }
		var_hot[i] = e->hot;
	}
}
static void tidslinje(void)
{
	static const double GRANS[9] = { 6, 7, 9.5, 11.2, 13.4, 15.8, 18.5, 22, 30 };
	static const unsigned long BAND[8] = { 0x1a1f4a, 0x9a6a12, 0x2f6f8f, 0x9a6a12, 0x2f6f8f, 0x9a6a12, 0x5a3a7a, 0x1a1f4a };   /* natt, rusning, dag, kväll */
	short x0 = KANT + 4, x1 = PANEL_B - KANT - 4, b = x1 - x0, y0 = y + 2, y1 = y + 20, i, nu;
	hitta_markeringar();
	ruta(x0, y0, x1, y1, 0x000000);
	kant(x0, y0, x1, y1, 0);
	for (i = 0; i < 8; i++)
	{
		short a = x0 + (short)(b * dygnsdel(GRANS[i])), c = x0 + (short)(b * dygnsdel(GRANS[i + 1]));
		ruta(a, y0 + 2, c - 1, y1 - 2, BAND[i]);
	}
	nu = x0 + (short)(b * dygnsdel(hour()));
	ruta(nu - 1, y0, nu + 1, y1, 0xffd23f);
	for (i = 0; i < nmark; i++)
	{
		short mx = x0 + (short)(b * dygnsdel(mark[i].h)), w = 11;
		char s[2];
		Knapp *k;
		ruta(mx - w / 2, y0 + 3, mx + w / 2 + 1, y1 - 3, mark[i].farg);
		kant(mx - w / 2, y0 + 3, mx + w / 2 + 1, y1 - 3, 1);
		s[0] = mark[i].bokstav; s[1] = 0;
		TextFace(bold);
		skriv(mx - bredd(s, 1) / 2, y1 - 6, s, 0x000000);
		TextFace(normal);
		if (nknappar < PANEL_KNAPPAR)
		{
			k = &knappar[nknappar++];
			SetRect(&k->r, mx - w / 2, y0, mx + w / 2 + 1, y1);
			k->handling = mark[i].hiss >= 0 ? PK_VISA_HISS : PK_VISA_VANING; k->arg = mark[i].hiss >= 0 ? mark[i].hiss : mark[i].vaning; k->g = 0; k->nyckel[0] = 0;
			{ Text tt = Tx("{0} \320 klicka f\232r att visa", mark[i].text); tips(k, mark[i].text, T_str(&tt), 0); }
		}
	}
	y += 22;
}


/* dagens siffror i en rad (dayHtml): betyget, resor, väntande, snittväntan och säkerheten – ett klick öppnar Resultat */
static const char *betyg(double avg, const char **msg);
static const char *sakerhet(const Siffror *st);
static void dagensRad(void)
{
	const Siffror *st = &S.stats;
	double avg = st->waitN ? st->waitSum / st->waitN : 0;
	const char *msg, *b = st->waitN ? betyg(avg, &msg) : "\320";
	int i, vantar = 0;
	short y0 = y;
	Text t;
	Knapp *k;
	char snitt[16];
	for (i = 0; i < S.npeople; i++) if (S.people[i]->state == P_WAIT) vantar++;
	sprintf(snitt, "%ld", (long)jsround(avg));
	t = Tx("{0} resor \341 {1} v\212ntar \341 snitt {2} s \341 s\212kerhet {3}", taltext(st->served), taltext(vantar), snitt, sakerhet(st));
	TextFace(bold); skriv(KANT + 4, y + RAD, b, 0x000080); TextFace(normal);
	skriv(KANT + 16, y + RAD, T_str(&t), 0x000000);
	y += RAD + 2;
	if (nknappar < PANEL_KNAPPAR)
	{
		k = &knappar[nknappar++];
		SetRect(&k->r, KANT, y0, PANEL_B - KANT, y);
		k->handling = PK_VY; k->arg = 4; k->g = 0; k->nyckel[0] = 0;
		tips(k, oversatt("Resultat"), oversatt("Dagens resultat \320 klicka f\232r allt"), 0);
	}
}
/* förvarningen: en gul rad överst – något är på gång, ett klick visar var (warnHtml) */
static void forvarning(void)
{
	Text t;
	Hiss *e = S.warn.finns && S.warn.car != SAKNAS ? &S.elevators[S.warn.car] : 0;
	short y0 = y, w;
	Knapp *k;
	char visa[16];
	const char *s;
	if (!S.warn.finns) return;
	strncpy(visa, oversatt("Visa"), sizeof(visa) - 1); visa[sizeof(visa) - 1] = 0; gemener(visa);   /* (tabellen har bara Visa) */
	switch (S.warn.type)
	{
	case INC_FIRE: t = Tx("Det luktar br\212nt p\214 {0}", vaning_et(S.warn.floor)); break;
	case INC_POWER: t = Tx("Lamporna flimrar \311"); break;
	case INC_STORM: t = Tx("Ett ov\212der drar in"); break;
	case INC_HEAT: t = Tx("Motorn i {0} brummar", e ? e->name : "en hiss"); break;
	case INC_CABLE: t = Tx("Linorna i {0} knarrar", e ? e->name : "en hiss"); break;
	case INC_FAULT: t = Tx("{0} gnisslar", e ? e->name : "En hiss"); break;
	case INC_HEIST: t = Tx("En sk\214pbil st\214r vid lastkajen med motorn ig\214ng"); break;
	default: t = Tx("N\214got \212r p\214 g\214ng"); break;   /* (de andra förvarningarna: panik, fest, läcka …) */
	}
	s = T_str(&t);
	ruta(KANT, y, PANEL_B - KANT, y + RAD + 5, 0xffe14d);
	kant(KANT, y, PANEL_B - KANT, y + RAD + 5, 1);
	skriv(KANT + 4, y + RAD + 1, s, 0x000000);
	w = bredd(visa, (int)strlen(visa));
	skriv(PANEL_B - KANT - 6 - w, y + RAD + 1, visa, 0x806000);
	y += RAD + 5;
	if (nknappar < PANEL_KNAPPAR)
	{
		k = &knappar[nknappar++];
		SetRect(&k->r, KANT, y0, PANEL_B - KANT, y);
		k->handling = e ? PK_VISA_HISS : PK_VISA_VANING;
		k->arg = e ? e->id : S.warn.floor != SAKNAS ? S.warn.floor : S.warn.type == INC_STORM ? V_ROOF : V_LOBBY;
		k->g = 0; k->nyckel[0] = 0;
		tips(k, oversatt("F\232rvarning:"), oversatt("n\214got \212r p\214 g\214ng \320 klicka f\232r att visa var"), 0);
	}
	ruta(0, y, PANEL_B, y + 4, 0x008080);
	y += 4;
	(void)y0;
}

/* ---------- gårdagen (summary.js): betyget, dygnets händelser, nyckeltalen mot dagen innan och besluten ---------- */
static double dagStart;   /* (S.t när dygnet började: besluten som togs efter det hör till dygnet) */
void panel_gardagen(void)
{
	Dygn *d;
	const Handelse *h;
	const Beslut *b;
	int i, w = 0;
	if (gar.finns) gar.d[1] = gar.d[0];
	d = &gar.d[0];
	gar.finns = gar.finns ? 2 : 1; gar.visas = 1; gar.beslut = 0; gar.alla = 0;
	d->day = S.day; d->st = S.stats; d->nh = 0; d->strategy = S.strategy; d->temp = (long)jsround(S.weatherTemp);
	for (i = 0; (h = handelse_rad(i)) != 0 && d->nh < HANDELSE_MAX; i++) d->h[d->nh++] = *h;
	for (i = 1; i < HISSAR; i++) if (S.elevators[i].wear > S.elevators[w].wear) w = i;
	d->worst = S.elevators[w].name; d->wpct = (long)jsround(S.elevators[w].wear * 100);
	if (dagStart > S.t) dagStart = 0;
	for (i = 0; beslut_rad(i) != 0; i++) ;
	d->nb = 0; d->mine = 0;
	for (i--; i >= 0; i--)
	{
		b = beslut_rad(i);
		if (b->info || b->t < dagStart || d->nb == BESLUT_MAX) continue;
		d->b[d->nb].h = b->h; d->b[d->nb].text = b->text; d->b[d->nb].skal = b->skal; strcpy(d->b[d->nb].vem, b->vem);
		if (!strcmp(b->vem, "Du")) d->mine++;
		d->nb++;
	}
	dagStart = S.t;
}
void panel_gardagen_knapp(int arg)
{
	if (arg == 0) gar.visas = 0;
	else if (arg == 1) { gar.beslut = !gar.beslut; gar.alla = 0; }
	else { gar.alla = !gar.alla; gar.beslut = 0; }
}
void panel_visa_gardagen(void) { if (gar.finns) gar.visas = 1; }
static const char *betyg(double avg, const char **msg)
{
	if (avg < 10) { *msg = "Hissguru! Ingen hann ens titta p\214 klockan."; return "A"; }
	if (avg < 17) { *msg = "Snyggt jobbat \320 n\212stan inga sura miner."; return "B"; }
	if (avg < 26) { *msg = "Helt okej, men kaffet hann kallna."; return "C"; }
	if (avg < 40) { *msg = "Det muttrades i korridorerna\311"; return "D"; }
	*msg = "Folk tar trapporna nu. Alla sjutton v\214ningarna."; return "F";
}
static const char *sakerhet(const Siffror *st)
{
	double pen = st->smoked * 3 + st->trappedSec / 15;
	return pen < 4 ? "A" : pen < 12 ? "B" : pen < 25 ? "C" : pen < 45 ? "D" : "F";
}
/* vilket håll som är bättre (better i STATS): 1 = mer, -1 = mindre, 0 = ingen bedömning */
static const signed char BATTRE[NSTAT] = {
	1, -1, -1, -1, -1, -1, 0, 0, -1, 0, 0, 0, 0, 0, -1, 0, -1, 0,
	-1, 0, 1, -1, -1, -1, 0, 0, 0, -1, -1, 0, 0,
	-1, -1, 0, -1, 0, 0, -1, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0 };
static void statvarde(int i, double x, int enhet, char *v, int n)
{
	if (STATS[i].fmt == 0 || (!enhet && STATS[i].fmt == 1)) snprintf(v, n, "%ld", (long)jsround(x));
	else if (STATS[i].fmt == 1) snprintf(v, n, "%ld s", (long)jsround(x));
	else if (STATS[i].fmt == 2) snprintf(v, n, enhet ? "%s s" : "%s", taltext1(x));
	else snprintf(v, n, enhet ? "%s kWh" : "%s", taltext1(x));
}
/* en rad med siffran och pilen mot dagen innan (delta i summary.js; Mac Roman har inga pilar: + och –) */
static void jamfor_rad(int i, const Siffror *st, const Siffror *pst)
{
	double a = statv(i, st);
	char v[32], dl[32];
	unsigned long dc = 0x606060;
	statvarde(i, a, 1, v, sizeof(v));
	dl[0] = 0;
	if (pst)
	{
		double diff = a - statv(i, pst);
		if (fabs(diff) < (STATS[i].fmt >= 2 ? 0.05 : 0.5)) strcpy(dl, "\2610");
		else
		{
			char m[24];
			statvarde(i, fabs(diff), 0, m, sizeof(m));
			snprintf(dl, sizeof(dl), "%s%s", diff > 0 ? "+" : "\320", m);
			if (BATTRE[i]) dc = (diff > 0 ? 1 : -1) == BATTRE[i] ? 0x1e7a2a : 0xc81e3a;
		}
	}
	skriv(KANT + 8, y + RAD - 2, oversatt(STATS[i].namn), 0x000000);
	TextFace(bold);
	skriv(PANEL_B - KANT - 40 - bredd(v, (int)strlen(v)), y + RAD - 2, v, 0x000000);
	TextFace(normal);
	if (dl[0]) skriv(PANEL_B - KANT - 6 - bredd(dl, (int)strlen(dl)), y + RAD - 2, dl, dc);
	y += RAD;
}
/* stamgästernas rad: de två mest anmärkningsvärda (funLine) */
static void stamgastrad(const Siffror *st)
{
	int i, k, val[2] = { -1, -1 };
	char rad[300];
	for (k = 0; k < 2; k++)
		for (i = 39; i <= 43; i++)
			if (statv(i, st) > 0 && i != val[0] && (val[k] < 0 || statv(i, st) > statv(val[k], st))) val[k] = i;
	if (val[0] < 0) return;
	strcpy(rad, "* ");
	for (k = 0; k < 2 && val[k] >= 0; k++)
	{
		long n = (long)jsround(statv(val[k], st));
		const char *ggr = n == 1 ? "g\214ng" : "g\214nger";
		Text t;
		switch (val[k])
		{
		case 39: t = Tx("Gunnar gn\212llde {0} {1}", taltext(n), ggr); break;
		case 40: t = Tx("Kurt drack {0} {1} kaffe", taltext(n), n == 1 ? "kopp" : "koppar"); break;
		case 41: t = Tx("Majken pratade {0} {1} i hissen", taltext(n), ggr); break;
		case 42: t = Tx("{0} h\232ll upp d\232rren \214t n\214gon", taltext(n)); break;
		default: t = Tx("{0} tryckte ot\214ligt p\214 ST\200NG", taltext(n)); break;
		}
		if (k) strncat(rad, ", ", sizeof(rad) - strlen(rad) - 1);
		strncat(rad, T_str(&t), sizeof(rad) - strlen(rad) - 1);
	}
	strncat(rad, ".", sizeof(rad) - strlen(rad) - 1);
	stycke(KANT + 4, PANEL_B - 2 * KANT - 8, rad, 0x6a4a00);
}
static void gruppnamn(const char *s)
{
	TextFace(italic); skriv(KANT + 4, y + RAD, s, 0x2a3f7a); TextFace(normal); y += RAD + 1;
}
static void gardagen(void)
{
	static const char *const STRATNAMN[6] = { "SMART", "RUSNING", "ENERGISN\201L", "N\200RMAST", "KAOS", "KNAPPAR" };
	const Dygn *D = &gar.d[0], *P;
	const Siffror *st = &D->st, *pst;
	double avg = st->waitN ? st->waitSum / st->waitN : 0;
	const char *msg, *b = betyg(avg, &msg), *s;
	char rad[600], snitt[16];
	short y0 = y, w, kx0;
	int i, busy = 0, g;
	if (!gar.finns || !gar.visas) return;
	P = gar_innan(); pst = P ? &P->st : 0;
	{
		Text t = Tx("Dag {0}", taltext(D->day));
		snprintf(rad, sizeof(rad), "%s \341 %s", oversatt("G\214rdagen"), T_str(&t));
	}
	titel(rad, 0x000080);
	/* betyget och rubrikmeningen (headline) */
	TextSize(18); TextFace(bold);
	skriv(KANT + 6, y + 19, st->waitN ? b : "\320", 0x000080);
	TextSize(9); TextFace(normal);
	{
		Text t = Tx("s\212kerhet {0}", sakerhet(st));
		skriv(KANT + 24, y + 19, T_str(&t), 0x404040);
	}
	y += 22;
	for (i = 0; i < D->nh; i++) if (D->h[i].kind != NOTIS_FLYTT && D->h[i].kind != NOTIS_AMBULANS) busy++;
	if (st->incidents > busy) busy = (int)st->incidents;
	{
		const char *kind = busy == 0 ? "Lugnt dygn" : busy <= 2 ? "H\212ndelserikt dygn" : "Kaosdygn";
		Text t;
		sprintf(snitt, "%.1f", avg);
		if (!st->incidents) t = Tx("{0} \320 {1} resor med snittv\212ntan {2} s.", kind, taltext(st->served), snitt);
		else if (st->incidents == 1) t = Tx("{0} \320 {1} resor med snittv\212ntan {2} s, 1 incident.", kind, taltext(st->served), snitt);
		else t = Tx("{0} \320 {1} resor med snittv\212ntan {2} s, {3} incidenter.", kind, taltext(st->served), snitt, taltext(st->incidents));
		TextFace(bold); stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&t), 0x000000);
		TextFace(italic); stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt(msg), 0x404040); TextFace(normal);
	}
	/* dygnets händelser och hur de slutade (när besluten eller alla siffror är utfällda får de platsen i stället) */
	if (!gar.beslut && !gar.alla)
	{
		gruppnamn(oversatt("Dagens h\212ndelser"));
		if (!D->nh) stycke(KANT + 8, PANEL_B - 2 * KANT - 12, oversatt("Inga incidenter \320 huset sk\232tte sig sj\212lvt."), 0x1e7a2a);
		for (i = 0; i < D->nh && y < ph - 60; i++)
		{
			snprintf(rad, sizeof(rad), "%s %s", klocka(D->h[i].h), T_str(&D->h[i].title));
			TextFace(bold); stycke(KANT + 8, PANEL_B - 2 * KANT - 12, rad, 0x000000); TextFace(normal);
			if (D->h[i].text.mall) stycke(KANT + 14, PANEL_B - 2 * KANT - 18, T_str(&D->h[i].text), 0x404040);
		}
		/* nyckeltalen med pilar mot dagen innan */
		if (P) { Text t = Tx("mot dag {0}", taltext(P->day)); snprintf(rad, sizeof(rad), " %s", T_str(&t)); } else rad[0] = 0;
		{ Text t = Tx("Nyckeltal{0}", rad); gruppnamn(T_str(&t)); }
		for (i = 0; i < NSTAT && y < ph - 40; i++)
			if (STATS[i].w >= 3 || (STATS[i].w == 2 && statv(i, st) > 0)) jamfor_rad(i, st, pst);
		stamgastrad(st);
		{
			Text t = Tx("{0} \341 {1} \241C \341 mest sliten {2} {3} %", oversatt_bild(STRATNAMN[D->strategy >= 0 && D->strategy < 6 ? D->strategy : 0]),
				taltext(D->temp), D->worst, taltext(D->wpct));
			stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&t), 0x606060);
		}
	}
	/* besluten och alla siffror, infällda */
	knapprad_borja(); kx0 = kx;
	if (D->nb)
	{
		Text t = Tx("Beslut: {0} av driftchefen{1}", taltext(D->nb - D->mine), D->mine ? T_in(Tx(", {0} av dig", taltext(D->mine))) : "");
		s = T_str(&t); w = bredd(s, (int)strlen(s)) + 10;
		knapp(kx, w, s, PK_GARDAGEN, 1, gar.beslut); kx += w + 3;
	}
	s = oversatt("Alla siffror"); w = bredd(s, (int)strlen(s)) + 10;
	if (kx + w > PANEL_B - KANT - 4) { y += 16; kx = kx0; }
	knapp(kx, w, s, PK_GARDAGEN, 2, gar.alla); kx += w + 3;
	knapprad_slut();
	if (gar.beslut)
		for (i = 0; i < D->nb && y < ph - 40; i++)
		{
			const char *why = D->b[i].skal.mall ? T_str(&D->b[i].skal) : "";
			char tx[300];
			strncpy(tx, T_str(&D->b[i].text), sizeof(tx) - 1); tx[sizeof(tx) - 1] = 0;
			if (why[0]) snprintf(rad, sizeof(rad), "%s %s: %s \320 %s", klocka(D->b[i].h), D->b[i].vem, tx, why);
			else snprintf(rad, sizeof(rad), "%s %s: %s", klocka(D->b[i].h), D->b[i].vem, tx);
			stycke(KANT + 8, PANEL_B - 2 * KANT - 12, rad, 0x2a3f7a);
		}
	if (gar.alla)
		for (g = 0; g < 5 && y < ph - 40; g++)
		{
			int forsta = 1;
			for (i = 0; i < NSTAT && y < ph - 40; i++)
			{
				if (STATS[i].g != g || (STATS[i].w < 3 && statv(i, st) <= 0.04)) continue;
				if (forsta) { gruppnamn(oversatt(GRUPPER[g])); forsta = 0; }
				jamfor_rad(i, st, pst);
			}
		}
	s = oversatt("St\212ng");
	w = bredd(s, (int)strlen(s)) + 10;
	knapp(KANT + 4, w, s, PK_GARDAGEN, 0, 0);
	y += 17;
	block_slut(y0);
}

/* informationsrutorna (notice i state.js): det som tog slut, med en sammanfattning – stängs med knappen. Som i
 * hud.js ligger de kvar NOTICE_S (dygnets början NOTICE_DAY_S) och är utfällda de första INFO_OPEN_S sekunderna,
 * sedan bara rubriken (direkt om en incident pågår) – ett klick på rubriken fäller ut den igen. */
#define NOTIS_VISAS 90.0
#define NOTIS_VISAS_DAG 240.0
#define NOTIS_OPPEN 12.0
static long oppnade[NOTIS_MAX];
static int noppnade;
void panel_notis_oppna(long id)
{
	int i;
	for (i = 0; i < noppnade; i++) if (oppnade[i] == id) { oppnade[i] = oppnade[--noppnade]; return; }   /* (igen = fäll ihop) */
	if (noppnade == NOTIS_MAX) { memmove(oppnade, oppnade + 1, sizeof(oppnade[0]) * (NOTIS_MAX - 1)); noppnade--; }
	oppnade[noppnade++] = id;
}
static int oppnad(long id)
{
	int i;
	for (i = 0; i < noppnade; i++) if (oppnade[i] == id) return 1;
	return 0;
}
static void notiserna(int incident)
{
	int i;
	for (i = 0; i < NOTIS_MAX && y < ph - 40; i++)
	{
		const Notis *n = notis_rad(i);
		short y0 = y;
		const char *s;
		short w;
		if (!n) break;
		if (S.t - n->t0 > (n->kind == NOTIS_DAG ? NOTIS_VISAS_DAG : NOTIS_VISAS)) continue;
		if (!oppnad(n->id) && (incident || S.t - n->t0 >= NOTIS_OPPEN))
		{
			/* ihopfälld: rubriken är en knapp som fäller ut den */
			char rad[200];
			snprintf(rad, sizeof(rad), "\xC8 %s", T_str(&n->title));
			titel(rad, 0x008080);
			if (nknappar < PANEL_KNAPPAR)
			{
				Knapp *k = &knappar[nknappar++];
				SetRect(&k->r, KANT, y0, PANEL_B - KANT, y);
				k->handling = PK_NOTIS; k->arg = (int)-n->id; k->g = 0; k->nyckel[0] = 0;
			}
			block_slut(y0);
			continue;
		}
		titel(T_str(&n->title), 0x008080);
		ruta(KANT, y, PANEL_B - KANT, y + 2, 0xc0c0c0);
		stycke(KANT + 4, PANEL_B - 2 * KANT - 8, T_str(&n->text), 0x000000);
		{
			/* teknikerns tidplan i stället för knappen när servicen redan är beställd (svc i hud.js) */
			Text svc;
			int harSvc = n->act == NA_SERVICE && n->actArg >= 0 && n->actArg < HISSAR && servicestatus(&S.elevators[n->actArg], &svc);
			if (harSvc) textrad(&svc, 0x6a4a00);
			knapprad_borja();
			s = oversatt("St\212ng");
			w = bredd(s, (int)strlen(s)) + 10;
			knapp(kx, w, s, PK_NOTIS, (int)n->id, 0); kx += w + 3;
			if (n->car >= 0 || n->floor >= 0)
			{
				const char *v = oversatt(n->car >= 0 ? "Visa hissen" : "Visa v\214ningen");
				w = bredd(v, (int)strlen(v)) + 10;
				knapp(kx, w, v, n->car >= 0 ? PK_VISA_HISS : PK_VISA_VANING, n->car >= 0 ? n->car : n->floor, 0); kx += w + 3;
			}
			if (n->act && !harSvc)
			{
				const char *a = oversatt(n->act == NA_PERSON ? "F\232lj teknikern" : n->act == NA_SERVICE ? "Best\212ll service nu" : "G\214rdagen");
				w = bredd(a, (int)strlen(a)) + 10;
				if (kx + w > PANEL_B - KANT - 4) { y += 16; kx = KANT + 4; }
				knapp(kx, w, a, n->act == NA_PERSON ? PK_PERSON : n->act == NA_SERVICE ? PK_HISS : PK_GARDAGEN_VISA,
					n->act == NA_SERVICE ? (int)n->actArg * 10 + 1 : (int)n->actArg, 0);
				kx += w + 3;
			}
			knapprad_slut();
		}
		block_slut(y0);
	}
}

#define RADIO_N 3
#define RADIO_TYST 25.0
static void radion(void)
{
	short y0 = y;
	int i, n = 0, m;
	const Logg *rad[RADIO_N];
	titel(oversatt("Driftradion"), 0x000080);
	/* de senaste raderna (radioHtml): tre, den nyaste sist; är det tyst sedan RADIO_TYST s är det lugnt på radion */
	for (i = 0; i < LOGG_MAX && n < RADIO_N; i++)
	{
		const Logg *L = logg_rad(i);
		if (!L) break;
		if (logg_radio(L)) rad[n++] = L;
	}
	if (!n || S.t - rad[0]->t > RADIO_TYST) stycke(KANT + 4, PANEL_B - 2 * KANT - 8, oversatt("Lugnt p\214 radion."), 0x404040);
	else for (m = n - 1; m >= 0 && y < ph - RAD; m--)
	{
		const Logg *L = rad[m];
		char s[700];
		if (L->vem[0])
		{
			const char *w = L->skal.mall ? T_str(&L->skal) : "";
			if (w[0]) snprintf(s, sizeof(s), "%s %s: %s \320 %s", klocka(L->h), L->vem, T_str(&L->text), w);
			else snprintf(s, sizeof(s), "%s %s: %s", klocka(L->h), L->vem, T_str(&L->text));
		}
		else snprintf(s, sizeof(s), "%s %s", klocka(L->h), T_str(&L->text));
		{
			/* hissens färgprick, den nyaste markerad och det som är äldre än en minut nedtonat (radioHtml) */
			unsigned long c = L->sort == LOGG_CHIEF ? 0x2a3f7a : 0x7a2033;
			if (S.t - L->t > 60) c = blanda(c, 0xc0c0c0, 0.55);
			if (m == 0) ruta(KANT + 1, y + 2, KANT + 3, y + RAD + 1, 0xffe14d);
			if (L->hiss >= 0 && L->hiss < HISSAR) ruta(KANT + 5, y + 4, KANT + 11, y + 10, hissdata[L->hiss].farg);
			stycke(KANT + 14, PANEL_B - 2 * KANT - 18, s, c);
		}
	}
	{
		/* (ett klick öppnar hela loggen) */
		Knapp *k;
		if (nknappar < PANEL_KNAPPAR) { k = &knappar[nknappar++]; SetRect(&k->r, KANT, y0, PANEL_B - KANT, y); k->handling = PK_VY; k->arg = 2; k->g = 0; k->nyckel[0] = 0; k->tips[0] = 0; tips(k, oversatt("Driftradion:"), oversatt("det senaste som h\212nt. Klicka f\232r hela loggen."), 0); }
	}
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
	short ph0;
	GetGWorld(&gammal, &gd);
	LockPixels(pm);
	SetGWorld(pg, NULL);
	TextFont(kFontIDGeneva); TextSize(9); TextFace(normal);
	SetRect(&r, 0, 0, PANEL_B, ph);
	ruta(0, 0, PANEL_B, ph, 0x008080);   /* (skrivbordet bakom blocken) */
	nknappar = 0; memset(knappar, 0, sizeof(knappar));   /* (tipsen från förra ritningen glöms) */
	y = KANT;
	ph0 = ph;
	{
		/* (fönstret kan vara lägre än skärmen som bilden är gjord för: panelen slutar vid fönstrets underkant) */
		short wh = (short)(((GrafPtr)win)->portRect.bottom - ((GrafPtr)win)->portRect.top);
		if (wh > 100 && wh < ph) ph = wh;
	}
	huvud(L);
	forvarning();
	rundvisningen(L);
	n = kort_bygg(kort, KORT_MAX);
	{
		int larm = 0;
		for (i = 0; i < n; i++) if (kort[i].larm) larm = 1;
		glom_kort(kort, n);
		visadeKort = kort; nvisadeKort = n; visadeInc = larm;
		for (i = 0; i < n && y < ph - 40; i++) kortet(&kort[i], larm);
	}
	{ short fy = y; foljer(L); fokusram(fy, VF_FOLJ); }
	gardagen();
	notiserna(n > 0);   /* (en incident pågår: rutorna är ihopfällda) */
	if (vy) vyn(L);
	else
	{
		int beslut = 0;
		for (i = 0; i < n; i++) if (kort[i].larm || (kort[i].nknapp && strcmp(kort[i].nyckel, "move"))) beslut = 1;   /* (informationsrutorna döljer inte Framkalla) */
		if (!beslut || (visning_fokus() & (VF_FRAMKALLA | VF_STYR)))
		{
			short fy = y;
			framkalla(L); fokusram(fy, VF_FRAMKALLA);
			fy = y; installningar(); fokusram(fy, VF_STYR);
		}
		if (y < ph - 30) radion();
	}
	SetGWorld(gammal, gd);
	SetPort(win);
	RGBForeColor(&svart); RGBBackColor(&vit);
	SetRect(&r, 0, 0, PANEL_B, ph);
	SetRect(&dst, 0, 0, PANEL_B, ph);
	CopyBits((BitMap *)*pm, &((GrafPtr)win)->portBits, &r, &dst, srcCopy, NULL);
	UnlockPixels(pm);
	ph = ph0;
}

/* verktygstipset (showTip i panels.js): en gul ruta under knappen (eller ovanför om det inte får plats) med
 * namnet i fetstil, förklaringen och varför knappen är grå. Ritas direkt i fönstret, ovanpå panelen. */
void panel_tips_rita(WindowPtr win, const Knapp *k)
{
	char rader[12][120];
	int n = 0, i, fet[12];
	short bw = 0, bh, x, yy, maxw = 200, wh;
	const char *s = k->tips;
	Rect r;
	GrafPtr gammal;
	GetPort(&gammal);
	SetPort(win);
	TextFont(kFontIDGeneva); TextSize(9);
	/* raderna: varje del (namn, förklaring, varför) radbryts för sig */
	for (i = 0; *s && n < 12; i++)
	{
		const char *e = strchr(s, '\n');
		int len = e ? (int)(e - s) : (int)strlen(s), start = 0;
		TextFace(i == 0 ? bold : i == 2 ? italic : normal);
		while (start < len && n < 12)
		{
			int slut = start, sista = -1;
			while (slut < len && TextWidth(s, (short)start, (short)(slut - start + 1)) <= maxw) { if (s[slut] == ' ') sista = slut; slut++; }
			if (slut < len && sista > start) slut = sista;
			snprintf(rader[n], sizeof(rader[n]), "%.*s", slut - start, s + start);
			fet[n] = i;
			{ short w = TextWidth(rader[n], 0, (short)strlen(rader[n])); if (w > bw) bw = w; }
			n++;
			start = slut;
			while (start < len && s[start] == ' ') start++;
		}
		s = e ? e + 1 : s + len;
	}
	if (!n) { SetPort(gammal); return; }
	bw += 10; bh = (short)(n * 11 + 6);
	x = (short)((k->r.left + k->r.right) / 2 - bw / 2);
	if (x > PANEL_B - bw - 2) x = (short)(PANEL_B - bw - 2);
	if (x < 2) x = 2;
	wh = (short)(win->portRect.bottom - win->portRect.top);
	yy = (short)(k->r.bottom + 4);
	if (yy + bh > wh - 2) yy = (short)(k->r.top - 4 - bh);
	SetRect(&r, x, yy, x + bw, yy + bh);
	farg(0xffffe1); PaintRect(&r);
	farg(0x000000); FrameRect(&r);
	for (i = 0; i < n; i++)
	{
		TextFace(fet[i] == 0 ? bold : fet[i] == 2 ? italic : normal);
		MoveTo((short)(x + 5), (short)(yy + 12 + i * 11));
		DrawText(rader[i], 0, (short)strlen(rader[i]));
	}
	TextFace(normal);
	SetPort(gammal);
}
const Knapp *panel_klick(Point p)
{
	int i;
	for (i = 0; i < nknappar; i++) if (PtInRect(p, &knappar[i].r)) return &knappar[i];
	return 0;
}
