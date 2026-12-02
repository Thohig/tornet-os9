/* Skärmsläckarens inställningar: läsa och skriva 'TvPr' 128 i Preferences:"Tornet vakt prefs" (vaktprefs.h). */
#include <Files.h>
#include <Folders.h>
#include <Resources.h>
#include <Script.h>
#include <string.h>

#include "vaktprefs.h"

#define PREFS_NAMN "\pTornet vakt prefs"

void vp_forval(VaktPrefs *p)
{
	memset(p, 0, sizeof(*p));
	p->version = VP_VERSION;
	p->vanta = 300;
	p->dimning = DIM_AV;
	p->dimniva = 30;
	p->nundantag = 1;
	p->undantag[0] = 'TVOD';     /* QuickTime Player */
}

static OSErr prefs_spec(FSSpec *spec)
{
	short vref;
	long dir;
	OSErr err = FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vref, &dir);
	if (err != noErr) return err;
	return FSMakeFSSpec(vref, dir, PREFS_NAMN, spec);
}

int vp_las(VaktPrefs *p)
{
	FSSpec spec;
	short ref, gammal = CurResFile();
	Handle h;
	int ok = 0;

	vp_forval(p);
	if (prefs_spec(&spec) != noErr) return 0;
	ref = FSpOpenResFile(&spec, fsRdPerm);
	if (ref == -1) return 0;
	UseResFile(ref);
	h = Get1Resource('TvPr', 128);
	if (h && GetHandleSize(h) >= (long)sizeof(VaktPrefs) && ((VaktPrefs *)*h)->version == VP_VERSION)
	{
		memcpy(p, *h, sizeof(VaktPrefs));
		if (p->nundantag < 0) p->nundantag = 0;
		if (p->nundantag > VP_UNDANTAG) p->nundantag = VP_UNDANTAG;
		ok = 1;
	}
	CloseResFile(ref);
	UseResFile(gammal);
	return ok;
}

OSErr vp_skriv(const VaktPrefs *p)
{
	FSSpec spec;
	short ref, gammal = CurResFile();
	Handle h;
	OSErr err = prefs_spec(&spec);

	if (err != noErr && err != fnfErr) return err;
	if (err == fnfErr)
	{
		FSpCreateResFile(&spec, 'TrnP', 'pref', smSystemScript);
		if ((err = ResError()) != noErr) return err;
	}
	ref = FSpOpenResFile(&spec, fsRdWrPerm);
	if (ref == -1) return ResError();
	UseResFile(ref);
	h = Get1Resource('TvPr', 128);
	if (h)
	{
		SetHandleSize(h, sizeof(VaktPrefs));
		memcpy(*h, p, sizeof(VaktPrefs));
		ChangedResource(h);
	}
	else
	{
		h = NewHandle(sizeof(VaktPrefs));
		if (!h) { CloseResFile(ref); UseResFile(gammal); return memFullErr; }
		memcpy(*h, p, sizeof(VaktPrefs));
		AddResource(h, 'TvPr', 128, "\p");
	}
	err = ResError();
	WriteResource(h);
	CloseResFile(ref);
	UseResFile(gammal);
	return err;
}
