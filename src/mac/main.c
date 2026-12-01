/*
 * Tornet för Mac OS 9 - steg 0: ett fönster som visar paletten Kontor 95.
 *
 * Bilden ritas i en offscreen-GWorld med 16 bitars färg och kopieras till fönstret med CopyBits.
 * Tornet använder fler än 256 färger och ritar med genomskinlighet, så 8 bitar räcker inte utan
 * en egen färgtabell; det avgörs i steg 1.
 *
 * Loggen skrivs till "Tornet log" i Preferences, en rad i taget, så att mac9 kan hämta den.
 * Text som visas på Macen är Mac Roman: å = \x8C, ä = \x8A, ö = \x9A, Ö = \x85, tankstreck = \xD0.
 */
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Windows.h>
#include <Menus.h>
#include <Devices.h>
#include <Fonts.h>
#include <Events.h>
#include <TextEdit.h>
#include <Dialogs.h>
#include <AppleEvents.h>
#include <Files.h>
#include <Folders.h>
#include <Gestalt.h>
#include <ToolUtils.h>
#include <Sound.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "palett.h"

enum { kAppleMenu = 128, kArkivMenu = 129 };
enum { kOm = 1 };
enum { kAvsluta = 1 };

enum { kBredd = 800, kHojd = 540 };

static WindowPtr win;
static GWorldPtr bild;
static int klar;

/* ------------------------------------------------------------------ */
/* logg: Preferences:Tornet log                                        */
/* ------------------------------------------------------------------ */

static void logga(const char *fmt, ...)
{
	char rad[200];
	FSSpec spec;
	short vref, ref;
	long dir, n, eof;
	va_list ap;
	unsigned long sek;
	DateTimeRec dt;
	int len;
	OSErr err;

	GetDateTime(&sek);
	SecondsToDate(sek, &dt);
	len = snprintf(rad, sizeof(rad), "%02d:%02d:%02d ", dt.hour, dt.minute, dt.second);
	va_start(ap, fmt);
	vsnprintf(rad + len, sizeof(rad) - len - 1, fmt, ap);
	va_end(ap);
	len = strlen(rad);
	rad[len++] = '\r';

	if (FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vref, &dir) != noErr) return;
	err = FSMakeFSSpec(vref, dir, "\pTornet log", &spec);
	if (err == fnfErr) FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	else if (err != noErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	if (GetEOF(ref, &eof) == noErr) SetFPos(ref, fsFromStart, eof);
	n = len;
	FSWrite(ref, &n, rad);
	FSClose(ref);
	FlushVol(NULL, vref);
}

/* ------------------------------------------------------------------ */
/* ritverktyg                                                          */
/* ------------------------------------------------------------------ */

static void farg(unsigned long rgb)
{
	RGBColor c;
	c.red = (unsigned short)(((rgb >> 16) & 0xFF) * 257);
	c.green = (unsigned short)(((rgb >> 8) & 0xFF) * 257);
	c.blue = (unsigned short)((rgb & 0xFF) * 257);
	RGBForeColor(&c);
}

static void text(short x, short y, const char *s)
{
	Str255 p;
	size_t n = strlen(s);
	if (n > 255) n = 255;
	p[0] = (unsigned char)n;
	memcpy(p + 1, s, n);
	MoveTo(x, y);
	DrawString(p);
}

/* en färgruta med svart ram */
static void ruta(short x, short y, short w, short h, unsigned long rgb)
{
	Rect r;
	SetRect(&r, x, y, x + w, y + h);
	farg(rgb);
	PaintRect(&r);
	farg(0x000000);
	FrameRect(&r);
}

/* ------------------------------------------------------------------ */
/* bilden                                                              */
/* ------------------------------------------------------------------ */

static void rita_paletten(void)
{
	CGrafPtr gammalPort;
	GDHandle gammalEnhet;
	PixMapHandle pm = GetGWorldPixMap(bild);
	char s[80];
	short i, x, y, rader, per_rad, y0;

	GetGWorld(&gammalPort, &gammalEnhet);
	SetGWorld(bild, NULL);
	LockPixels(pm);

	farg(0xFFFFFF);
	PaintRect(&bild->portRect);

	TextFont(kFontIDGeneva);
	TextSize(12);
	TextFace(bold);
	farg(0x000000);
	text(12, 20, "Tornet " "\xD0" " Kontor 95");
	TextFace(normal);
	TextSize(9);

	/* de namngivna färgerna i fyra spalter */
	rader = (KONTOR95_ANTAL + 3) / 4;
	for (i = 0; i < KONTOR95_ANTAL; i++)
	{
		x = 12 + (i / rader) * 196;
		y = 34 + (i % rader) * 16;
		ruta(x, y, 24, 13, kontor95[i].rgb);
		farg(0x000000);
		if (kontor95[i].alfa < 100)
			snprintf(s, sizeof(s), "%s  %06lX  a=%d%%", kontor95[i].namn, kontor95[i].rgb, kontor95[i].alfa);
		else
			snprintf(s, sizeof(s), "%s  %06lX", kontor95[i].namn, kontor95[i].rgb);
		text(x + 30, y + 10, s);
	}

	/* de övriga färgerna i koden som små rutor */
	y0 = 34 + rader * 16 + 14;
	TextSize(12);
	snprintf(s, sizeof(s), "\x85" "vriga f" "\x8A" "rger i koden: %d   (rgba ritas inte " "\x8A" "n: %d)",
	         OVRIGA_ANTAL, RGBA_ANTAL);
	text(12, y0 + 10, s);
	per_rad = (kBredd - 24) / 18;
	for (i = 0; i < OVRIGA_ANTAL; i++)
		ruta(12 + (i % per_rad) * 18, y0 + 18 + (i / per_rad) * 18, 16, 16, ovriga_farger[i]);

	UnlockPixels(pm);
	SetGWorld(gammalPort, gammalEnhet);
}

/* bilden till fönstret: förgrunden svart och bakgrunden vit före CopyBits, annars färgas bilden */
static void visa(void)
{
	PixMapHandle pm = GetGWorldPixMap(bild);
	Rect r = bild->portRect;
	RGBColor svart = { 0, 0, 0 }, vit = { 0xFFFF, 0xFFFF, 0xFFFF };

	SetPort(win);
	RGBForeColor(&svart);
	RGBBackColor(&vit);
	LockPixels(pm);
	CopyBits((BitMap *)*pm, &((GrafPtr)win)->portBits, &r, &r, srcCopy, NULL);
	UnlockPixels(pm);
}

/* ------------------------------------------------------------------ */
/* menyer och Apple-händelser                                          */
/* ------------------------------------------------------------------ */

static void meny(long val)
{
	short m = HiWord(val), rad = LoWord(val);
	if (m == kAppleMenu)
	{
		if (rad == kOm) { logga("om"); SysBeep(10); }
		else
		{
			Str255 namn;
			GetMenuItemText(GetMenuHandle(kAppleMenu), rad, namn);
			OpenDeskAcc(namn);
		}
	}
	else if (m == kArkivMenu && rad == kAvsluta) klar = 1;
	HiliteMenu(0);
}

static pascal OSErr ae_ok(const AppleEvent *e, AppleEvent *r, long ref) { return noErr; }
static pascal OSErr ae_avsluta(const AppleEvent *e, AppleEvent *r, long ref)
{
	logga("avsluta (Apple-h\x8Andelse)");
	klar = 1;
	return noErr;
}

static void apple_handelser(void)
{
	AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEOpenDocuments, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEPrintDocuments, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, NewAEEventHandlerUPP(ae_avsluta), 0, false);
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(void)
{
	Rect skarm, ram, r;
	EventRecord ev;
	long sysv = 0;
	short djup, w, h;
	QDErr qerr;

	InitGraf(&qd.thePort);
	InitFonts();
	InitWindows();
	InitMenus();
	TEInit();
	InitDialogs(NULL);
	InitCursor();
	FlushEvents(everyEvent, 0);

	Gestalt(gestaltSystemVersion, &sysv);
	skarm = qd.screenBits.bounds;
	djup = (**(**GetMainDevice()).gdPMap).pixelSize;
	logga("=== start (byggd %s %s), Mac OS %lx.%lx.%lx, sk\x8Arm %dx%d i %d bitar",
	      __DATE__, __TIME__, (sysv >> 8) & 0xF, (sysv >> 4) & 0xF, sysv & 0xF,
	      skarm.right - skarm.left, skarm.bottom - skarm.top, djup);
	apple_handelser();

	SetMenuBar(GetNewMBar(128));
	AppendResMenu(GetMenuHandle(kAppleMenu), 'DRVR');
	DrawMenuBar();

	/* fönstret får plats på skärmen även om den är mindre än 800x600 */
	w = kBredd;
	h = kHojd;
	if (w > skarm.right - 16) w = skarm.right - 16;
	if (h > skarm.bottom - 52) h = skarm.bottom - 52;
	SetRect(&ram, 8, 44, 8 + w, 44 + h);
	win = NewCWindow(NULL, &ram, "\pTornet", true, noGrowDocProc, (WindowPtr)-1, true, 0);

	SetRect(&r, 0, 0, kBredd, kHojd);
	qerr = NewGWorld(&bild, 16, &r, NULL, NULL, 0);
	if (qerr != noErr) qerr = NewGWorld(&bild, 16, &r, NULL, NULL, useTempMem);
	if (qerr != noErr)
	{
		logga("NewGWorld misslyckades: %d", qerr);
		SysBeep(10);
		return 1;
	}
	rita_paletten();
	logga("f\x9Anstret %dx%d, paletten ritad: %d namngivna, %d \x9Avriga", w, h, KONTOR95_ANTAL, OVRIGA_ANTAL);

	while (!klar)
	{
		if (WaitNextEvent(everyEvent, &ev, 10, NULL))
		{
			WindowPtr fw;
			switch (ev.what)
			{
			case mouseDown:
				switch (FindWindow(ev.where, &fw))
				{
				case inMenuBar: meny(MenuSelect(ev.where)); break;
				case inSysWindow: SystemClick(&ev, fw); break;
				case inDrag: DragWindow(fw, ev.where, &qd.screenBits.bounds); break;
				case inGoAway: if (TrackGoAway(fw, ev.where)) klar = 1; break;
				case inContent: if (fw != FrontWindow()) SelectWindow(fw); break;
				}
				break;
			case keyDown:
				if (ev.modifiers & cmdKey) meny(MenuKey((char)(ev.message & charCodeMask)));
				break;
			case updateEvt:
				fw = (WindowPtr)ev.message;
				BeginUpdate(fw);
				if (fw == win) visa();
				EndUpdate(fw);
				break;
			case kHighLevelEvent:
				AEProcessAppleEvent(&ev);
				break;
			}
		}
	}

	DisposeGWorld(bild);
	logga("=== slut");
	return 0;
}
