/* Incidentkorten i panelen (incui.js och hud.js): rubrik, rader, vems beslut som gäller och frågan när ingen
 * bestämmer. Ren data ur simuleringen – panelen (src/mac/panel.c) ritar dem. Ingen Toolbox här. */
#ifndef KORT_H
#define KORT_H

#include "karna/karna.h"

#define KORT_RADER 4
typedef struct {
	char nyckel[12];       /* beslutets nyckel (beslut_nu) */
	int larm;              /* 1 = en incident (rött), 0 = information */
	Text rubrik, rad[KORT_RADER];
	int nrad;
	Text fraga;            /* när chefen inte har bestämt något */
	int hiss, vaning;      /* vad kameran kan visa (-1 = inget) */
} Kort;

#define KORT_MAX 8
int kort_bygg(Kort *ut, int max);
const char *nedrakning(double sek);   /* cd() i hud.js: nu, alldeles strax, om en halv minut … */

#endif
