/* Skriver samma tal som node tools/spar.mjs --slump <frö>, så att slump.c går att jämföra med rng.js.
 *
 *   cc -std=gnu89 -Wall -Isrc -o build-host/slumpprov tools/slumpprov.c src/karna/slump.c -lm
 *   diff <(build-host/slumpprov 101) <(node tools/spar.mjs --slump 101)
 */
#include <stdio.h>
#include <stdlib.h>

#include "karna/slump.h"

int main(int argc, char **argv)
{
	/* (namnen i Latin-1: ä = \344, å = \345) */
	static const char *namn[6] = { "anst\344llda", "bes\366kare", "slitage", "gestalt", "inkallade", "t\345g" };
	static const char *utf8[6] = { "anställda", "besökare", "slitage", "gestalt", "inkallade", "tåg" };
	Strom *s[6];
	u32 fro = argc > 1 ? (u32)strtoul(argv[1], 0, 10) : 101, dag;
	int i, k;

	for (i = 0; i < 6; i++) s[i] = strom(namn[i]);
	dag = (fro * 1000003UL + 1) & 0xFFFFFFFFUL; /* daySeed: Math.imul(seed, 1000003) + day */
	slump_seed(dag);
	printf("daySeed %lu\n", dag);
	for (i = 0; i < 6; i++)
	{
		printf("%s", utf8[i]);
		for (k = 0; k < 5; k++) printf(" %.12f", s_rng(s[i]));
		printf("\n");
	}
	return 0;
}
