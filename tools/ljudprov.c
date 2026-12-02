/* Provar ljudet på macOS: kör ett dygn en stund och skriver ljudet som WAV (16 bitar stereo).
 *   cc -std=gnu89 -ffp-contract=off -Isrc -Isrc/karna -o build-host/ljudprov tools/ljudprov.c src/ljud.c src/karna/[a-z]*.c -lm
 *   build-host/ljudprov frö klockslag sekunder [hiss] > build-host/ljud.wav     (hiss: kassetten i den hissen)
 * Skriver också toppvärde och RMS på stderr. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "karna/karna.h"
#include "ljud.h"

static void le32(unsigned long v) { putchar(v & 255); putchar((v >> 8) & 255); putchar((v >> 16) & 255); putchar((v >> 24) & 255); }
static void le16(unsigned v) { putchar(v & 255); putchar((v >> 8) & 255); }

int main(int argc, char **argv)
{
	unsigned long seed = argc > 1 ? strtoul(argv[1], 0, 10) : 1;
	double h = argc > 2 ? atof(argv[2]) : 8.0, sek = argc > 3 ? atof(argv[3]) : 20;
	int hiss = argc > 4 ? atoi(argv[4]) : -1, ramar = (int)(sek * LJUD_SR), i, k, topp = 0;
	double rms = 0, acc = 0;
	static short buf[2 * 735];
	LjudVy v;
	newSimLage(seed, LAGE_NORMAL);
	while (hour() < h) step(DT);
	if (getenv("BRAND")) startFire(-1);
	ljud_satt(1, 1);
	v.camY = K_FLOOR_Y(V_LOBBY) - 300; v.viewH = 1100; v.lyssna = hiss; v.paus = 0;
	fwrite("RIFF", 1, 4, stdout); le32(36 + ramar * 4); fwrite("WAVEfmt ", 1, 8, stdout);
	le32(16); le16(1); le16(2); le32(LJUD_SR); le32(LJUD_SR * 4); le16(4); le16(16);
	fwrite("data", 1, 4, stdout); le32(ramar * 4);
	for (i = 0; i < ramar; i += 735)   /* (en bildruta = 1/30 s) */
	{
		int n = ramar - i < 735 ? ramar - i : 735;
		acc += n / (double)LJUD_SR;
		while (acc >= DT) { step(DT); acc -= DT; }
		ljud_bildruta(&v);
		ljud_mixa(buf, n);
		for (k = 0; k < 2 * n; k++) { int a = abs(buf[k]); if (a > topp) topp = a; rms += (double)buf[k] * buf[k]; le16((unsigned short)buf[k]); }
	}
	fprintf(stderr, "topp %d, rms %.0f\n", topp, sqrt(rms / (2.0 * ramar)));
	return 0;
}
