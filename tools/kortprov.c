/* Provar incidentkorten och spelarens val på macOS: kör frö 1 (normalt dygn) till branden, skriver korten,
 * trycker på knapparna och kollar att valet gäller tills spelaren lämnar tillbaka det.
 *   cc -std=gnu89 -ffp-contract=off -Isrc -Isrc/karna -o build-host/kortprov tools/kortprov.c src/kort.c src/beskriv.c src/karna/[a-z]*.c -lm
 */
#include <stdio.h>
#include <string.h>
#include "kort.h"

static void visa(void)
{
	Kort k[KORT_MAX];
	int n = kort_bygg(k, KORT_MAX), i, j;
	for (i = 0; i < n; i++)
	{
		const Beslut *b = beslut_nu(k[i].nyckel);
		printf("[%s] %s\n", k[i].nyckel, T_str(&k[i].rubrik));
		for (j = 0; j < k[i].nrad; j++) printf("   %s\n", T_str(&k[i].rad[j]));
		if (b) printf("   %s: %s – %s%s\n", b->vem, T_str(&b->text), T_str(&b->skal), spelaren_bestammer(k[i].nyckel) ? " (spelaren)" : "");
		for (j = 0; j < k[i].nknapp; j++) printf("   [%s%s%s]", T_str(&k[i].knapp[j].t), k[i].knapp[j].on ? "*" : "", k[i].knapp[j].off ? " grå" : "");
		printf("\n");
	}
}
static void kor(double h) { while (hour() < h && !S.summaryShown) step(DT); }

int main(void)
{
	int fel = 0;
	newSimLage(1, LAGE_NORMAL);
	kor(15.5);
	printf("--- kl %s, branden\n", klocka(hour()));
	visa();
	kort_gor(GK_BRAND, FM_NONE, "fire");
	kor(15.6);
	printf("--- spelaren valde normal drift\n");
	visa();
	if (S.fire.mode != FM_NONE || !spelaren_bestammer("fire")) { printf("FEL: valet gäller inte\n"); fel = 1; }
	kort_gor(GK_TILLBAKA, 0, "fire");
	kor(15.7);
	printf("--- tillbaka till driftchefen\n");
	visa();
	if (spelaren_bestammer("fire") || S.fire.mode != FM_ZONE) { printf("FEL: chefen tog inte tillbaka beslutet (läge %d)\n", S.fire.mode); fel = 1; }
	sprak_en = 1;
	printf("--- på engelska\n");
	visa();
	printf(fel ? "FEL\n" : "ok\n");
	return fel;
}
