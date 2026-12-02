/* Incidentkorten i panelen (incui.js och hud.js): rubrik, rader, vems beslut som gäller och frågan när ingen
 * bestämmer. Ren data ur simuleringen – panelen (src/mac/panel.c) ritar dem. Ingen Toolbox här. */
#ifndef KORT_H
#define KORT_H

#include "karna/karna.h"

#define KORT_RADER 8
#define KORT_VISA 3
enum { KV_HISS = 1, KV_VANING, KV_PERSON };
typedef struct {
	char nyckel[12];       /* beslutets nyckel (beslut_nu) */
	int larm;              /* 1 = en incident (rött), 0 = information */
	Text rubrik, rad[KORT_RADER];
	int nrad;
	Text fraga;            /* när chefen inte har bestämt något */
	struct { Text t, why; int g, arg, on, off; } knapp[6];   /* spelarens val: g = GK_*, on = valt, off = går inte, why = verktygstipset */
	int nknapp;
	int hiss, vaning;      /* vad kameran kan visa (-1 = inget) */
	Text vnamn, vtips;     /* den knappens namn (annars "Visa hissen" eller "Visa våningen") och verktygstips */
	Text tips;             /* förklaringen under knapparna (hint) */
	struct { Text t, tips; int typ; long arg; } visa[3];   /* knappar som visar något: KV_*, tips = verktygstipset */
	int nvisa;
} Kort;

#define KORT_MAX 8
/* knapparnas handlingar (act() i actions.js); GK_TILLBAKA lämnar beslutet till driftchefen */
enum { GK_INGEN, GK_BRAND, GK_RESERV, GK_AUTO, GK_NODSANK, GK_STORM, GK_FLAKT, GK_PANO, GK_KUPP, GK_GONDOL, GK_HUND,
	GK_LACKA, GK_KRASCH, GK_TUNNEL, GK_PANIK, GK_FEST, GK_RULLTRAPPA, GK_TILLBAKA,
	GK_FLYTTVAG, GK_FILTAR, GK_BLAST };
int kort_bygg(Kort *ut, int max);
void kort_gor(int g, int arg, const char *nyckel);   /* en knapp på ett kort trycktes */
const char *nedrakning(double sek);   /* cd() i hud.js: nu, alldeles strax, om en halv minut … */

#endif
