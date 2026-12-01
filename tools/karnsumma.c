/* Kör samma dygn som test/karnprov på macOS och skriver samma kontrollsummor som på Mac OS 9:
 * ett lugnt (frö 101), ett normalt (frö 1) och ett kaosdygn (frö 15).
 *   cc -std=gnu89 -ffp-contract=off -Isrc -Isrc/karna -o build-host/karnsumma tools/karnsumma.c src/karna/[a-z]*.c -lm
 */
#include <stdio.h>
#include <stdlib.h>
#include "karna/karna.h"
#include "karna/summa.h"

static void dygn(unsigned long fro, int lage, const char *namn)
{
	char s[200];
	newSimLage(fro, lage);
	while (!S.summaryShown) step(DT);
	kontrollsumma(s, sizeof(s));
	printf("%s dygn, fr\303\266 %lu: %ld incidenter; kontrollsumma: %s\n", namn, fro, S.stats.incidents, s);
}

int main(void)
{
	dygn(101, LAGE_LUGN, "lugnt");
	dygn(1, LAGE_NORMAL, "normalt");
	dygn(15, LAGE_KAOS, "kaos");
	return 0;
}
