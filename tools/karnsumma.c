/* Kör ett lugnt dygn på macOS och skriver samma kontrollsumma som test/karnprov på Mac OS 9.
 *   cc -std=gnu89 -ffp-contract=off -Isrc -Isrc/karna -o build-host/karnsumma tools/karnsumma.c src/karna/[a-z]*.c -lm
 */
#include <stdio.h>
#include <stdlib.h>
#include "karna/karna.h"
#include "karna/summa.h"

int main(int argc, char **argv)
{
	char s[200];
	newSim(argc > 1 ? strtoul(argv[1], 0, 10) : 101);
	while (!S.summaryShown) step(DT);
	kontrollsumma(s, sizeof(s));
	printf("kontrollsumma: %s\n", s);
	return 0;
}
