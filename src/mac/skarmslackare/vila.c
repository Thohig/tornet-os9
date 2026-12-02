/*
 * Tornet vila: Tornet som skärmsläckare (docs/skarmslackare.md).
 *
 * Samma simulering, ritning och regissör som Tornet, men ett tunnare skal än main.c: hela skärmen utan menyrad,
 * panel och markör, och regissören har alltid kameran (biografläget). Programmet startas av Tornet vakt (eller för hand)
 * och avslutar sig vid Apple-händelsen quit, ett musklick, en tangent, när musen flyttas eller när en annan process
 * tar över. Inget ljud.
 *
 * Bilden ritas som i main.c: bakgrunden (huset) och bildrutan (bakgrunden plus det som rör sig) i två offscreen-
 * GWorlds, och bara raderna som syns kopieras till skärmen. Är skärmen smalare än bilden skärs den till höger (som
 * fönstret i Tornet), är den bredare blir det svarta kanter.
 *
 * Loggen skrivs till "Tornet vila log" i Preferences.
 */
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Windows.h>
#include <Menus.h>
#include <Fonts.h>
#include <Events.h>
#include <TextEdit.h>
#include <Dialogs.h>
#include <AppleEvents.h>
#include <Files.h>
#include <Folders.h>
#include <Gestalt.h>
#include <ToolUtils.h>
#include <Timer.h>
#include <Sound.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

#include "rita.h"
#include "karna/karna.h"
#include "regi.h"
#include "../kopiera.h"

#define NADA 1.0      /* sekunder i början då klick och tangenter inte räknas (dubbelklicket som startade) */
#define MUSGRANS 6    /* så många punkter får musen flytta sig innan programmet avslutas */

static WindowPtr win;
static GWorldPtr bakgrund, ram;
static int klar;
static short skala = 2;
static short rulla;          /* översta synliga raden i bilden */
static short vx, vy;         /* var bilden börjar på skärmen (svarta kanter när skärmen är bredare) */
static short bredd, hojd;    /* skärmens storlek i punkter */

static double acc, anim, ram_dt;
static int ljus = -1;

static long bilder, steg;
static double matt0, ritsek, simsek;

/* ------------------------------------------------------------------ */
/* logg: Preferences:Tornet vila log                                   */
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
	err = FSMakeFSSpec(vref, dir, "\pTornet vila log", &spec);
	if (err == fnfErr) FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	else if (err != noErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	if (GetEOF(ref, &eof) == noErr) SetFPos(ref, fsFromStart, eof);
	n = len;
	FSWrite(ref, &n, rad);
	FSClose(ref);
	FlushVol(NULL, vref);
}

static double sekunder(void)
{
	UnsignedWide us;
	Microseconds(&us);
	return (us.hi * 4294967296.0 + us.lo) / 1e6;
}

/* ------------------------------------------------------------------ */
/* bilden                                                              */
/* ------------------------------------------------------------------ */

static void yta_av(GWorldPtr g, Rityta *y, int cy, int h)
{
	PixMapHandle pm = GetGWorldPixMap(g);
	y->radbyte = (**pm).rowBytes & 0x3FFF;
	y->pix = (unsigned short *)(GetPixBaseAddr(pm) + (long)cy * y->radbyte);
	y->cy = cy; y->h = h;
}

/* nattsteget (som nightStep i JS, och main.c): bakgrunden ritas om när det ändras */
static int nattsteg(double h)
{
	double n;
	h = fmod(fmod(h, 24) + 24, 24);
	n = h < 6.6 ? 1 : h < 7.6 ? 7.6 - h : h > 19 ? ((h - 19) / 0.8 < 1 ? (h - 19) / 0.8 : 1) : 0;
	return (int)floor(n * 32 + 0.5);
}

static void rita_bakgrunden(void)
{
	PixMapHandle pm = GetGWorldPixMap(bakgrund);
	Rityta yta;
	LockPixels(pm);
	yta_av(bakgrund, &yta, 0, BILD_H);
	rita_huset(&yta, (float)hour());
	UnlockPixels(pm);
	ljus = nattsteg(hour());
}

static short synliga_rader(void)
{
	short h = (short)((hojd - vy + skala - 1) / skala);
	return h > BILD_H ? BILD_H : h;
}

static void visa(void)
{
	PixMapHandle pb = GetGWorldPixMap(bakgrund), pr = GetGWorldPixMap(ram);
	RGBColor svart = { 0, 0, 0 }, vit = { 0xFFFF, 0xFFFF, 0xFFFF };
	Rect src, dst;
	short b = (short)((bredd - vx) / skala), h = synliga_rader(), r;
	Rityta ry, rb;
	double t0 = sekunder();

	if (b > BILD_B) b = BILD_B;
	rita_synlig = b;
	if (rulla + h > BILD_H) h = BILD_H - rulla;
	LockPixels(pb);
	LockPixels(pr);
	yta_av(bakgrund, &rb, rulla, h);
	yta_av(ram, &ry, rulla, h);
	for (r = 0; r < h; r++)
		memcpy((char *)ry.pix + (long)r * ry.radbyte, (char *)rb.pix + (long)r * rb.radbyte, BILD_B * 2);
	rita_liv(&ry, anim, ram_dt, -1, -1);
	ram_dt = 0;

	SetRect(&src, 0, rulla, b, rulla + h);
	SetRect(&dst, vx, vy, vx + b * skala, vy + h * skala);
	SetPort(win);
	RGBForeColor(&svart);
	RGBBackColor(&vit);
	kopiera_till_fonstret(pr, &src, win, &dst);   /* (via skärmens färgdjup, kopiera.c) */
	UnlockPixels(pr);
	UnlockPixels(pb);
	bilder++;
	ritsek += sekunder() - t0;
}

/* allt svart (vid starten och när skärmen har kanter) */
static void svart_skarm(void)
{
	RGBColor svart = { 0, 0, 0 };
	SetPort(win);
	RGBForeColor(&svart);
	PaintRect(&win->portRect);
}

/* ------------------------------------------------------------------ */
/* simuleringen och kameran                                            */
/* ------------------------------------------------------------------ */

static void framat(double dt)
{
	double t0 = sekunder();
	acc += dt;
	if (acc > 2) acc = 2;
	while (acc >= DT)
	{
		step(DT);
		acc -= DT;
		steg++;
	}
	simsek += sekunder() - t0;
}

/* regissören har alltid kameran (som main.c:s kameran() med regi_aktiv) */
static void kameran(double dt)
{
	double y, top, bot;
	short mal, nu;
	const Tagning *t0 = regi_tagning(), *t1;
	regi_tick(dt, 0);
	t1 = regi_tagning();
	if (!regi_y(&y)) return;
	top = (rulla + synliga_rader() * 0.3) * PX;
	bot = (rulla + synliga_rader() * 0.7) * PX;
	if (!(t1 && (t1->sort == TG_HISS || regi_klipp())) && y >= top && y <= bot) return;
	(void)t0;
	mal = (short)(y / PX - synliga_rader() / 2);
	if (mal > BILD_H - synliga_rader()) mal = BILD_H - synliga_rader();
	if (mal < 0) mal = 0;
	nu = (short)(rulla + (mal - rulla) * 0.2);
	if (nu == rulla && mal != rulla) nu += mal > rulla ? 1 : -1;
	rulla = nu;
}

/* ------------------------------------------------------------------ */
/* Apple-händelser                                                     */
/* ------------------------------------------------------------------ */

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

static int ny_gworld(GWorldPtr *g)
{
	Rect r;
	QDErr qerr;
	SetRect(&r, 0, 0, BILD_B, BILD_H);
	qerr = NewGWorld(g, 16, &r, NULL, NULL, 0);
	if (qerr != noErr) qerr = NewGWorld(g, 16, &r, NULL, NULL, useTempMem);
	if (qerr != noErr) logga("NewGWorld misslyckades: %d", qerr);
	return qerr == noErr;
}

/* dygnet börjar kl 06; spola fram till ett slumpat klockslag mellan 8 och 18, högst 2 sekunder */
static void spola(unsigned long fro)
{
	double mal = 8 + (fro % 1000) / 100.0, t0 = sekunder();
	while (hour() < mal && sekunder() - t0 < 2) step(DT);
	logga("spolade till kl %.2f (m\x8Al %.2f) p\x8C %.0f ms", hour(), mal, (sekunder() - t0) * 1000);
}

int main(void)
{
	Rect skarm;
	EventRecord ev;
	long sysv = 0;
	short djup;
	double forra, start;
	Point mus0, mus;
	int mus_satt = 0;
	unsigned long sek;
	const char *varfor = "";

	InitGraf(&qd.thePort);
	InitFonts();
	InitWindows();
	InitMenus();
	TEInit();
	InitDialogs(NULL);
	FlushEvents(everyEvent, 0);

	Gestalt(gestaltSystemVersion, &sysv);
	skarm = (**GetMainDevice()).gdRect;
	djup = (**(**GetMainDevice()).gdPMap).pixelSize;
	bredd = skarm.right - skarm.left;
	hojd = skarm.bottom - skarm.top;
	logga("=== start (byggd %s %s), Mac OS %lx.%lx.%lx, sk\x8Arm %dx%d i %d bitar",
	      __DATE__, __TIME__, (sysv >> 8) & 0xF, (sysv >> 4) & 0xF, sysv & 0xF, bredd, hojd, djup);
	apple_handelser();

	if (!ny_gworld(&bakgrund) || !ny_gworld(&ram)) { SysBeep(10); return 1; }

	/* skala 2 om nästan hela bildens bredd får plats (1024 punkter: 512 av 552), annars 1 med svarta kanter */
	skala = bredd >= BILD_B * 2 * 9 / 10 ? 2 : 1;
	vx = bredd > BILD_B * skala ? (bredd - BILD_B * skala) / 2 : 0;
	vy = hojd > BILD_H * skala ? (hojd - BILD_H * skala) / 2 : 0;

	HideMenuBar();
	win = NewCWindow(NULL, &skarm, "\pTornet vila", true, plainDBox, (WindowPtr)-1, false, 0);
	HideCursor();
	svart_skarm();

	GetDateTime(&sek);
	sim_mjuk = 1;
	newSimLage(sek % 100000, LAGE_NORMAL);
	logga("dygnet: fr\232 %lu, skala %d, bilden vid (%d, %d)", S.seed, skala, vx, vy);
	spola(sek);
	rita_bakgrunden();
	rulla = (short)((FLOOR_Y(V_LOBBY) - FLOOR_H / 2) / PX - synliga_rader() / 2);
	regi_borja();

	FlushEvents(everyEvent, 0);
	forra = matt0 = start = sekunder();
	while (!klar)
	{
		double nu;
		if (WaitNextEvent(everyEvent, &ev, 0, NULL))
		{
			switch (ev.what)
			{
			case mouseDown:
			case keyDown:
			case autoKey:
				if (sekunder() - start >= NADA) { klar = 1; varfor = ev.what == mouseDown ? "musklick" : "tangent"; }
				break;
			case updateEvt:
				BeginUpdate((WindowPtr)ev.message);
				if ((WindowPtr)ev.message == win) { svart_skarm(); visa(); }
				EndUpdate((WindowPtr)ev.message);
				break;
			case osEvt:
				if (((ev.message >> 24) & 0xFF) == suspendResumeMessage && !(ev.message & resumeFlag)) { klar = 1; varfor = "en annan process"; }
				break;
			case kHighLevelEvent:
				AEProcessAppleEvent(&ev);
				break;
			}
		}
		nu = sekunder();
		/* musen: läget efter NADA sekunder är utgångsläget */
		if (nu - start >= NADA)
		{
			SetPort(win);
			GetMouse(&mus);
			if (!mus_satt) { mus0 = mus; mus_satt = 1; }
			else if (abs(mus.h - mus0.h) > MUSGRANS || abs(mus.v - mus0.v) > MUSGRANS) { klar = 1; varfor = "musen flyttades"; }
		}
		if (nu - forra >= 1.0 / 30)
		{
			double dt = nu - forra, sl;
			forra = nu;
			sl = regi_slowmo(dt, 0);
			framat(dt * sl);
			anim += dt;
			ram_dt += dt * sl;
			if (nattsteg(hour()) != ljus) rita_bakgrunden();
			kameran(dt);
			visa();
		}
		if (nu - matt0 >= 60)
		{
			logga("kl %.2f, %d personer: %.1f bilder/s, %.0f steg/s; ritning %.1f ms och simulering %.1f ms per bild",
			      hour(), S.npeople, bilder / (nu - matt0), steg / (nu - matt0), ritsek * 1000 / (bilder ? bilder : 1), simsek * 1000 / (bilder ? bilder : 1));
			bilder = 0; steg = 0; ritsek = 0; simsek = 0; matt0 = nu;
		}
	}

	logga("slutar: %s", *varfor ? varfor : "quit");
	DisposeWindow(win);
	ShowCursor();
	ShowMenuBar();
	DisposeGWorld(ram);
	DisposeGWorld(bakgrund);
	logga("=== slut");
	return 0;
}
