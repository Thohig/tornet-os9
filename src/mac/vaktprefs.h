/* Skärmsläckarens inställningar (vaktprefs.c): resursen 'TvPr' 128 i Preferences:"Tornet vakt prefs".
 * Delas av vakten (vakt.c) och inställningspanelen. Strukturen börjar med ett versionsnummer så att den kan växa;
 * fälten ligger så att PowerPC inte lägger in någon utfyllnad (tools/vaktprefs.py skriver samma format). */
#ifndef VAKTPREFS_H
#define VAKTPREFS_H

#include <MacTypes.h>

#define VP_VERSION 1
#define VP_UNDANTAG 8

enum { HORN_UV, HORN_UH, HORN_NV, HORN_NH };      /* uppe till vänster, uppe till höger, nere till vänster, nere till höger */
enum { HORN_INGET, HORN_STARTA, HORN_ALDRIG };     /* vad ett hörn gör */
enum { DIM_AV, DIM_FORE, DIM_ISTALLET };           /* dimning (steg 4) */

typedef struct {
	short version;                /* VP_VERSION */
	short reserv1;
	long vanta;                   /* sekunder utan aktivitet innan Tornet vila startar; 0 = aldrig */
	unsigned char horn[4];        /* HORN_* per hörn */
	short dimning;                /* DIM_* */
	short dimniva;                /* hur mörkt, 0-100 procent */
	short nundantag;
	short reserv2;
	OSType undantag[VP_UNDANTAG]; /* skapare: kör något av dem startar skärmsläckaren inte */
} VaktPrefs;

void vp_forval(VaktPrefs *p);
int vp_las(VaktPrefs *p);         /* 1 = lästes ur filen, 0 = förvalen (filen saknas eller är av fel version) */
OSErr vp_skriv(const VaktPrefs *p);

#endif
