/*
 * Skarmprov: svarar på några frågor i docs/egen-skarmslackare.md och skriver svaren till "Skarmprov log" i
 * Preferences. Inget fönster.
 *
 * 1. Gestalt för Power Manager, Display Manager och DrawSprocket.
 * 2. GetLastActivity(UsrActivity) jämfört med TickCount, och vad UpdateSystemActivity(UsrActivity) gör med den.
 * 3. (sist) Gammatabellen på huvudskärmen: Status(cscGetGamma), sedan Control(cscSetGamma) med halva värdena i 2 s,
 *    sedan tillbaka. Därefter DSpContext_FadeGamma(NULL, 30 %) i 15 s och tillbaka.
 * 4. (före 3) Filerna (namn, typ, skapare) i Kontrollpaneler, Tillägg och Startobjekt, och alla processer med typ.
 */
#include <Quickdraw.h>
#include <Events.h>
#include <AppleEvents.h>
#include <Processes.h>
#include <Files.h>
#include <Folders.h>
#include <Devices.h>
#include <Video.h>
#include <Power.h>
#include <Gestalt.h>
#include <DrawSprocket.h>
#include <CodeFragments.h>
#include <Memory.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static void logga(const char *fmt, ...)
{
	char rad[300];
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
	err = FSMakeFSSpec(vref, dir, "\pSkarmprov log", &spec);
	if (err == fnfErr) FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	else if (err != noErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	if (GetEOF(ref, &eof) == noErr) SetFPos(ref, fsFromStart, eof);
	n = len;
	FSWrite(ref, &n, rad);
	FSClose(ref);
	FlushVol(NULL, vref);
}

static char *fyra(OSType t, char *b)
{
	b[0] = t >> 24; b[1] = t >> 16; b[2] = t >> 8; b[3] = t; b[4] = 0;
	return b;
}

static char *cstr(const unsigned char *p, char *b)
{
	memcpy(b, p + 1, p[0]);
	b[p[0]] = 0;
	return b;
}

/* väntar så många ticks med WaitNextEvent, så att sshd får tid */
static void vanta(long ticks)
{
	EventRecord ev;
	unsigned long slut = TickCount() + ticks;
	while (TickCount() < slut)
		if (WaitNextEvent(highLevelEventMask, &ev, 5, NULL) && ev.what == kHighLevelEvent) AEProcessAppleEvent(&ev);
}

static void lista_mapp(OSType vilken, const char *namn)
{
	short vref;
	long dir;
	CInfoPBRec pb;
	Str255 fn;
	char b1[5], b2[5], s[64];
	short i;

	if (FindFolder(kOnSystemDisk, vilken, kDontCreateFolder, &vref, &dir) != noErr)
	{
		logga("%s: finns inte", namn);
		return;
	}
	logga("--- %s", namn);
	for (i = 1; ; i++)
	{
		memset(&pb, 0, sizeof(pb));
		pb.hFileInfo.ioNamePtr = fn;
		pb.hFileInfo.ioVRefNum = vref;
		pb.hFileInfo.ioDirID = dir;
		pb.hFileInfo.ioFDirIndex = i;
		if (PBGetCatInfoSync(&pb) != noErr) break;
		if (pb.hFileInfo.ioFlAttrib & ioDirMask) logga("  [mapp] %s", cstr(fn, s));
		else logga("  %s  %s  %s", fyra(pb.hFileInfo.ioFlFndrInfo.fdType, b1),
		           fyra(pb.hFileInfo.ioFlFndrInfo.fdCreator, b2), cstr(fn, s));
	}
}

static void lista_processer(void)
{
	ProcessSerialNumber psn = { kNoProcess, kNoProcess };
	ProcessInfoRec info;
	Str255 namn;
	char b1[5], b2[5], s[64];
	logga("--- processer");
	while (GetNextProcess(&psn) == noErr)
	{
		memset(&info, 0, sizeof(info));
		info.processInfoLength = sizeof(info);
		info.processName = namn;
		if (GetProcessInformation(&psn, &info) == noErr)
			logga("  %s  %s  %s  (mode 0x%lx)", fyra(info.processType, b1), fyra(info.processSignature, b2),
			      cstr(namn, s), info.processMode);
	}
}

static void prova_aktivitet(void)
{
	ActivityInfo ai;
	OSErr err;
	unsigned long nu;
	unsigned long sek;

	ai.ActivityType = UsrActivity;
	err = GetLastActivity(&ai);
	nu = TickCount();
	GetDateTime(&sek);
	logga("GetLastActivity(UsrActivity) = %d, tid %lu, TickCount %lu, sekunder sedan 1904 %lu", err,
	      ai.ActivityTime, nu, sek);
	err = UpdateSystemActivity(UsrActivity);
	ai.ActivityType = UsrActivity;
	GetLastActivity(&ai);
	logga("efter UpdateSystemActivity(UsrActivity) = %d: tid %lu, TickCount %lu", err, ai.ActivityTime, TickCount());
	ai.ActivityType = OverallAct;
	err = GetLastActivity(&ai);
	logga("GetLastActivity(OverallAct) = %d, tid %lu", err, ai.ActivityTime);
}

#ifdef RA_GAMMA
static void prova_gamma(void)
{
	GDHandle gd = GetMainDevice();
	short ref = (*gd)->gdRefNum;
	VDGammaRecord rec;
	GammaTblPtr g;
	Ptr kopia;
	long storlek, n, i;
	OSErr err;
	unsigned char *d;
	unsigned short *d16;

	rec.csGTable = NULL;
	err = Status(ref, cscGetGamma, &rec);
	logga("Status(cscGetGamma) = %d, refNum %d, pixelSize %d", err, ref, (*(*gd)->gdPMap)->pixelSize);
	if (err != noErr || !rec.csGTable) return;
	g = (GammaTblPtr)rec.csGTable;
	n = (long)g->gChanCnt * g->gDataCnt;
	storlek = sizeof(GammaTbl) - sizeof(short) + g->gFormulaSize + n * ((g->gDataWidth + 7) / 8);
	logga("gamma: version %d, typ %d, formel %d, kanaler %d, v\x8Arden %d, bredd %d (%ld byte)", g->gVersion,
	      g->gType, g->gFormulaSize, g->gChanCnt, g->gDataCnt, g->gDataWidth, storlek);
	kopia = NewPtr(storlek);
	if (!kopia) return;
	BlockMoveData(g, kopia, storlek);   /* drivrutinens tabell kan ändras när vi sätter en ny */

	/* halva ljusstyrkan */
	{
		Ptr halv = NewPtr(storlek);
		VDGammaRecord ny;
		if (!halv) { DisposePtr(kopia); return; }
		BlockMoveData(kopia, halv, storlek);
		d = (unsigned char *)((GammaTblPtr)halv)->gFormulaData + g->gFormulaSize;
		d16 = (unsigned short *)d;
		for (i = 0; i < n; i++)
			if (g->gDataWidth > 8) d16[i] >>= 1;
			else d[i] >>= 1;
		ny.csGTable = halv;
		err = Control(ref, cscSetGamma, &ny);
		logga("Control(cscSetGamma, halva) = %d", err);
		vanta(120);
		ny.csGTable = kopia;
		err = Control(ref, cscSetGamma, &ny);
		logga("Control(cscSetGamma, tillbaka) = %d", err);
		DisposePtr(halv);
	}
	DisposePtr(kopia);
}

#endif

static void prova_drawsprocket(void)
{
	OSStatus err;
	if ((Ptr)DSpStartup == (Ptr)kUnresolvedCFragSymbolAddress)
	{
		logga("DrawSprocket finns inte");
		return;
	}
	err = DSpStartup();
	logga("DSpStartup = %ld", err);
	if (err != noErr) return;
	err = DSpContext_FadeGamma(NULL, 30, NULL);
	logga("DSpContext_FadeGamma(NULL, 30) = %ld", err);
	vanta(900);   /* 15 s, så att det hinner tas en skärmbild */
	err = DSpContext_FadeGamma(NULL, 100, NULL);
	logga("DSpContext_FadeGamma(NULL, 100) = %ld", err);
	DSpShutdown();
}

static pascal OSErr ae_ok(const AppleEvent *e, AppleEvent *r, long ref) { return noErr; }

int main(void)
{
	long pm = 0, pmv = 0, dm = 0, sysv = 0;
	char b[5];

	InitGraf(&qd.thePort);
	InitCursor();
	AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	vanta(10);

	Gestalt(gestaltSystemVersion, &sysv);
	Gestalt(gestaltPowerMgrAttr, &pm);
	Gestalt(gestaltPowerMgrVers, &pmv);
	Gestalt(gestaltDisplayMgrAttr, &dm);
	logga("=== Skarmprov (byggd %s %s)", __DATE__, __TIME__);
	logga("system 0x%lx, Power Manager attr 0x%lx vers 0x%lx, Display Manager attr 0x%lx", sysv, pm, pmv, dm);
	(void)fyra(0, b);

	prova_aktivitet();
	lista_mapp(kControlPanelFolderType, "Kontrollpaneler");
	lista_mapp(kExtensionFolderType, "Till\x8Agg");
	lista_mapp(kStartupFolderType, "Startobjekt");
	lista_processer();
	/* sist, eftersom Status(cscGetGamma) fick UTM att hänga sig 2026-12-02 */
	prova_drawsprocket();
#ifdef RA_GAMMA
	prova_gamma();   /* hängde UTM i Status(cscGetGamma) */
#endif
	logga("=== slut");
	return 0;
}
