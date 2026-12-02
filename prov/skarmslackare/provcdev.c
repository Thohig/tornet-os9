/*
 * ProvCdev: en kontrollpanel vars 'cdev' är PowerPC-kod (accelererad resurs, se provcdev.r och
 * docs/egen-skarmslackare.md). Den svarar på frågan om Kontrollpanelen i Mac OS 9 anropar en sådan resurs.
 *
 * Inga globala variabler: tillståndet ligger i handtaget som Kontrollpanelen ger tillbaka i cdevValue.
 * Varje meddelande skrivs till "ProvCdev log" i Preferences (FlushVol efter varje rad).
 */
#include <Quickdraw.h>
#include <Dialogs.h>
#include <Processes.h>
#include <Files.h>
#include <Folders.h>
#include <Memory.h>
#include <Events.h>
#include <Script.h>

typedef struct
{
	long nul;          /* antal nulDev */
	long hit;          /* antal hitDev */
	unsigned long t0;  /* TickCount vid initDev */
} Lage;

static void tal(char *p, int *n, unsigned long v)
{
	char b[12];
	int i = 0;
	do { b[i++] = '0' + v % 10; v /= 10; } while (v && i < 11);
	while (i) p[(*n)++] = b[--i];
}

static void logga(const char *s, unsigned long v)
{
	char rad[80];
	int n = 0;
	FSSpec spec;
	short vref, ref;
	long dir, len, eof;
	OSErr err;

	while (*s && n < 60) rad[n++] = *s++;
	rad[n++] = ' ';
	tal(rad, &n, v);
	rad[n++] = '\r';
	if (FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vref, &dir) != noErr) return;
	err = FSMakeFSSpec(vref, dir, "\pProvCdev log", &spec);
	if (err == fnfErr) FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	else if (err != noErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	if (GetEOF(ref, &eof) == noErr) SetFPos(ref, fsFromStart, eof);
	len = n;
	FSWrite(ref, &len, rad);
	FSClose(ref);
	FlushVol(NULL, vref);
}

static void visa(DialogPtr d, short nr, const char *s, unsigned long v)
{
	Str255 p;
	short typ;
	Handle h;
	Rect r;
	int n = 0;
	char *q = (char *)p + 1;
	while (*s && n < 200) q[n++] = *s++;
	q[n++] = ' ';
	tal(q, &n, v);
	p[0] = n;
	GetDialogItem(d, nr, &typ, &h, &r);
	if (h) SetDialogItemText(h, p);
}

pascal long ProvCdev(short message, short item, short numItems, short cPanelID, EventRecord *ev, long cdevValue,
                     DialogPtr dlg)
{
	Lage **h = (Lage **)cdevValue;

	switch (message)
	{
	case macDev:
		logga("macDev", 0);
		return 1;
	case initDev:
		h = (Lage **)NewHandleClear(sizeof(Lage));
		if (!h) return cdevMemErr;
		(*h)->t0 = TickCount();
		logga("initDev numItems", numItems);
		visa(dlg, numItems + 1, "PowerPC-koden k\x9Ar, numItems", numItems);
		return (long)h;
	case hitDev:
		if (cdevValue == cdevUnset || !h) return cdevValue;
		(*h)->hit++;
		logga("hitDev item", item - numItems);
		visa(dlg, numItems + 1, "hitDev nr", (*h)->hit);
		return cdevValue;
	case nulDev:
		if (cdevValue == cdevUnset || !h) return cdevValue;
		(*h)->nul++;
		if ((*h)->nul % 60 == 0)
		{
			logga("nulDev antal", (*h)->nul);
			visa(dlg, numItems + 1, "nulDev, sekunder sedan initDev:", (TickCount() - (*h)->t0) / 60);
		}
		return cdevValue;
	case closeDev:
		if (cdevValue != cdevUnset && h)
		{
			logga("closeDev efter nulDev", (*h)->nul);
			DisposeHandle((Handle)h);
		}
		return 0;
	}
	return cdevValue;
}
