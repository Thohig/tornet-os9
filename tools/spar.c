/* C-versionens spår av ett lugnt dygn, i samma format som tools/spar.mjs. Än så länge går bara klockan;
 * hissarna och folket fylls i när kärnan porteras (docs/steg2.md). Jämför klockan med
 *
 *   node tools/jamfor.mjs --klocka build-host/spar-js.txt build-host/spar-c.txt
 *
 *   cc -std=gnu89 -Wall -Isrc -Isrc/karna -o build-host/spar tools/spar.c src/karna/[a-z]*.c -lm
 *   build-host/spar 101 30 > build-host/spar-c.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "karna/tid.h"
#include "karna/data.h"

static double t, clock_;
static long n;

/* x.toFixed(6) i JS: exakt decimalutveckling, och vid lika avstånd avrundas beloppet uppåt
 * (printf avrundar i stället till jämn siffra, så 7.0078125 blir 7.007812 där JS skriver 7.007813) */
static const char *fix6(double x)
{
	static char buf[8][96];
	static int k;
	char exakt[96], *p, *ut = buf[k = (k + 1) & 7];
	int i, punkt, slut;
	snprintf(exakt, sizeof(exakt), "%.60f", x < 0 ? -x : x);
	p = strchr(exakt, '.');
	punkt = (int)(p - exakt);
	slut = punkt + 7;                          /* sista siffran som behålls */
	if (exakt[slut] >= '5')
	{
		for (i = slut - 1; i >= 0; i--)
		{
			if (exakt[i] == '.') continue;
			if (exakt[i] < '9') { exakt[i]++; break; }
			exakt[i] = '0';
		}
		exakt[slut] = 0;
		if (i < 0) { memmove(exakt + 1, exakt, strlen(exakt) + 1); exakt[0] = '1'; }
	}
	else exakt[slut] = 0;
	snprintf(ut, 96, "%s%s", x < 0 ? "-" : "", exakt); /* (toFixed: minus för alla x < 0, även -0.000000) */
	return ut;
}

static void rad(void)
{
	printf("%ld h=%s p=0 #  # \n", n, fix6(timme(clock_)));
}

int main(int argc, char **argv)
{
	long every = argc > 2 ? atol(argv[2]) : 30;
	int klar = 0;

	satt_tempo(TEMPO_LANG);
	rad();
	while (!klar)
	{
		/* step(): S.t += dt; S.clock += dt * timeScale(hour()); ... dygnet är slut när hour() >= END_H */
		t += DT;
		clock_ += DT * time_scale(timme(clock_));
		if (timme(clock_) >= K_END_H) klar = 1;
		n++;
		if (n % every == 0) rad();
	}
	rad();
	return 0;
}
