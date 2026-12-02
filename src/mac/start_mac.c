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
/* "Mer om huset" (intro-more i hud.js): det som inte får plats i den korta rutan */
static const Bit MER[] = {
	{ "Det finns ", 0, 2 },
	{ "inga knappar", 1, 0 },
	{ " p\214 v\214ningarna. Varje person har ett eget m\214l och f\214r en egen hiss. Tankebubblan visar m\214let och hissen.", 0, 0 },
	{ "Hissarna \212r ", 0, 2 },
	{ "zonindelade", 1, 0 },
	{ ": L1\320L2 g\214r i l\214g zon (TB\3205) och H1\320H2 i h\232g zon (6\320T) \320 ", 0, 0 },
	{ "staplade i samma schakt", 1, 0 },
	{ ". Expresshissarna X1\320X2 k\232r E <-> 6 utan stopp, och X1 g\214r \212nda ner till ", 0, 0 },
	{ "tunnelbanan", 1, 0 },
	{ " (TB) \320 d\212r kommer folk i klump varje g\214ng ett t\214g stannar. Den som ska mellan zonerna ", 0, 0 },
	{ "byter hiss", 1, 0 },
	{ " (<->) i entr\216n och i sky lobbyn. Varuhissen V tar st\212dvagnar och paket, och panoramahissen P \214ker utanp\214 fasaden \320 hela v\212gen fr\214n tunnelbanan upp till taket.", 0, 0 },
	{ "Huset ", 0, 2 },
	{ "lever", 1, 0 },
	{ ": bilar k\232r in i garaget, leveransbilen lastar av vid kajen, de boende sover, jobbar och g\214r p\214 taket, en f\232nsterputsare jobbar sig ned\214t utanf\232r tornet, hund\212gare kommer med raggiga pudlar och g\214r hem med nyklippta, och ibland landar en VIP-helikopter p\214 taket.", 0, 0 },
	{ "Ett ", 0, 2 },
	{ "dygn", 1, 0 },
	{ " {D}", 0, 0 },   /* (tar ungefär … minuter – dygnets längd) */
	{ "Huset sk\232ter sig sj\212lvt.", 1, 2 },
	{ " I ", 0, 0 },
	{ "driftcentralen", 1, 0 },
	{ " p\214 P1 sitter driftchefen (Gun-Britt p\214 dagen, Rune p\214 natten) och tar alla beslut n\212r n\214got h\212nder \320 svajl\212ge i stormen, brandzon, reservkraft, extrafl\212kt, service \320 och s\212ger varf\232r. Textskylten l\212ngst ner i bilden visar vad bevakaren (Ludde, p\214 natten Siv) klipper till n\212r regiss\232ren \212r p\214, och chefens beslut; driftradion st\214r i kontrollpanelen. Vill du best\212mma sj\212lv tar du \232ver beslutet p\214 incidentkortet.", 0, 0 },
	{ "Incidenter", 1, 2 },
	{ " h\212nder av sig sj\212lva: brand, str\232mavbrott, storm och hissfel \320 d\214 kommer en hisstekniker och lagar. Slitna hissar g\214r oftare s\232nder, och utan nattservice f\232ljer slitaget med till n\212sta dygn. N\212r det \212r lugnt v\212ljer du i kontrollpanelen styrlogik, hur ofta incidenter kommer (", 0, 0 },
	{ "slumpen", 1, 0 },
	{ ") och ", 0, 0 },
	{ "framkallar", 1, 0 },
	{ " allt sj\212lv: blixt, flyttdag, VIP, t\214gst\232rning, kyla \311 En g\214ng per dygn kan du f\212lla upp locket \232ver den r\232da knappen ", 0, 0 },
	{ "Murphys lag", 1, 0 },
	{ " \320 d\214 g\214r allt som kan g\214 fel fel, det ena efter det andra.", 0, 0 },
	{ "Vaktm\212staren", 1, 2 },
	{ " Bosse har sin post vid pannrummet p\214 P1 och rycker ut n\212r n\214got g\214r snett i vardagen: n\212r f\232nsterputsarens gondol fastnar p\214 fasaden, n\212r en pudel rymmer fr\214n hundsalongen och \214ker hiss runt huset, och n\212r ett vattenr\232r spricker \320 d\214 springer han ner och st\212nger huvudkranen. P\214 kv\212llen sk\232ter kv\212llsvaktm\212staren det, och p\214 natten rings jouren in.", 0, 0 },
	{ "Bilden visar ", 0, 2 },
	{ "hallen framf\232r hissarna", 1, 0 },
	{ " \320 rummen ligger bakom korridoren, och folk syns n\212r de kommer ut f\232r att v\212nta p\214 hissen. Siffran vid korridoren \212r hur m\214nga som \212r inne.", 0, 0 },
	{ "Klicka p\214 en person", 1, 2 },
	{ " f\232r att f\232lja hen \320 kameran f\232ljer med och panelen visar vart hen ska och varf\232r, \212ven n\212r hen \212r inne i rummen. ", 0, 0 },
	{ "Klicka p\214 en korridor", 1, 0 },
	{ " f\232r att f\232lja n\214gon som \212r d\212rinne, ", 0, 0 },
	{ "p\214 en hiss", 1, 0 },
	{ " f\232r dess plan och last, och ", 0, 0 },
	{ "p\214 en v\214ning", 1, 0 },
	{ " f\232r att framkalla n\214got d\212r.", 0, 0 },
	{ "Scrolla", 1, 2 },
	{ " med mushjulet eller piltangenterna", 0, 0 }, { " {S}", 0, 0 },
	{ "Register , logg , inst\212llningar och dagens resultat ligger l\212ngst ner i kontrollpanelen.", 0, 2 },
};
#define NMER (sizeof(MER) / sizeof(MER[0]))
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
	if (!strcmp(s, " {D}"))
	{
		/* dygnets längd i minuter (dayLength i config.js): fasernas verkliga sekunder */
		const Tempo *tp = &tempon[tempo_nu()];
		double sek = 0;
		int i;
		Text t;
		for (i = 0; i < tp->n; i++) sek += (tp->fas[i].to - tp->fas[i].from) * 3600 / tp->fas[i].scale;
		t = Tx("tar ungef\212r {0} minuter \320 stapeln \232verst i kontrollpanelen visar var i dygnet vi \212r och dagens incidenter. Trafiken f\232ljer dygnet \320 rusning p\214 morgonen, lunch, hemg\214ng (de f\214r mest tid) \320 och p\214 natten \212r det bara v\212ktare, st\212dare och nattugglor. Vissa v\214ningar st\212nger (caf\216et, banken \311).", taltext(jsround(sek / 60)));
		snprintf(ut, max, " %s", T_str(&t));
		return;
	}
	if (!strcmp(s, " {S}"))
	{
		Text t = Tx("{0} \320 d\214 kopplas kameran loss, och regiss\232ren tar den igen n\212r du har l\214tit bli en stund. Slutar du f\232lja n\214gon tar regiss\232ren \232ver direkt.", "");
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
static short brodtext(const Rect *r, int rita, const Bit *bitar, int nbitar)
{
	short x = r->left, y = r->top, rh = 12, i;
	char t[900];
	for (i = 0; i < (short)nbitar; i++)
	{
		const Bit *b = &bitar[i];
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
void (*start_rita_om)(void);
int start_valkomst(WindowPtr win, int hjalp, const char *guide)
{
	Rect w = win->portRect, kort, titel, text, kor, tur, mer;
	short bredd, hojd, botten;
	EventRecord ev;
	char tit[60], turtext[120], knapptext[60];
	const char *gk = oversatt(hjalp ? "TILLBAKA" : "K\205R!"), *mt = oversatt("Mer om huset");
	int svar = -1, merOppen = 0;
	for (;;)
	{
		const Bit *bitar = merOppen ? MER : TEXT;
		int nbitar = merOppen ? (int)NMER : (int)NTEXT;
		SetPort(win);
		TextFont(kFontIDGeneva); TextSize(9);
		bredd = merOppen ? 600 : 430;
		if (bredd > w.right - w.left - 16) bredd = (short)(w.right - w.left - 16);
		snprintf(tit, sizeof(tit), "TORNET%s", hjalp ? oversatt(" \341 HJ\200LP") : "");
		/* mät texten först, så att rutan blir lagom hög */
		SetRect(&text, 0, 0, bredd - 28, 0);
		botten = brodtext(&text, 0, bitar, nbitar);
		hojd = (short)(botten + 22 + 18 + (hjalp && !merOppen ? 34 : 0) + 34);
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
		botten = brodtext(&text, 1, bitar, nbitar);
		SetRect(&tur, 0, 0, 0, 0);
		if (hjalp && !merOppen)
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
		/* "Mer om huset" (details i hud.js): byter till den längre texten och tillbaka */
		SetRect(&mer, (short)(kort.left + 14), (short)(kort.bottom - 28), (short)(kort.left + 14 + TextWidth(mt, 0, (short)strlen(mt)) + 24), (short)(kort.bottom - 12));
		ruta(&mer, merOppen ? 0xd8d8d8 : 0xc0c0c0);
		farg(merOppen ? 0x808080 : 0xffffff); MoveTo(mer.left, (short)(mer.bottom - 1)); LineTo(mer.left, mer.top); LineTo((short)(mer.right - 1), mer.top);
		farg(merOppen ? 0xffffff : 0x404040); MoveTo((short)(mer.left + 1), (short)(mer.bottom - 1)); LineTo((short)(mer.right - 1), (short)(mer.bottom - 1)); LineTo((short)(mer.right - 1), (short)(mer.top + 1));
		farg(0x000000); MoveTo((short)(mer.left + 6), (short)(mer.bottom - 4)); DrawText(merOppen ? "-" : "+", 0, 1);
		MoveTo((short)(mer.left + 16), (short)(mer.bottom - 4)); DrawText(mt, 0, (short)strlen(mt));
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
				else if (hjalp && !merOppen && PtInRect(p, &tur)) svar = 1;
				else if (PtInRect(p, &mer)) svar = 2;
			}
			else if (ev.what == updateEvt) { BeginUpdate((WindowPtr)ev.message); EndUpdate((WindowPtr)ev.message); }
		}
		if (svar != 2) break;
		/* växla: spelet bakom ritas om först, så att den förra rutan inte blir kvar */
		svar = -1; merOppen = !merOppen;
		if (start_rita_om) start_rita_om();
	}
	farg(0x000000);
	InvalRect(&win->portRect);
	return svar;
}
