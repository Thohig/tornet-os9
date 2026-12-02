/*
 * Tornet vakt: startar skärmsläckaren Tornet vila när ingen har rört datorn på en stund (docs/skarmslackare-plan.md).
 *
 * Ett bakgrundsprogram (typ 'appe', SIZE onlyBackground) utan fönster och meny. Det dras till Systemmappen, hamnar i
 * Tillägg och startas vid varje start. Var tionde tick tittar det på musens läge, musknappen och tangentbordet
 * (GetKeys), och frågar Power Manager (GetLastActivity) om den svarar. Inställningarna läses ur Preferences:
 * "Tornet vakt prefs" (vaktprefs.c) och läses om när inställningspanelen skickar Apple-händelsen TrnW/prfs.
 * Panelens "Prova" skickar TrnW/prov, och då startar vakten Tornet vila genast.
 *
 * Tornet vila letas upp bredvid vakten och annars genom skrivbordsdatabasen (skaparen TrnV), så den kan ligga var
 * som helst. Tornet vila startas
 *  - när ingen aktivitet har märkts på väntetiden,
 *  - genast när musen har legat en sekund i ett hörn som är satt till "starta nu" (efter att Tornet vila slutat måste
 *    musen först lämna hörnet),
 * men inte när musen ligger i ett hörn satt till "aldrig", när menyraden är dold (helskärmsspel och film), eller när
 * ett program med en skapare i undantagslistan kör (förval QuickTime Player).
 *
 * Dimning (DrawSprocket, DSpContext_FadeGamma på alla skärmar): när väntetiden har gått tonas skärmen ner under två
 * sekunder till den valda mörkerhalten. "Före Tornet" väntar sedan tio sekunder, tonar upp och startar Tornet vila;
 * "i stället för Tornet" stannar mörk. Aktivitet tonar upp genast. Ett "starta nu"-hörn startar Tornet vila utan
 * dimning. (Status/Control med cscGetGamma direkt mot skärmdrivrutinen hängde UTM, docs/egen-skarmslackare.md.)
 *
 * Tornet vila avslutar sig själv vid mus eller tangent. Märker vakten aktivitet medan den fortfarande kör efter
 * två sekunder skickar den aevt/quit (reservavslut).
 *
 * Loggen skrivs till "Tornet vakt log" i Preferences.
 */
#include <Quickdraw.h>
#include <Events.h>
#include <Menus.h>
#include <AppleEvents.h>
#include <Processes.h>
#include <Files.h>
#include <Folders.h>
#include <LowMem.h>
#include <Power.h>
#include <Gestalt.h>
#include <ToolUtils.h>
#include <CodeFragments.h>
#include <DrawSprocket.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

#include "vaktprefs.h"

#define SKAPARE_VILA 'TrnV'
#define SKAPARE_VAKT 'TrnW'
#define HORNZON 3          /* så nära hörnet (punkter) räknas musen som i hörnet */
#define HORN_TID 60        /* ticks i ett "starta nu"-hörn innan Tornet vila startar */
#define RESERV_TID 120     /* ticks med aktivitet medan Tornet vila kör innan vakten skickar quit */
#define TONA_TID 120       /* ticks för att tona ner skärmen */
#define FORE_TID 600       /* ticks i mörker innan Tornet vila startar ("före Tornet") */

static int klar;
static VaktPrefs P;
static int dsp_ok, ljus = 100;   /* DrawSprocket startad; skärmens ljus i procent */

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

static void las_prefs(void)
{
	int ur_fil = vp_las(&P);
	logga("inst\x8Allningar (%s): v\x8Anta %ld s, h\x9Arn %d %d %d %d, %d undantag",
	      ur_fil ? "filen" : "f\x9Arval", P.vanta, P.horn[0], P.horn[1], P.horn[2], P.horn[3], P.nundantag);
}

/* ------------------------------------------------------------------ */
/* processerna                                                         */
/* ------------------------------------------------------------------ */

/* kör ett program med skaparen sk? namnet i namn (Pascal-sträng) om det gör det */
static int kor(OSType sk, Str31 namn)
{
	ProcessSerialNumber psn = { kNoProcess, kNoProcess };
	ProcessInfoRec info;
	while (GetNextProcess(&psn) == noErr)
	{
		memset(&info, 0, sizeof(info));
		info.processInfoLength = sizeof(info);
		info.processName = namn;
		if (GetProcessInformation(&psn, &info) == noErr && info.processSignature == sk) return 1;
	}
	return 0;
}

/* Tornet vila: först bredvid vakten, annars genom skrivbordsdatabasen på startskivan */
static int hitta_vila(FSSpec *vila)
{
	ProcessSerialNumber psn = { 0, kCurrentProcess };
	ProcessInfoRec info;
	FSSpec jag;
	DTPBRec dt;
	Str255 namn;
	short vref, i;
	long dir;

	memset(&info, 0, sizeof(info));
	info.processInfoLength = sizeof(info);
	info.processAppSpec = &jag;
	if (GetProcessInformation(&psn, &info) == noErr &&
	    (FSMakeFSSpec(jag.vRefNum, jag.parID, "\pTornet vila", vila) == noErr ||     /* (namnet i utgåvan) */
	     FSMakeFSSpec(jag.vRefNum, jag.parID, "\pTornetVila", vila) == noErr))       /* (namnet från bygget) */
		return 1;

	if (FindFolder(kOnSystemDisk, kSystemFolderType, kDontCreateFolder, &vref, &dir) != noErr) return 0;
	memset(&dt, 0, sizeof(dt));
	dt.ioVRefNum = vref;
	if (PBDTGetPath(&dt) != noErr) return 0;
	/* (databasen kan ha kvar poster för program som har tagits bort: ta den första som finns) */
	for (i = 1; i <= 32; i++)
	{
		dt.ioNamePtr = namn;
		dt.ioIndex = i;
		dt.ioFileCreator = SKAPARE_VILA;
		if (PBDTGetAPPLSync(&dt) != noErr) return 0;
		if (FSMakeFSSpec(vref, dt.ioAPPLParID, namn, vila) == noErr) return 1;
	}
	return 0;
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

/* reservavslut: aevt/quit till Tornet vila */
static OSErr avsluta_vila(void)
{
	AEAddressDesc adr;
	AppleEvent ae, svar;
	OSType sk = SKAPARE_VILA;
	OSErr err = AECreateDesc(typeApplSignature, &sk, sizeof(sk), &adr);
	if (err != noErr) return err;
	err = AECreateAppleEvent(kCoreEventClass, kAEQuitApplication, &adr, kAutoGenerateReturnID, kAnyTransactionID, &ae);
	AEDisposeDesc(&adr);
	if (err != noErr) return err;
	err = AESend(&ae, &svar, kAENoReply, kAENormalPriority, kAEDefaultTimeout, NULL, NULL);
	AEDisposeDesc(&ae);
	return err;
}

/* ska skärmsläckaren låta bli att starta? Skälet i skal, eller 0 */
static const char *undantag(void)
{
	static char skal[40];
	Str31 namn;
	int i;
	if (!IsMenuBarVisible()) return "menyraden \x8Ar dold";
	for (i = 0; i < P.nundantag; i++)
		if (P.undantag[i] && kor(P.undantag[i], namn))
		{
			snprintf(skal, sizeof(skal), "%.*s k\x9Ar", namn[0], (char *)namn + 1);
			return skal;
		}
	return 0;
}

/* i vilket hörn av huvudskärmen ligger musen (HORN_*), eller -1 */
static int vilket_horn(Point m)
{
	Rect r = (**GetMainDevice()).gdRect;
	int v = m.h < r.left + HORNZON, h = m.h >= r.right - HORNZON, u = m.v < r.top + HORNZON, n = m.v >= r.bottom - HORNZON;
	if (u && v) return HORN_UV;
	if (u && h) return HORN_UH;
	if (n && v) return HORN_NV;
	if (n && h) return HORN_NH;
	return -1;
}

/* skärmens ljus i procent av det vanliga (alla skärmar) */
static void ljusstyrka(int procent)
{
	if (!dsp_ok || procent == ljus) return;
	DSpContext_FadeGamma(NULL, procent, NULL);
	ljus = procent;
}

/* ------------------------------------------------------------------ */
/* Apple-händelser                                                     */
/* ------------------------------------------------------------------ */

static pascal OSErr ae_ok(const AppleEvent *e, AppleEvent *r, long ref) { return noErr; }
static pascal OSErr ae_avsluta(const AppleEvent *e, AppleEvent *r, long ref) { klar = 1; return noErr; }
static pascal OSErr ae_prefs(const AppleEvent *e, AppleEvent *r, long ref) { las_prefs(); return noErr; }
/* "Prova" i inställningspanelen */
static pascal OSErr ae_prova(const AppleEvent *e, AppleEvent *r, long ref)
{
	OSErr err = kor(SKAPARE_VILA, NULL) ? noErr : starta_vila();
	logga("startar Tornet vila (prova i panelen): %d", err);
	return noErr;
}

int main(void)
{
	EventRecord ev;
	unsigned long senast, nu, pm_forra = 0, logg_t, horn_t = 0, aktiv_t = 0, vila_t = 0;
	Point mus, mus0;
	KeyMap tang, tang0;
	ActivityInfo ai;
	long pm = 0;
	int har_pm, vilar = 0, horn = -1, horn_armerat = 1, skickat = 0, aktivitet, dimmar = 0;
	unsigned long dim_t = 0;
	const char *skal, *forra_skal = 0;
	OSErr err;

	AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, NewAEEventHandlerUPP(ae_avsluta), 0, false);
	AEInstallEventHandler(SKAPARE_VAKT, 'prfs', NewAEEventHandlerUPP(ae_prefs), 0, false);
	AEInstallEventHandler(SKAPARE_VAKT, 'prov', NewAEEventHandlerUPP(ae_prova), 0, false);

	Gestalt(gestaltPowerMgrAttr, &pm);
	ai.ActivityType = UsrActivity;
	har_pm = GetLastActivity(&ai) == noErr;
	if (har_pm) pm_forra = ai.ActivityTime;
	logga("=== start (byggd %s %s): Power Manager %s (attr 0x%lx)", __DATE__, __TIME__, har_pm ? "svarar" : "svarar inte", pm);
	las_prefs();
	if ((Ptr)DSpStartup != (Ptr)kUnresolvedCFragSymbolAddress)
	{
		err = DSpStartup();
		dsp_ok = err == noErr;
		logga("DrawSprocket: %d", err);
	}
	else logga("DrawSprocket finns inte: ingen dimning");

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
		aktivitet = mus.h != mus0.h || mus.v != mus0.v || memcmp(tang, tang0, sizeof(KeyMap)) || Button();
		mus0 = mus;
		memcpy(tang0, tang, sizeof(KeyMap));
		if (har_pm)
		{
			ai.ActivityType = UsrActivity;
			if (GetLastActivity(&ai) == noErr && ai.ActivityTime != pm_forra)
			{
				pm_forra = ai.ActivityTime;
				if (ai.ActivityTime <= nu) aktivitet = 1;
			}
		}
		if (aktivitet) senast = nu;

		/* medan Tornet vila kör: bara reservavslutet */
		if (kor(SKAPARE_VILA, NULL))
		{
			if (!vilar) { vilar = 1; skickat = 0; aktiv_t = 0; vila_t = nu; logga("Tornet vila k\x9Ar"); }
			if (dimmar) { dimmar = 0; ljusstyrka(100); }
			/* (aktivitet räknas först när Tornet vila har kört en stund: klicket på Prova är ingen väckning) */
			if (aktivitet && !aktiv_t && nu - vila_t >= RESERV_TID) aktiv_t = nu;
			if (aktiv_t && !skickat && nu - aktiv_t >= RESERV_TID)
			{
				err = avsluta_vila();
				logga("aktivitet men Tornet vila k\x9Ar fortfarande: quit (%d)", err);
				skickat = 1;
			}
			senast = nu;
			continue;
		}
		if (vilar) { vilar = 0; logga("Tornet vila slutade"); senast = nu; horn_armerat = 0; }

		/* dimningen: tona ner, vänta, och sedan Tornet vila ("före") eller stanna mörk ("i stället") */
		if (dimmar)
		{
			unsigned long t = nu - dim_t;
			int mal = 100 - P.dimniva;
			if (aktivitet || P.dimning == DIM_AV)
			{
				ljusstyrka(100);
				dimmar = 0;
				logga("dimningen slutade efter %lu s", t / 60);
				continue;
			}
			ljusstyrka(t < TONA_TID ? 100 - (int)((100 - mal) * (long)t / TONA_TID) : mal);
			if (P.dimning == DIM_FORE && t >= TONA_TID + FORE_TID)
			{
				ljusstyrka(100);
				dimmar = 0;
				err = starta_vila();
				logga("startar Tornet vila (efter dimningen): %d", err);
				senast = nu;
				horn_armerat = 0;
			}
			continue;
		}

		/* heta hörn */
		{
			int h = vilket_horn(mus);
			if (h != horn) { horn = h; horn_t = nu; }
			if (h < 0) horn_armerat = 1;
		}
		if (horn >= 0 && P.horn[horn] == HORN_ALDRIG) senast = nu;

		if (nu - logg_t >= 60 * 60)
		{
			logga("stilla i %lu s (Power Manager: senaste aktivitet f\x9Ar %lu s sedan)", (nu - senast) / 60, har_pm ? (nu - pm_forra) / 60 : 0);
			logg_t = nu;
		}

		skal = 0;
		if (horn >= 0 && P.horn[horn] == HORN_STARTA && horn_armerat && nu - horn_t >= HORN_TID) skal = "h\x9Arnet";
		else if (P.vanta > 0 && nu - senast >= (unsigned long)P.vanta * 60) skal = "v\x8Antetiden";
		if (!skal) { forra_skal = 0; continue; }

		{
			const char *u = undantag();
			if (u)
			{
				if (u != forra_skal) logga("startar inte (%s): %s", skal, u);
				forra_skal = u;
				continue;
			}
		}
		forra_skal = 0;
		if (dsp_ok && P.dimning != DIM_AV && skal[0] == 'v')
		{
			dimmar = 1;
			dim_t = nu;
			logga("dimmar till %d %% (%s, stilla i %lu s)", 100 - P.dimniva, P.dimning == DIM_FORE ? "f\x9Are Tornet" : "i st\x8Allet f\x9Ar Tornet", (nu - senast) / 60);
			continue;
		}
		err = starta_vila();
		logga("startar Tornet vila (%s, stilla i %lu s): %d", skal, (nu - senast) / 60, err);
		senast = nu;
		horn_armerat = 0;
	}
	ljusstyrka(100);
	if (dsp_ok) DSpShutdown();
	logga("=== slut");
	return 0;
}
