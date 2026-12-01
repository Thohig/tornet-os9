/*
 * Karnprov: kör ett lugnt dygn (frö 101) i C-kärnan och mäter hur lång tid det tar på Mac OS 9.
 * Skriver resultatet och en kontrollsumma till "Karnprov log" i Preferences. Samma kontrollsumma på macOS
 * (tools/karnsumma.c) betyder att dygnet blev exakt likadant på PowerPC.
 * Huvudslingan släpper fram sshd var 300:e steg (WaitNextEvent), och programmet väntar sedan på att avslutas.
 */
#include <Quickdraw.h>
#include <Windows.h>
#include <Fonts.h>
#include <Events.h>
#include <TextEdit.h>
#include <Dialogs.h>
#include <AppleEvents.h>
#include <Files.h>
#include <Folders.h>
#include <Gestalt.h>
#include <Timer.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "karna/karna.h"
#include "karna/summa.h"

static int klar;

static void logga(const char *fmt, ...)
{
	char rad[256];
	FSSpec spec;
	short vref, ref;
	long dir, n, eof;
	va_list ap;
	int len;
	OSErr err;
	va_start(ap, fmt);
	vsnprintf(rad, sizeof(rad) - 1, fmt, ap);
	va_end(ap);
	len = strlen(rad);
	rad[len++] = '\r';
	if (FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vref, &dir) != noErr) return;
	err = FSMakeFSSpec(vref, dir, "\pKarnprov log", &spec);
	if (err == fnfErr) FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	else if (err != noErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	if (GetEOF(ref, &eof) == noErr) SetFPos(ref, fsFromStart, eof);
	n = len;
	FSWrite(ref, &n, rad);
	FSClose(ref);
	FlushVol(NULL, vref);
}

static pascal OSErr ae_ok(const AppleEvent *e, AppleEvent *r, long ref) { return noErr; }
static pascal OSErr ae_avsluta(const AppleEvent *e, AppleEvent *r, long ref) { klar = 1; return noErr; }

static double sekunder(void)
{
	UnsignedWide us;
	Microseconds(&us);
	return (us.hi * 4294967296.0 + us.lo) / 1e6;
}

static void handelser(int vanta)
{
	EventRecord ev;
	if (WaitNextEvent(everyEvent, &ev, vanta, NULL) && ev.what == kHighLevelEvent) AEProcessAppleEvent(&ev);
}

/* ett dygn: farten och kontrollsumman (läge: LAGE_LUGN, LAGE_NORMAL, LAGE_KAOS) */
static void dygn(unsigned long fro, int lage, const char *namn)
{
	long n = 0;
	double t0, t1, ivag = 0, maxsteg = 0;
	char summa[200];
	t0 = sekunder();
	newSimLage(fro, lage);
	logga("--- %s dygn, fr\232 %lu: newSim %.3f s, %d personer", namn, fro, sekunder() - t0, S.npeople);
	t0 = sekunder();
	while (!S.summaryShown && !klar)
	{
		double a = sekunder(), d;
		step(DT);
		d = sekunder() - a;
		if (d > maxsteg) maxsteg = d;
		n++;
		if (n % 300 == 0)
		{
			double b = sekunder();
			handelser(0);
			ivag += sekunder() - b;
		}
		if (n % 6000 == 0) logga("steg %ld, kl %.2f, %d personer, %ld incidenter", n, hour(), S.npeople, S.stats.incidents);
	}
	t1 = sekunder();
	kontrollsumma(summa, sizeof(summa));
	logga("dygnet: %ld steg p\214 %.2f s (%.0f steg/s, %.3f ms per steg, l\212ngsta steget %.2f ms; sshd fick %.2f s)",
	      n, t1 - t0 - ivag, n / (t1 - t0 - ivag), (t1 - t0 - ivag) * 1000 / n, maxsteg * 1000, ivag);
	logga("%ld incidenter; kontrollsumma: %s", S.stats.incidents, summa);
}

int main(void)
{
	long sysv = 0;

	InitGraf(&qd.thePort);
	InitFonts();
	InitWindows();
	InitMenus();
	TEInit();
	InitDialogs(NULL);
	InitCursor();
	FlushEvents(everyEvent, 0);
	AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, NewAEEventHandlerUPP(ae_avsluta), 0, false);

	Gestalt(gestaltSystemVersion, &sysv);
	logga("=== Karnprov (byggd %s %s), Mac OS %lx.%lx.%lx", __DATE__, __TIME__, (sysv >> 8) & 0xF, (sysv >> 4) & 0xF, sysv & 0xF);
	logga("i spelet beh\232vs 30 steg/s i 1x och 60 i 2x");
	dygn(101, LAGE_LUGN, "lugnt");
	if (!klar) dygn(1, LAGE_NORMAL, "normalt");
	if (!klar) dygn(15, LAGE_KAOS, "kaos");
	logga("=== klart");
	while (!klar) handelser(30);
	return 0;
}
