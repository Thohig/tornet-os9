/*
 * Tornet vakt: inställningspanelen för skärmsläckaren (docs/skarmslackare-plan.md, steg 3).
 *
 * Ett vanligt program av typen 'APPC' som ligger i Kontrollpaneler, som Mac OS 9:s egna kontrollpaneler. Ett fönster
 * (DLOG 128 i vaktpanel.r) med väntetiden, de fyra heta hörnen och dimningen. Varje ändring sparas genast i
 * Preferences:"Tornet vakt prefs" (vaktprefs.c), och vakten får Apple-händelsen TrnW/prfs så att den läser om filen.
 * "Prova" ber vakten starta Tornet vila (TrnW/prov), "Starta vakten" startar vakten om den inte går.
 */
#include <Quickdraw.h>
#include <Windows.h>
#include <Menus.h>
#include <Dialogs.h>
#include <Controls.h>
#include <Fonts.h>
#include <TextEdit.h>
#include <Events.h>
#include <AppleEvents.h>
#include <Appearance.h>
#include <Processes.h>
#include <Files.h>
#include <Folders.h>
#include <Devices.h>
#include <ToolUtils.h>
#include <Sound.h>
#include <string.h>

#include "vaktprefs.h"

#define SKAPARE_VAKT 'TrnW'
#define SKAPARE_VILA 'TrnV'

enum { kAppleMenu = 128, kArkivMenu = 129 };
enum { kOm = 1 };
enum { kStang = 1, kAvsluta = 2 };

/* rutorna i DITL 128 */
enum { R_PROVA = 1, R_STARTA, R_VANTA, R_HORNRUBRIK, R_UV, R_UH, R_NV, R_NH, R_DIMNING, R_NIVA, R_STATUS, R_TIPS };

static const long VANTOR[7] = { 60, 120, 300, 600, 900, 1800, 0 };   /* MENU 200 */

static DialogPtr dlg;
static VaktPrefs P;
static int klar, vakt_gick = -1;

static ControlHandle kontroll(short ruta)
{
	short typ;
	Handle h;
	Rect r;
	GetDialogItem(dlg, ruta, &typ, &h, &r);
	return (ControlHandle)h;
}

/* kör ett program med skaparen sk? */
static int kor(OSType sk)
{
	ProcessSerialNumber psn = { kNoProcess, kNoProcess };
	ProcessInfoRec info;
	while (GetNextProcess(&psn) == noErr)
	{
		memset(&info, 0, sizeof(info));
		info.processInfoLength = sizeof(info);
		if (GetProcessInformation(&psn, &info) == noErr && info.processSignature == sk) return 1;
	}
	return 0;
}

/* ett program med skaparen sk genom skrivbordsdatabasen på startskivan */
static OSErr starta(OSType sk)
{
	DTPBRec dt;
	Str255 namn;
	FSSpec spec;
	LaunchParamBlockRec lp;
	short vref, i;
	long dir;
	OSErr err;

	if ((err = FindFolder(kOnSystemDisk, kSystemFolderType, kDontCreateFolder, &vref, &dir)) != noErr) return err;
	memset(&dt, 0, sizeof(dt));
	dt.ioVRefNum = vref;
	if ((err = PBDTGetPath(&dt)) != noErr) return err;
	/* (databasen kan ha kvar poster för program som har tagits bort: ta den första som finns) */
	for (i = 1; ; i++)
	{
		dt.ioNamePtr = namn;
		dt.ioIndex = i;
		dt.ioFileCreator = sk;
		if ((err = PBDTGetAPPLSync(&dt)) != noErr) return err;
		if (FSMakeFSSpec(vref, dt.ioAPPLParID, namn, &spec) == noErr) break;
		if (i == 32) return fnfErr;
	}
	memset(&lp, 0, sizeof(lp));
	lp.launchBlockID = extendedBlock;
	lp.launchEPBLength = extendedBlockLen;
	lp.launchControlFlags = launchContinue | launchNoFileFlags;
	lp.launchAppSpec = &spec;
	return LaunchApplication(&lp);
}

/* en Apple-händelse TrnW/id till vakten */
static OSErr till_vakten(AEEventID id)
{
	AEAddressDesc adr;
	AppleEvent ae, svar;
	OSType sk = SKAPARE_VAKT;
	OSErr err = AECreateDesc(typeApplSignature, &sk, sizeof(sk), &adr);
	if (err != noErr) return err;
	err = AECreateAppleEvent(SKAPARE_VAKT, id, &adr, kAutoGenerateReturnID, kAnyTransactionID, &ae);
	AEDisposeDesc(&adr);
	if (err != noErr) return err;
	err = AESend(&ae, &svar, kAENoReply, kAENormalPriority, kAEDefaultTimeout, NULL, NULL);
	AEDisposeDesc(&ae);
	return err;
}

/* ------------------------------------------------------------------ */
/* inställningarna och fönstret                                        */
/* ------------------------------------------------------------------ */

static void visa_prefs(void)
{
	short i, b = 0;
	long bast = 0x7FFFFFFF, d;
	for (i = 0; i < 7; i++)
	{
		d = (VANTOR[i] == 0) != (P.vanta == 0) ? 0x7FFFFFFF : VANTOR[i] > P.vanta ? VANTOR[i] - P.vanta : P.vanta - VANTOR[i];
		if (d < bast) { bast = d; b = i; }
	}
	SetControlValue(kontroll(R_VANTA), b + 1);
	for (i = 0; i < 4; i++) SetControlValue(kontroll(R_UV + i), P.horn[i] + 1);
	SetControlValue(kontroll(R_DIMNING), P.dimning + 1);
	SetControlValue(kontroll(R_NIVA), P.dimniva < 10 ? 1 : P.dimniva > 90 ? 9 : P.dimniva / 10);
}

/* läs kontrollerna, spara och säg till vakten */
static void spara(short ruta)
{
	short i;
	OSErr err;
	if (ruta == R_VANTA) P.vanta = VANTOR[GetControlValue(kontroll(R_VANTA)) - 1];
	for (i = 0; i < 4; i++) P.horn[i] = (unsigned char)(GetControlValue(kontroll(R_UV + i)) - 1);
	P.dimning = GetControlValue(kontroll(R_DIMNING)) - 1;
	P.dimniva = GetControlValue(kontroll(R_NIVA)) * 10;
	err = vp_skriv(&P);
	if (err != noErr) { SysBeep(10); return; }
	if (kor(SKAPARE_VAKT)) till_vakten('prfs');
}

/* statusraden och knappen "Starta vakten", när vakten börjar eller slutar gå */
static void status(void)
{
	Handle h;
	short typ;
	Rect r;
	int gar = kor(SKAPARE_VAKT);
	if (gar == vakt_gick) return;
	vakt_gick = gar;
	GetDialogItem(dlg, R_STATUS, &typ, &h, &r);
	SetDialogItemText(h, gar ? "\pVakten g\x8Ar." : "\pVakten g\x8Ar inte.");
	SetPortDialogPort(dlg);
	InvalRect(&r);   /* (texten ritades annars inte om) */
	HiliteControl(kontroll(R_STARTA), gar ? 255 : 0);
}

static void ruta_vald(short ruta)
{
	OSErr err;
	switch (ruta)
	{
	case R_PROVA:
		err = kor(SKAPARE_VAKT) ? till_vakten('prov') : starta(SKAPARE_VILA);
		if (err != noErr) SysBeep(10);
		break;
	case R_STARTA:
		if (starta(SKAPARE_VAKT) != noErr) SysBeep(10);
		break;
	case R_VANTA: case R_UV: case R_UH: case R_NV: case R_NH: case R_DIMNING: case R_NIVA:
		spara(ruta);
		break;
	}
}

/* ------------------------------------------------------------------ */
/* menyer, Apple-händelser och huvudslingan                            */
/* ------------------------------------------------------------------ */

static void meny(long val)
{
	short m = HiWord(val), rad = LoWord(val);
	if (m == kAppleMenu)
	{
		if (rad == kOm) SysBeep(10);
		else
		{
			Str255 namn;
			GetMenuItemText(GetMenuHandle(kAppleMenu), rad, namn);
			OpenDeskAcc(namn);
		}
	}
	else if (m == kArkivMenu && (rad == kStang || rad == kAvsluta)) klar = 1;
	HiliteMenu(0);
}

static pascal OSErr ae_ok(const AppleEvent *e, AppleEvent *r, long ref) { return noErr; }
static pascal OSErr ae_avsluta(const AppleEvent *e, AppleEvent *r, long ref) { klar = 1; return noErr; }

int main(void)
{
	EventRecord ev;
	WindowPtr fw;
	DialogPtr vem;
	short ruta;

	InitGraf(&qd.thePort);
	RegisterAppearanceClient();     /* (före InitMenus, annars ritades Apple-menyn inte) */
	InitFonts();
	InitWindows();
	InitMenus();
	TEInit();
	InitDialogs(NULL);
	InitCursor();
	AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEReopenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEOpenDocuments, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEPrintDocuments, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, NewAEEventHandlerUPP(ae_avsluta), 0, false);

	SetMenuBar(GetNewMBar(128));
	AppendResMenu(GetMenuHandle(kAppleMenu), 'DRVR');
	DrawMenuBar();

	dlg = GetNewDialog(128, NULL, (WindowPtr)-1);
	if (!dlg) { SysBeep(10); return 1; }
	vp_las(&P);
	visa_prefs();
	status();
	ShowWindow(GetDialogWindow(dlg));
	SetPortDialogPort(dlg);

	while (!klar)
	{
		if (!WaitNextEvent(everyEvent, &ev, 30, NULL)) { status(); continue; }
		switch (ev.what)
		{
		case mouseDown:
			switch (FindWindow(ev.where, &fw))
			{
			case inMenuBar: meny(MenuSelect(ev.where)); continue;
			case inSysWindow: SystemClick(&ev, fw); continue;
			case inDrag: DragWindow(fw, ev.where, &qd.screenBits.bounds); continue;
			case inGoAway: if (TrackGoAway(fw, ev.where)) klar = 1; continue;
			case inContent: if (fw != FrontWindow()) { SelectWindow(fw); continue; } break;
			}
			break;
		case keyDown:
		case autoKey:
			if (ev.modifiers & cmdKey) { meny(MenuKey((char)(ev.message & charCodeMask))); continue; }
			break;
		case kHighLevelEvent:
			AEProcessAppleEvent(&ev);
			continue;
		}
		if (IsDialogEvent(&ev) && DialogSelect(&ev, &vem, &ruta) && vem == dlg) ruta_vald(ruta);
		status();
	}
	return 0;
}
