/*
 * Tornet för Mac OS 9 - steg 1: huset som stillbild, med rullning.
 *
 * Huset ritas en gång av rita.c i en offscreen-GWorld med 16 bitars färg (BILD_B x BILD_H pixlar, en
 * pixel per PX världsenheter som i JS-versionen). Fönstret visar en del av bilden, förstorad 1 eller 2
 * gånger med CopyBits, och rullas med rullningslisten eller tangenterna.
 *
 * Loggen skrivs till "Tornet log" i Preferences, en rad i taget, så att mac9 kan hämta den.
 * Text som visas på Macen är Mac Roman: å = \x8C, ä = \x8A, ö = \x9A, Ö = \x85, tankstreck = \xD0.
 */
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Windows.h>
#include <Controls.h>
#include <ControlDefinitions.h>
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

#include "rita.h"

enum { kAppleMenu = 128, kArkivMenu = 129, kVisaMenu = 130 };
enum { kOm = 1 };
enum { kAvsluta = 1 };
enum { kLiten = 1, kStor = 2 };

enum { kLista = 15 };      /* rullningslistens bredd */
enum { kTimme = 12 };      /* klockslaget i stillbilden */

static WindowPtr win;
static ControlHandle lista;
static GWorldPtr bild;
static int klar;
static short skala = 2;
static short rulla;        /* översta synliga raden i bilden */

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
/* bilden och fönstret                                                 */
/* ------------------------------------------------------------------ */

static void rita_bilden(void)
{
	PixMapHandle pm = GetGWorldPixMap(bild);
	Rityta yta;
	unsigned long t0 = TickCount();

	LockPixels(pm);
	yta.pix = (unsigned short *)GetPixBaseAddr(pm);
	yta.radbyte = (**pm).rowBytes & 0x3FFF;
	rita_huset(&yta, kTimme);
	UnlockPixels(pm);
	logga("huset ritat (%dx%d) p\x8C %ld tick", BILD_B, BILD_H, (long)(TickCount() - t0));
}

/* bildytan i fönstret: allt utom rullningslisten */
static Rect bildytan(void)
{
	Rect r = win->portRect;
	r.right -= kLista - 1;
	return r;
}

/* hur många rader av bilden som syns */
static short synliga_rader(void)
{
	Rect r = bildytan();
	return (short)((r.bottom - r.top + skala - 1) / skala);
}

static void satt_lista(void)
{
	short max = BILD_H - synliga_rader();
	if (max < 0) max = 0;
	if (rulla > max) rulla = max;
	if (rulla < 0) rulla = 0;
	SetControlMaximum(lista, max);
	SetControlValue(lista, rulla);
}

static void placera_lista(void)
{
	Rect r = win->portRect;
	MoveControl(lista, r.right - kLista + 1, -1);
	SizeControl(lista, kLista, r.bottom - r.top - kLista + 3);
	satt_lista();
}

/* bilden till fönstret: förgrunden svart och bakgrunden vit före CopyBits, annars färgas bilden */
static void visa(void)
{
	PixMapHandle pm = GetGWorldPixMap(bild);
	RGBColor svart = { 0, 0, 0 }, vit = { 0xFFFF, 0xFFFF, 0xFFFF };
	RgnHandle gammal = NewRgn();
	Rect yta = bildytan(), src, dst;
	short b = (short)((yta.right - yta.left) / skala), h = synliga_rader();

	if (b > BILD_B) b = BILD_B;
	if (rulla + h > BILD_H) h = BILD_H - rulla;
	SetRect(&src, 0, rulla, b, rulla + h);
	SetRect(&dst, 0, 0, b * skala, h * skala);

	SetPort(win);
	GetClip(gammal);
	ClipRect(&yta);
	RGBForeColor(&svart);
	RGBBackColor(&vit);
	LockPixels(pm);
	CopyBits((BitMap *)*pm, &((GrafPtr)win)->portBits, &src, &dst, srcCopy, NULL);
	UnlockPixels(pm);
	/* utanför bilden (fönstret är bredare eller högre än huset) */
	if (dst.right < yta.right) { Rect r = yta; r.left = dst.right; EraseRect(&r); }
	if (dst.bottom < yta.bottom) { Rect r = yta; r.top = dst.bottom; EraseRect(&r); }
	SetClip(gammal);
	DisposeRgn(gammal);
}

static void rulla_till(short y)
{
	short gammal = rulla;
	rulla = y;
	satt_lista();
	if (rulla != gammal) visa();
}

static pascal void lista_steg(ControlHandle c, short del)
{
	short sida = synliga_rader() - 16;
	switch (del)
	{
	case kControlUpButtonPart: rulla_till(rulla - 8); break;
	case kControlDownButtonPart: rulla_till(rulla + 8); break;
	case kControlPageUpPart: rulla_till(rulla - sida); break;
	case kControlPageDownPart: rulla_till(rulla + sida); break;
	}
}

/* fönstrets storlek för en skala: hela bildens bredd, och så högt som skärmen tillåter */
static void anpassa_fonstret(int ny)
{
	Rect skarm = qd.screenBits.bounds;
	short b = BILD_B * skala + kLista - 1, h = BILD_H * skala;

	if (b > skarm.right - 16) b = skarm.right - 16;
	if (h > skarm.bottom - 52) h = skarm.bottom - 52;
	if (ny)
	{
		Rect ram;
		SetRect(&ram, 8, 44, 8 + b, 44 + h);
		win = NewCWindow(NULL, &ram, "\pTornet", false, documentProc, (WindowPtr)-1, true, 0);
	}
	else SizeWindow(win, b, h, true);
}

static void byt_skala(short s)
{
	MenuHandle m = GetMenuHandle(kVisaMenu);
	short mitt = rulla + synliga_rader() / 2;
	skala = s;
	CheckItem(m, kLiten, skala == 1);
	CheckItem(m, kStor, skala == 2);
	anpassa_fonstret(0);
	rulla = mitt - synliga_rader() / 2;
	placera_lista();
	SetPort(win);
	InvalRect(&win->portRect);
	logga("skala %d", skala);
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
	else if (m == kVisaMenu) byt_skala(rad == kLiten ? 1 : 2);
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
/* händelser                                                           */
/* ------------------------------------------------------------------ */

static void klick(EventRecord *ev)
{
	WindowPtr fw;
	ControlHandle c;
	Point p;
	short del;

	switch (FindWindow(ev->where, &fw))
	{
	case inMenuBar: meny(MenuSelect(ev->where)); break;
	case inSysWindow: SystemClick(ev, fw); break;
	case inDrag: DragWindow(fw, ev->where, &qd.screenBits.bounds); break;
	case inGoAway: if (TrackGoAway(fw, ev->where)) klar = 1; break;
	case inGrow:
	{
		Rect gr;
		long ny;
		SetRect(&gr, 160, 120, BILD_B * skala + kLista, BILD_H * skala + 1);
		ny = GrowWindow(fw, ev->where, &gr);
		if (ny)
		{
			SizeWindow(fw, LoWord(ny), HiWord(ny), true);
			placera_lista();
			SetPort(win);
			InvalRect(&win->portRect);
		}
		break;
	}
	case inContent:
		if (fw != FrontWindow()) { SelectWindow(fw); break; }
		SetPort(win);
		p = ev->where;
		GlobalToLocal(&p);
		del = FindControl(p, win, &c);
		if (c == lista)
		{
			if (del == kControlIndicatorPart)
			{
				TrackControl(c, p, NULL);
				rulla_till(GetControlValue(c));
			}
			else if (del) TrackControl(c, p, NewControlActionUPP(lista_steg));
		}
		break;
	}
}

static void tangent(EventRecord *ev)
{
	char c = (char)(ev->message & charCodeMask);
	short sida = synliga_rader() - 16;
	if (ev->modifiers & cmdKey) { if (ev->what == keyDown) meny(MenuKey(c)); return; }
	switch (c)
	{
	case 0x1E: rulla_till(rulla - 16); break;      /* pil upp */
	case 0x1F: rulla_till(rulla + 16); break;      /* pil ner */
	case 0x0B: rulla_till(rulla - sida); break;    /* Page Up */
	case 0x0C: rulla_till(rulla + sida); break;    /* Page Down */
	case 0x01: rulla_till(0); break;               /* Home */
	case 0x04: rulla_till(BILD_H); break;          /* End */
	}
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(void)
{
	Rect skarm, r;
	EventRecord ev;
	long sysv = 0;
	short djup;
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

	SetRect(&r, 0, 0, BILD_B, BILD_H);
	qerr = NewGWorld(&bild, 16, &r, NULL, NULL, 0);
	if (qerr != noErr) qerr = NewGWorld(&bild, 16, &r, NULL, NULL, useTempMem);
	if (qerr != noErr)
	{
		logga("NewGWorld misslyckades: %d", qerr);
		SysBeep(10);
		return 1;
	}
	rita_bilden();

	/* dubbel storlek om hela bredden får plats på skärmen */
	skala = skarm.right >= BILD_B * 2 + kLista + 16 ? 2 : 1;
	CheckItem(GetMenuHandle(kVisaMenu), kLiten, skala == 1);
	CheckItem(GetMenuHandle(kVisaMenu), kStor, skala == 2);
	anpassa_fonstret(1);
	SetPort(win);
	lista = NewControl(win, &win->portRect, "\p", true, 0, 0, 0, scrollBarProc, 0);
	/* börja vid entrén: gatan en bit under mitten */
	rulla = (GROUND_Y / PX) - synliga_rader() * 2 / 3;
	placera_lista();
	ShowWindow(win);
	logga("f\x9Anstret %dx%d, skala %d, rad %d", win->portRect.right, win->portRect.bottom, skala, rulla);

	while (!klar)
	{
		if (WaitNextEvent(everyEvent, &ev, 10, NULL))
		{
			WindowPtr fw;
			switch (ev.what)
			{
			case mouseDown: klick(&ev); break;
			case keyDown:
			case autoKey: tangent(&ev); break;
			case updateEvt:
				fw = (WindowPtr)ev.message;
				BeginUpdate(fw);
				if (fw == win)
				{
					visa();
					DrawControls(win);
					DrawGrowIcon(win);
				}
				EndUpdate(fw);
				break;
			case activateEvt:
				if ((WindowPtr)ev.message == win)
				{
					HiliteControl(lista, (ev.modifiers & activeFlag) ? 0 : 255);
					DrawGrowIcon(win);
				}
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
