/* C-versionens spår av ett lugnt dygn, i samma format som tools/spar.mjs. Jämför med
 *
 *   node tools/jamfor.mjs build-host/spar-js.txt build-host/spar-c.txt
 *
 *   cc -std=gnu89 -Wall -ffp-contract=off -Isrc -Isrc/karna -o build-host/spar tools/spar.c src/karna/[a-z]*.c -lm
 *   build-host/spar 101 30 [lugn|normal|kaos] > build-host/spar-c.txt
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "karna/karna.h"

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
	int i;
	printf("%ld h=%s p=%d # ", n, fix6(hour()), S.npeople);
	for (i = 0; i < HISSAR; i++)
	{
		Hiss *e = &S.elevators[i];
		printf("%s%s %s %s %s %s %d", i ? " | " : "", e->name, fix6(e->pos), fix6(e->v), h_lagen[e->state], fix6(e->door), e->npass);
	}
	printf(" # ");
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		printf("%s%ld:%s:%d:%d:", i ? " " : "", p->id, p_lagen[p->state], p->floor, p->dest);
		if (p->assigned == SAKNAS) printf("-"); else printf("%d", p->assigned);
	}
	printf("\n");
}

int main(int argc, char **argv)
{
	unsigned long seed = argc > 1 ? strtoul(argv[1], 0, 10) : 101;
	long every = argc > 2 ? atol(argv[2]) : 30;
	const char *lage = argc > 3 ? argv[3] : "lugn", *strat = argc > 4 ? argv[4] : "smart";
	static const char *const NAMN[6] = { "smart", "peak", "eco", "nearest", "random", "buttons" };
	int k;
	for (k = 0; k < 6; k++) if (strcmp(strat, NAMN[k]) == 0) sim_strategi = k;
	if (getenv("DAGAR")) sim_mjuk = 1;   /* DAGAR=3: tre dygn med det mjuka dygnsskiftet */
	newSimLage(seed, strcmp(lage, "normal") == 0 ? LAGE_NORMAL : strcmp(lage, "kaos") == 0 ? LAGE_KAOS : LAGE_LUGN);
	rad();
	while (!S.summaryShown && !(getenv("DAGAR") && S.day > atol(getenv("DAGAR"))))
	{
		static int bussSkickad;   /* BUSS=10.5: spelaren skickar Stadsturen klockan 10.30 */
		static int visnBest;     /* VISNING=10.2: spelaren beställer en rundvisning (VISNU=1: direkt) */
		if (getenv("BUSS") && !bussSkickad && hour() >= atof(getenv("BUSS"))) { bussSkickad = 1; spawnBus(); }
		if (getenv("VISNING") && !visnBest && hour() >= atof(getenv("VISNING"))) { visnBest = 1; orderVisning(getenv("VISNU") != 0); }
		step(DT);
		n++;
		if (n % every == 0) rad();
	}
	rad();
	return 0;
}
