/*
 * Tornet vakt: startar skärmsläckaren Tornet vila när ingen har rört datorn på en stund (docs/skarmslackare.md).
 *
 * Ett bakgrundsprogram utan fönster och meny (SIZE: onlyBackground) som läggs i Startobjekt. Det tittar några
 * gånger i sekunden på musens läge, musknappen och tangentbordet (GetKeys), och frågar dessutom Power Manager
 * (GetLastActivity) om den finns. När ingenting har hänt på väntetiden startar det Tornet vila, som ligger i samma
 * mapp som vakten. Tornet vila avslutar sig själv vid mus eller tangent; sedan börjar vakten räkna om.
 *
 * Väntetiden i sekunder läses ur textfilen "Tornet vakt" i Preferences (förval 300). Loggen skrivs till
 * "Tornet vakt log" i Preferences.
 */
#include <Quickdraw.h>
#include <Events.h>
#include <AppleEvents.h>
#include <Processes.h>
#include <Files.h>
#include <Folders.h>
#include <LowMem.h>
#include <Power.h>
#include <Gestalt.h>
#include <ToolUtils.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define SKAPARE_VILA 'TrnV'

static int klar;
static long vanta = 300;     /* sekunder utan aktivitet innan Tornet vila startas */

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
	err = FSMakeFSSpec(vref, dir, "\pTornet vakt log", &spec);
	if (err == fnfErr) FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	else if (err != noErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	if (GetEOF(ref, &eof) == noErr) SetFPos(ref, fsFromStart, eof);
	n = len;
	FSWrite(ref, &n, rad);
	FSClose(ref);
	FlushVol(NULL, vref);
}

/* väntetiden ur Preferences:Tornet vakt (ett tal i sekunder) */
static void las_installning(void)
{
	FSSpec spec;
	short vref, ref;
	long dir, n = 15;
	char s[16];
	if (FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vref, &dir) != noErr) return;
	if (FSMakeFSSpec(vref, dir, "\pTornet vakt", &spec) != noErr) return;
	if (FSpOpenDF(&spec, fsRdPerm, &ref) != noErr) return;
	memset(s, 0, sizeof(s));
	FSRead(ref, &n, s);
	FSClose(ref);
	if (atol(s) >= 5) vanta = atol(s);
}

/* kör Tornet vila just nu? */
static int vila_kor(void)
{
	ProcessSerialNumber psn = { kNoProcess, kNoProcess };
	ProcessInfoRec info;
	while (GetNextProcess(&psn) == noErr)
	{
		memset(&info, 0, sizeof(info));
		info.processInfoLength = sizeof(info);
		if (GetProcessInformation(&psn, &info) == noErr && info.processSignature == SKAPARE_VILA) return 1;
	}
	return 0;
}

/* Tornet vila i samma mapp som vakten */
static int hitta_vila(FSSpec *vila)
{
	ProcessSerialNumber psn = { 0, kCurrentProcess };
	ProcessInfoRec info;
	FSSpec jag;
	memset(&info, 0, sizeof(info));
	info.processInfoLength = sizeof(info);
	info.processAppSpec = &jag;
	if (GetProcessInformation(&psn, &info) != noErr) return 0;
	return FSMakeFSSpec(jag.vRefNum, jag.parID, "\pTornetVila", vila) == noErr;
}

static OSErr starta_vila(void)
{
	FSSpec vila;
	LaunchParamBlockRec lp;
	if (!hitta_vila(&vila)) return fnfErr;
	memset(&lp, 0, sizeof(lp));
	lp.launchBlockID = extendedBlock;
	lp.launchEPBLength = extendedBlockLen;
	lp.launchControlFlags = launchContinue | launchNoFileFlags;
	lp.launchAppSpec = &vila;
	return LaunchApplication(&lp);
}

static pascal OSErr ae_ok(const AppleEvent *e, AppleEvent *r, long ref) { return noErr; }
static pascal OSErr ae_avsluta(const AppleEvent *e, AppleEvent *r, long ref) { klar = 1; return noErr; }

int main(void)
{
	EventRecord ev;
	unsigned long senast, nu, pm_forra = 0, logg_t;
	Point mus, mus0;
	KeyMap tang, tang0;
	ActivityInfo ai;
	long pm = 0;
	int har_pm, vilar = 0;
	OSErr err;

	AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, NewAEEventHandlerUPP(ae_avsluta), 0, false);
	las_installning();

	Gestalt(gestaltPowerMgrAttr, &pm);
	ai.ActivityType = UsrActivity;
	har_pm = GetLastActivity(&ai) == noErr;
	if (har_pm) pm_forra = ai.ActivityTime;
	logga("=== start (byggd %s %s): v\x8Antar %ld s, Power Manager %s (attr 0x%lx)",
	      __DATE__, __TIME__, vanta, har_pm ? "svarar" : "svarar inte", pm);

	senast = logg_t = TickCount();
	mus0 = LMGetMouseLocation();
	GetKeys(tang0);
	while (!klar)
	{
		/* 10 ticks mellan varven: vakten ska inte märkas */
		if (WaitNextEvent(highLevelEventMask, &ev, 10, NULL) && ev.what == kHighLevelEvent) AEProcessAppleEvent(&ev);
		nu = TickCount();
		mus = LMGetMouseLocation();
		GetKeys(tang);
		if (mus.h != mus0.h || mus.v != mus0.v || memcmp(tang, tang0, sizeof(KeyMap)) || Button()) senast = nu;
		mus0 = mus;
		memcpy(tang0, tang, sizeof(KeyMap));
		if (har_pm)
		{
			ai.ActivityType = UsrActivity;
			if (GetLastActivity(&ai) == noErr && ai.ActivityTime != pm_forra)
			{
				pm_forra = ai.ActivityTime;
				if (ai.ActivityTime > senast && ai.ActivityTime <= nu) senast = ai.ActivityTime;
			}
		}

		if (vila_kor())
		{
			if (!vilar) { vilar = 1; logga("Tornet vila k\x9Ar"); }
			senast = nu;
			continue;
		}
		if (vilar) { vilar = 0; logga("Tornet vila slutade"); senast = nu; }

		if (nu - logg_t >= 60 * 60)
		{
			logga("stilla i %lu s (Power Manager: senaste aktivitet f\x9Ar %lu s sedan)",
			      (nu - senast) / 60, har_pm ? (nu - pm_forra) / 60 : 0);
			logg_t = nu;
		}
		if (nu - senast >= (unsigned long)vanta * 60)
		{
			err = starta_vila();
			logga("stilla i %lu s: startar Tornet vila (%d)", (nu - senast) / 60, err);
			senast = nu;
		}
	}
	logga("=== slut");
	return 0;
}
