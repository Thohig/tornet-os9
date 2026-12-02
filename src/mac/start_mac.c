/*
 * Starten (start.js): spelarens val sparas mellan gångerna, uppstarten i DOS-svart (bara första gången) och
 * välkomstrutan (första gången, och som Hjälp under spelet). Valen ligger i textfilen "Tornet inställningar" i
 * Preferences, en rad per val (strategi=0 …), bredvid loggen.
 *
 * Välkomstrutans text är samma bitar som i JS-versionen (showIntro i hud.js): texten mellan taggarna, där varje bit
 * översätts för sig ur lang-en.js och den fetstilta biten ritas fet.
 */
#include <Quickdraw.h>
#include <Fonts.h>
#include <Events.h>
#include <Folders.h>
#include <Files.h>
#include <Script.h>
#include <Timer.h>
#include <string.h>
#include <stdio.h>

#include "start_mac.h"
#include "../karna/karna.h"

/* ---------- valen ---------- */
static const unsigned char FILNAMN[] = "\pTornet inst\212llningar";
static const char *const NYCKLAR[VAL_ANTAL] = { "strategi", "slumpen", "chefen", "felknappar", "underhall", "regissoren", "sprak",
	"uppstart", "valkomst", "rundvisning" };

static int fil(FSSpec *spec)
{
	short vref;
	long dir;
	OSErr err;
	if (FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vref, &dir) != noErr) return 0;
	err = FSMakeFSSpec(vref, dir, FILNAMN, spec);
	return err == noErr || err == fnfErr;
}
void val_standard(Val *v)
{
	v->v[VAL_STRATEGI] = STRAT_SMART; v->v[VAL_SLUMPEN] = 2; v->v[VAL_CHEFEN] = 1; v->v[VAL_FELKNAPPAR] = 1; v->v[VAL_UNDERHALL] = 1;
	v->v[VAL_REGI] = 1; v->v[VAL_SPRAK] = 0; v->v[VAL_UPPSTART] = 0; v->v[VAL_VALKOMST] = 0; v->v[VAL_RUNDVISNING] = 0;
}
/* valen från förra gången; det som saknas eller är konstigt får standardvärdet (prefs i start.js) */
void val_las(Val *v)
{
	static const int MAX[VAL_ANTAL] = { 5, 3, 1, 2, 1, 1, 1, 1, 1, 1 };
	FSSpec spec;
	short ref;
	char buf[600];
	long n = sizeof(buf) - 1;
	char *s;
	val_standard(v);
	if (!fil(&spec) || FSpOpenDF(&spec, fsRdPerm, &ref) != noErr) return;
	FSRead(ref, &n, buf);
	FSClose(ref);
	buf[n] = 0;
	for (s = buf; *s; )
	{
		char *slut = s, nyckel[24];
		int tal, i;
		while (*slut && *slut != '\r' && *slut != '\n') slut++;
		if (sscanf(s, "%23[a-z]=%d", nyckel, &tal) == 2)
			for (i = 0; i < VAL_ANTAL; i++) if (!strcmp(nyckel, NYCKLAR[i]) && tal >= 0 && tal <= MAX[i]) v->v[i] = tal;
		s = *slut ? slut + 1 : slut;
	}
}
void val_spara(const Val *v)
{
	FSSpec spec;
	short ref;
	char buf[600];
	long n = 0;
	int i;
	OSErr err;
	if (!fil(&spec)) return;
	for (i = 0; i < VAL_ANTAL; i++) n += sprintf(buf + n, "%s=%d\r", NYCKLAR[i], v->v[i]);
	err = FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	if (err != noErr && err != dupFNErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	SetEOF(ref, 0);
	FSWrite(ref, &n, buf);
	FSClose(ref);
}

/* ---------- gemensamt ---------- */
static void farg(unsigned long c)
{
	RGBColor r;
	r.red = (unsigned short)(((c >> 16) & 255) * 257); r.green = (unsigned short)(((c >> 8) & 255) * 257); r.blue = (unsigned short)((c & 255) * 257);
	RGBForeColor(&r);
}
static void ruta(const Rect *r, unsigned long c) { farg(c); PaintRect(r); }
static double sek(void)
{
	UnsignedWide us;
	Microseconds(&us);
	return (us.hi * 4294967296.0 + us.lo) / 1e6;
}
/* vänta en stund och låt sshd och andra program få tid; 1 = spelaren tryckte på en tangent eller klickade */
static int vanta(double s, EventRecord *ev)
{
	double t0 = sek();
	do
	{
		if (WaitNextEvent(everyEvent, ev, 1, NULL) && (ev->what == keyDown || ev->what == mouseDown)) return 1;
	} while (sek() - t0 < s);
	return 0;
}

/* ---------- uppstarten i DOS-svart (boot i start.js) ---------- */
void start_uppstart(WindowPtr win)
{
	char rad[16][80];
	int n = 0, i, k;
	EventRecord ev;
	Rect r = win->portRect;
	FontInfo fi;
	short y;
	snprintf(rad[n++], 80, "%s", "HISS-O-MATIC 3000 BIOS v3.11  (C) Tornet Fastighets AB 1995");
	rad[n++][0] = 0;
	snprintf(rad[n++], 80, "%s", oversatt("Minnestest ......... 640K OK"));
	{
		Text t = Tx("V\214ningar ........... {0} ({1}\320{2})", taltext(V_FLOORS), vaning_et(0), vaning_et(V_FLOORS - 1));
		snprintf(rad[n++], 80, "%s", T_str(&t));
	}
	for (k = 0; k < HISSAR && n < 13; k++)
	{
		char namn[8];
		Text t;
		snprintf(namn, sizeof(namn), "%-3s", hissdata[k].namn);
		t = Tx("Kontrollerar hiss {0} ..... OK", namn);
		snprintf(rad[n++], 80, "%s", T_str(&t));
	}
	snprintf(rad[n++], 80, "%s", oversatt("Laddar KONTOR95.PAL ........ OK"));
	snprintf(rad[n++], 80, "%s", oversatt("Driftchefen ............ p\214 plats"));
	rad[n++][0] = 0;
	snprintf(rad[n++], 80, "%s", oversatt("Startar Hiss-O-Matic 3000_"));
	SetPort(win);
	ruta(&r, 0x000000);
	TextFont(kFontIDMonaco); TextSize(9); TextFace(normal);
	GetFontInfo(&fi);
	{
		const char *s = oversatt("tryck p\214 valfri tangent");
		farg(0x606060);
		MoveTo((short)(r.right - 12 - TextWidth(s, 0, (short)strlen(s))), (short)(r.bottom - 12));
		DrawText(s, 0, (short)strlen(s));
	}
	y = (short)(r.top + 24);
	for (i = 0; i < n; i++)
	{
		farg(0xc0c0c0);
		MoveTo((short)(r.left + 24), y);
		DrawText(rad[i], 0, (short)strlen(rad[i]));
		y += fi.ascent + fi.descent + fi.leading + 2;
		if (vanta(i < 3 ? 0.26 : 0.11, &ev)) goto slut;
	}
	vanta(0.7, &ev);
slut:
	TextFont(kFontIDGeneva); TextSize(9);
	farg(0x000000);
	InvalRect(&win->portRect);
}

/* ---------- välkomstrutan (showIntro i hud.js) ---------- */
/* en bit text: svensk mall (översätts för sig), fet, och om den inleder ett nytt stycke (1) eller en punkt (2) */
typedef struct { const char *sv; char fet, ny; } Bit;
static const Bit TEXT[] = {
	{ "V\212lkommen till ", 0, 1 }, { "Tornet", 1, 0 }, { " \320 \214tta hissar styrda av ", 0, 0 }, { "Hiss-O-Matic 3000", 1, 0 },
	{ "{V}", 0, 0 }, { " ", 0, 0 }, { "Huset sk\232ter sig sj\212lvt:", 1, 0 },
	{ " driftchefen tar besluten och ber\212ttar varf\232r, och regiss\232ren klipper bilden till det som h\212nder. Luta dig tillbaka och titta.", 0, 0 },
	{ "Klicka", 1, 2 }, { " p\214 en person, en hiss eller en v\214ning f\232r att f\232lja den \320 allt om den syns i kontrollpanelen till v\212nster.", 0, 0 },
	{ "Kontrollpanelen", 1, 2 }, { " anpassar sig efter vad som h\212nder: n\212r det \212r lugnt kan du framkalla incidenter och byta styrlogik, n\212r n\214got h\212nder visar den bara det.", 0, 0 },
	{ "Hissen eller v\214ningen du f\232ljer har egna knappar: framkalla ett hissfel, en brand eller sl\212pp in bes\232kare just d\212r.", 0, 2 },
	{ "Mellanslag", 1, 2 }, { " paus \341 ", 0, 0 }, { "\320", 1, 0 }, { "/", 0, 0 }, { "+", 1, 0 }, { " hastighet \341 ", 0, 0 },
	{ "N", 1, 0 }, { " spola fram natten \341 ", 0, 0 }, { "H", 1, 0 }, { " biografl\212ge \341 ", 0, 0 }, { "S", 1, 0 }, { " styrlogik \341 ", 0, 0 },
	{ "T", 1, 0 }, { " namnbrickor \341 ", 0, 0 }, { "F", 1, 0 }, { " koppla loss/p\214 kameran \341 ", 0, 0 },
	{ "A", 1, 0 }, { " regiss\232r (kameran v\212ljer sj\212lv) \341 ", 0, 0 }, { "Esc", 1, 0 }, { " sluta f\232lja/tillbaka", 0, 0 },
};
#define NTEXT (sizeof(TEXT) / sizeof(TEXT[0]))
/* biten på valt språk, med sina mellanslag kvar (mallarna i tabellen har inga mellanslag runt sig) */
static void bit_text(const Bit *b, char *ut, int max)
{
	char mitt[400];
	const char *s = b->sv, *e;
	int fore = 0, efter = 0, n;
	if (!strcmp(s, "{V}"))
	{
		Text t = Tx(", {0} v\214ningar och en massa folk med br\214ttom.", taltext(V_FLOORS));
		snprintf(ut, max, "%s", T_str(&t));
		return;
	}
	while (s[fore] == ' ') fore++;
	e = s + strlen(s);
	while (e > s + fore && e[-1] == ' ') { e--; efter++; }
	n = (int)(e - (s + fore));
	if (n > (int)sizeof(mitt) - 1) n = sizeof(mitt) - 1;
	memcpy(mitt, s + fore, n); mitt[n] = 0;
	snprintf(ut, max, "%.*s%s%.*s", fore, "    ", oversatt(mitt), efter, "    ");
}
/* ritar (rita = 1) eller mäter texten i rutan r; returnerar underkanten */
static short brodtext(const Rect *r, int rita)
{
	short x = r->left, y = r->top, rh = 12, i;
	char t[600];
	for (i = 0; i < (short)NTEXT; i++)
	{
		const Bit *b = &TEXT[i];
		char *p;
		bit_text(b, t, sizeof(t));
		if (b->ny)
		{
			if (x != r->left || i) { y += rh + (b->ny == 1 ? 6 : 4); }
			x = r->left;
			if (b->ny == 2)
			{
				if (rita) { farg(0x000000); MoveTo(x, y); DrawText("\245", 0, 1); }
				x = (short)(r->left + 10);
			}
		}
		TextFace(b->fet ? bold : normal);
		/* ord för ord, med radbrytning vid rutans kant */
		for (p = t; *p; )
		{
			char *q = p;
			short w;
			while (*q == ' ') q++;
			while (*q && *q != ' ') q++;
			w = TextWidth(p, 0, (short)(q - p));
			if (x + w > r->right && x > r->left + 10)
			{
				y += rh; x = (short)(r->left + 10);
				while (*p == ' ') p++;
				w = TextWidth(p, 0, (short)(q - p));
			}
			if (rita) { farg(0x000000); MoveTo(x, y); DrawText(p, 0, (short)(q - p)); }
			x += w;
			p = q;
		}
	}
	TextFace(normal);
	return y + 4;
}
/* en vanlig text radbruten mellan x0 och x1 med första baslinjen på y */
static void radbryt(const char *s, short x0, short x1, short y)
{
	const char *p = s;
	short x = x0;
	while (*p)
	{
		const char *q = p;
		short w;
		while (*q == ' ') q++;
		while (*q && *q != ' ') q++;
		w = TextWidth(p, 0, (short)(q - p));
		if (x + w > x1 && x > x0) { y += 12; x = x0; while (*p == ' ') p++; w = TextWidth(p, 0, (short)(q - p)); }
		MoveTo(x, y); DrawText(p, 0, (short)(q - p));
		x += w;
		p = q;
	}
}
static void knappen(const Rect *k, const char *s, int pa)
{
	Rect r = *k;
	ruta(&r, pa ? 0xd8d8d8 : 0xc0c0c0);
	farg(0xffffff); MoveTo(r.left, (short)(r.bottom - 1)); LineTo(r.left, r.top); LineTo((short)(r.right - 1), r.top);
	farg(0x404040); MoveTo((short)(r.left + 1), (short)(r.bottom - 1)); LineTo((short)(r.right - 1), (short)(r.bottom - 1)); LineTo((short)(r.right - 1), (short)(r.top + 1));
	farg(0x000000);
	TextFace(bold);
	MoveTo((short)((r.left + r.right - TextWidth(s, 0, (short)strlen(s))) / 2), (short)(r.bottom - 5));
	DrawText(s, 0, (short)strlen(s));
	TextFace(normal);
}
int start_valkomst(WindowPtr win, int hjalp, const char *guide)
{
	Rect w = win->portRect, kort, titel, text, kor, tur;
	short bredd = 430, hojd, botten;
	EventRecord ev;
	char tit[60], turtext[120], knapptext[60];
	const char *gk = oversatt(hjalp ? "TILLBAKA" : "K\205R!");
	int svar = -1;
	SetPort(win);
	TextFont(kFontIDGeneva); TextSize(9);
	snprintf(tit, sizeof(tit), "TORNET%s", hjalp ? oversatt(" \341 HJ\200LP") : "");
	/* mät texten först, så att rutan blir lagom hög */
	SetRect(&text, 0, 0, bredd - 28, 0);
	botten = brodtext(&text, 0);
	hojd = (short)(botten + 22 + 18 + (hjalp ? 34 : 0) + 34);
	SetRect(&kort, (short)((w.left + w.right - bredd) / 2), (short)((w.top + w.bottom - hojd) / 2), 0, 0);
	if (kort.top < w.top + 8) kort.top = (short)(w.top + 8);
	kort.right = (short)(kort.left + bredd); kort.bottom = (short)(kort.top + hojd);
	{
		Rect skugga = kort;
		OffsetRect(&skugga, 3, 3);
		ruta(&skugga, 0x404040);
	}
	ruta(&kort, 0xc0c0c0);
	farg(0xffffff); MoveTo(kort.left, (short)(kort.bottom - 1)); LineTo(kort.left, kort.top); LineTo((short)(kort.right - 1), kort.top);
	farg(0x404040); MoveTo((short)(kort.left + 1), (short)(kort.bottom - 1)); LineTo((short)(kort.right - 1), (short)(kort.bottom - 1)); LineTo((short)(kort.right - 1), (short)(kort.top + 1));
	SetRect(&titel, (short)(kort.left + 3), (short)(kort.top + 3), (short)(kort.right - 3), (short)(kort.top + 19));
	ruta(&titel, 0x000080);
	farg(0xffffff); TextFace(bold);
	MoveTo((short)(titel.left + 6), (short)(titel.bottom - 4)); DrawText(tit, 0, (short)strlen(tit));
	TextFace(normal);
	SetRect(&text, (short)(kort.left + 14), (short)(titel.bottom + 16), (short)(kort.right - 14), 0);
	botten = brodtext(&text, 1);
	if (hjalp)
	{
		Text a = Tx("BE {0} VISA RUNT", guide), b = Tx("Ny i huset? {0} visar dig runt och ber\212ttar vad du ser.", guide);
		char stor[60];
		int i;
		snprintf(stor, sizeof(stor), "%s", T_str(&a));
		for (i = 0; stor[i]; i++) if (stor[i] >= 'a' && stor[i] <= 'z') stor[i] = (char)(stor[i] - 32);
		snprintf(knapptext, sizeof(knapptext), "%s", stor);
		snprintf(turtext, sizeof(turtext), "%s", T_str(&b));
		SetRect(&tur, (short)(kort.left + 14), (short)(botten + 8), (short)(kort.left + 14 + TextWidth(knapptext, 0, (short)strlen(knapptext)) + 24), (short)(botten + 28));
		knappen(&tur, knapptext, 0);
		farg(0x000000); radbryt(turtext, (short)(tur.right + 8), (short)(kort.right - 14), (short)(tur.top + 9));
		botten = tur.bottom;
	}
	SetRect(&kor, (short)((kort.left + kort.right) / 2 - 50), (short)(kort.bottom - 30), (short)((kort.left + kort.right) / 2 + 50), (short)(kort.bottom - 10));
	knappen(&kor, gk, 1);
	/* KÖR!/TILLBAKA med Enter, mellanslag, Esc eller ett klick på knappen */
	while (svar < 0)
	{
		if (!WaitNextEvent(everyEvent, &ev, 2, NULL)) continue;
		if (ev.what == keyDown)
		{
			char c = (char)(ev.message & charCodeMask);
			if (c == '\r' || c == 3 || c == ' ' || c == 0x1B) svar = 0;
		}
		else if (ev.what == mouseDown)
		{
			Point p = ev.where;
			GlobalToLocal(&p);
			if (PtInRect(p, &kor)) svar = 0;
			else if (hjalp && PtInRect(p, &tur)) svar = 1;
		}
		else if (ev.what == updateEvt) { BeginUpdate((WindowPtr)ev.message); EndUpdate((WindowPtr)ev.message); }
	}
	farg(0x000000);
	InvalRect(&win->portRect);
	return svar;
}
