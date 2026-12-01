/* Klockan och tempot, som timeScale, pace, activityRate, roomUnits (config.js) och hour, clockStr (state.js). */
#include <math.h>

#include "tid.h"
#include "data.h"

static int tempo = TEMPO_LANG;

void satt_tempo(int t) { tempo = t >= 0 && t < TEMPON ? t : TEMPO_LANG; }
int tempo_nu(void) { return tempo; }
double tempo_slitage(void) { return tempon[tempo].wear; }

double time_scale(double h)
{
	const Tempo *t = &tempon[tempo];
	int i;
	for (i = t->n - 1; i >= 0; i--) if (h >= t->fas[i].from) return t->fas[i].scale;
	return t->fas[0].scale;
}

double pace(double h) { return time_scale(h) / K_REF_SCALE; }
double room_scale(double h) { return h >= 22 ? 120 : h >= 20 ? 60 : 30; }
double activity_rate(double h) { return time_scale(h) / room_scale(h); }

double room_units(double h0, double h1)
{
	static const double grans[3] = { 20, 22, 1e300 };
	double u = 0, h = h0, e;
	int i;
	for (i = 0; i < 3; i++)
	{
		if (h >= h1) break;
		if (h >= grans[i]) continue;
		e = h1 < grans[i] ? h1 : grans[i];
		u += (e - h) * 3600 / room_scale(h);
		h = e;
	}
	return u;
}

double timme(double clock) { return K_START_H + clock / 3600; }

void klockstrang(double h, char ut[6])
{
	long m = (long)floor(h * 60), hh = (m / 60) % 24, mm = m % 60;
	ut[0] = (char)('0' + hh / 10);
	ut[1] = (char)('0' + hh % 10);
	ut[2] = ':';
	ut[3] = (char)('0' + mm / 10);
	ut[4] = (char)('0' + mm % 10);
	ut[5] = 0;
}
