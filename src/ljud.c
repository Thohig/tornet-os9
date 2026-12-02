/*
 * Ljudet (sound.js, score.js och music.js): allt syntetiseras – fyrkant, triangel, sågtand, puls, sinus och brus
 * genom filter, med enveloppen som Web Audio-versionen ställer in med setValueAtTime, linearRamp, exponentialRamp
 * och setTargetAtTime. Ren C utan Toolbox, så att det går att prova på macOS (tools/ljudprov.c skriver en WAV).
 *
 * Syntens klocka är det som har mixats (ljud_tid); ljud_bildruta lägger ut toner från den och framåt, och
 * ljud_mixa räknar fram dem. Parametrar som ändras (envelopp, tonhöjd, filter) räknas om i block om 32 ramar
 * och interpoleras emellan.
 *
 * Läser S och ändrar aldrig simuleringen; slumpen är ljudets egen.
 */
#include <math.h>
#include <string.h>

#include "karna/karna.h"
#include "huset.h"
#include "ljud.h"
#include "musikdata.h"

double chaos_t0(void);   /* kaos.c: när Murphys lag började (-1 = ingen) */

#define SR ((double)LJUD_SR)
#define BLOCK 32
#define MAXROSTER 112
#define PI 3.14159265358979

/* ---------- slumpen (vrand) ---------- */
static unsigned long vfro = 0x2545F491UL;
static double vrand(double a, double b)
{
	vfro = vfro * 1664525UL + 1013904223UL;
	return a + (b - a) * ((vfro >> 8) & 0xFFFFFF) / 16777216.0;
}

/* ---------- vågformerna ---------- */
#define SINTAB 2048
static float sintab[SINTAB + 1];
enum { V_SIN, V_TRI, V_SQR, V_SAW, V_PULSE, V_NOISE };
enum { E_ASR, E_DECAY, E_HIT, E_SWEEP };
enum { F_INGEN, F_LP, F_BP };
/* bussarna: ljudeffekterna rakt till master, husmusikens stycken (STYCKEN), inslagen och kassetten */
enum { B_SFX = 0, B_SLOT = 1, B_CUE = B_SLOT + STYCKEN, B_KASSETT, B_ANTAL };

typedef struct { double b0, b1, b2, a1, a2, z1, z2; } Biquad;
static void bq_satt(Biquad *q, int typ, double f, double Q)
{
	double w = 2 * PI * f / SR, c, s, al, a0;
	if (w > PI * 0.98) w = PI * 0.98;
	c = cos(w); s = sin(w); al = s / (2 * Q);
	a0 = 1 + al;
	if (typ == F_LP) { q->b0 = (1 - c) / 2 / a0; q->b1 = (1 - c) / a0; q->b2 = (1 - c) / 2 / a0; }
	else { q->b0 = al / a0; q->b1 = 0; q->b2 = -al / a0; }
	q->a1 = -2 * c / a0; q->a2 = (1 - al) / a0;
}
static double bq(Biquad *q, double x)
{
	double y = q->b0 * x + q->z1;
	q->z1 = q->b1 * x - q->a1 * y + q->z2;
	q->z2 = q->b2 * x - q->a2 * y;
	return y;
}

typedef struct
{
	int aktiv, vag, env, filt, bus;
	double t0, slut;                 /* sekunder (syntens klocka) */
	double f, f0, f1, ft0, ft1;      /* tonhöjd: f, eller en exponentiell ramp f0 → f1 mellan ft0 och ft1 */
	double detune, vib, vibHast, vibIn;
	double vol, att, sus, rel, dur, hold, decay, eps;
	double ff, ff1, Q;               /* filtrets frekvens (svep: ff → ff1 över dur) */
	double pan, fas, g;
	Biquad q;
} Rost;
static Rost roster[MAXROSTER];

/* motorbrummet: en sågtand och en triangel en oktav ner genom ett lågpassfilter, per hiss */
typedef struct { double fas1, fas2, f, fMal, g, gMal, pan, panMal; Biquad q; } Motor;
static Motor motor[HISSAR];

/* bussarna */
static double slotG[STYCKEN], slotMal[STYCKEN];
static float *eko[STYCKEN];
static int ekoLen[STYCKEN], ekoPos[STYCKEN];
static float ekominne[3][LJUD_SR / 2];
static double kassLp = 1400, kassLpMal = 1400, kassPan, kassPanMal, kassFade, kassFadeMal, kassFadeTau = 0.15, wow, wowMal;
static Biquad kassQ[2];

static double tid;                    /* syntens klocka (sekunder) */
static int introPa, talarNu;          /* rundvisningen pågår, guiden pratar */
void ljud_rundvisning(int intro, int talar) { introPa = intro; talarNu = talar; }
static int pa, musik, initierad;

double ljud_tid(void) { return tid; }
int ljud_pa(void) { return pa; }
int musik_pa(void) { return musik; }

void ljud_init(void)
{
	int i, n = 0;
	if (initierad) return;
	initierad = 1;
	for (i = 0; i <= SINTAB; i++) sintab[i] = (float)sin(2 * PI * i / SINTAB);
	for (i = 0; i < STYCKEN; i++)
		if (stycken[i].echoT > 0 && n < 3) { eko[i] = ekominne[n++]; ekoLen[i] = (int)(stycken[i].echoT * SR); }
	for (i = 0; i < HISSAR; i++) { motor[i].f = motor[i].fMal = 50; bq_satt(&motor[i].q, F_LP, 260, 2); }
	bq_satt(&kassQ[0], F_LP, 1400, 0.7); kassQ[1] = kassQ[0];
}
void ljud_satt(int ljud, int m) { ljud_init(); pa = ljud; musik = m; }

/* ---------- rösterna ---------- */
static Rost *ny(int vag, double f, double t, int bus, double pan)
{
	int i;
	Rost *r = 0;
	for (i = 0; i < MAXROSTER; i++) if (!roster[i].aktiv) { r = &roster[i]; break; }
	if (!r) return 0;
	memset(r, 0, sizeof(*r));
	r->aktiv = 1; r->vag = vag; r->f = f; r->t0 = t < tid ? tid : t; r->bus = bus; r->pan = pan;
	r->ft0 = r->ft1 = -1; r->vibHast = 5.5; r->eps = 0.001;
	return r;
}
/* osc() i score.js: oscillator, filter och envelopp (dur = tonens längd; decay > 0 = anslag som klingar ut) */
typedef struct { double detune, scoop, vib, rate, decay, att, sus, rel, lp; } Opt;
static void osc(int bus, int vag, double f, double t, double dur, double vol, const Opt *o)
{
	Rost *r = ny(vag, f, t, bus, 0);
	if (!r) return;
	r->vol = vol; r->dur = dur; r->detune = o ? o->detune : 0;
	if (o && o->scoop) { r->f0 = f * o->scoop; r->f1 = f; r->ft0 = r->t0; r->ft1 = r->t0 + 0.06; }
	if (o && o->vib) { r->vib = o->vib; r->vibHast = o->rate ? o->rate : 5.5; r->vibIn = dur < 0.35 ? dur : 0.35; }
	if (o && o->decay) { r->env = E_DECAY; r->att = 0.005; r->decay = o->decay; r->eps = 0.0005; r->slut = r->t0 + o->decay + 0.05; }
	else
	{
		r->env = E_ASR; r->att = o && o->att ? o->att : 0.01; r->sus = o && o->sus ? o->sus : 0.6; r->rel = o && o->rel ? o->rel : 0.05; r->hold = 0.02;
		r->slut = r->t0 + dur + r->rel * 6 + 0.05;
	}
	if (o && o->lp) { r->filt = F_LP; r->ff = o->lp; r->Q = 0.8; bq_satt(&r->q, F_LP, o->lp, 0.8); }
}
/* noiseHit: brus genom ett bandpassfilter som klingar av */
static void brus(int bus, double t, double f, double q, double dur, double vol, double pan)
{
	Rost *r = ny(V_NOISE, 0, t, bus, pan);
	if (!r) return;
	r->env = E_HIT; r->vol = vol; r->dur = dur; r->slut = r->t0 + dur + 0.02;
	r->filt = F_BP; r->ff = r->ff1 = f; r->Q = q; bq_satt(&r->q, F_BP, f, q);
}
/* tone() i sound.js: snabb attack och avklingning */
static Rost *ton(int vag, double f, double t, double dur, double vol, double pan)
{
	Rost *r = ny(vag, f, t, B_SFX, pan);
	if (!r) return 0;
	r->env = E_DECAY; r->vol = vol; r->att = 0.008; r->decay = dur; r->eps = 0.001; r->slut = r->t0 + dur + 0.02;
	return r;
}
/* sweep() i sound.js: brus genom ett bandpass som sveper f0 → f1 */
static void svep(double f0, double f1, double t, double dur, double vol, double pan)
{
	Rost *r = ny(V_NOISE, 0, t, B_SFX, pan);
	if (!r) return;
	r->env = E_SWEEP; r->vol = vol; r->dur = dur; r->slut = r->t0 + dur + 0.02;
	r->filt = F_BP; r->ff = f0; r->ff1 = f1; r->Q = 3; bq_satt(&r->q, F_BP, f0, 3);
}

/* enveloppen vid tiden t (som Web Audio räknar den) */
static double envAt(const Rost *r, double t)
{
	double x = t - r->t0;
	if (x < 0) return 0;
	switch (r->env)
	{
	case E_HIT: return x >= r->dur ? 0 : r->vol * pow(0.001 / r->vol, x / r->dur);
	case E_SWEEP: return x < r->dur * 0.25 ? r->vol * x / (r->dur * 0.25) : x < r->dur ? r->vol * (r->dur - x) / (r->dur * 0.75) : 0;
	case E_DECAY:
		if (x < r->att) return r->vol * x / r->att;
		if (x >= r->decay) return 0;
		return r->vol * pow(r->eps / r->vol, (x - r->att) / (r->decay - r->att));
	default:
	{
		/* attack, setTarget mot vol*sus från att+hold med tau = max(0.02, dur*0.4), setTarget mot 0 från dur med tau rel */
		double tau = r->dur * 0.4 > 0.02 ? r->dur * 0.4 : 0.02, ts = r->att + r->hold, u = x < r->dur ? x : r->dur, g;
		if (u < r->att) g = r->vol * u / r->att;
		else if (u < ts) g = r->vol;
		else g = r->vol * r->sus + (r->vol - r->vol * r->sus) * exp(-(u - ts) / tau);
		if (x > r->dur) g *= exp(-(x - r->dur) / r->rel);
		return g;
	}
	}
}
static double fAt(const Rost *r, double t)
{
	double f = r->f, c = r->detune;
	if (r->ft1 > r->ft0 && t < r->ft1) f = r->f0 * pow(r->f1 / r->f0, (t > r->ft0 ? t - r->ft0 : 0) / (r->ft1 - r->ft0));
	if (r->vib && t > r->t0)
	{
		double d = t - r->t0, in = r->vibIn > 0 && d < r->vibIn ? d / r->vibIn : 1;
		c += r->vib * in * sin(2 * PI * r->vibHast * d);
	}
	if (r->bus == B_KASSETT) c += wow;
	return c ? f * pow(2, c / 1200) : f;
}

static double vag(int v, double fas)
{
	switch (v)
	{
	case V_SIN: { double x = fas * SINTAB; int i = (int)x; return sintab[i] + (sintab[i + 1] - sintab[i]) * (x - i); }
	case V_TRI: return fas < 0.5 ? 4 * fas - 1 : 3 - 4 * fas;
	case V_SQR: return fas < 0.5 ? 1 : -1;
	case V_SAW: return 2 * fas - 1;
	case V_PULSE: return fas < 0.25 ? 1 : -1.0 / 3;
	}
	return vrand(-1, 1);
}

/* ---------- mixern ---------- */
static float mixL[BLOCK], mixR[BLOCK], busL[B_ANTAL][BLOCK], busR[B_ANTAL][BLOCK];

static void blockRoster(double t)
{
	int i, k;
	double t1 = t + BLOCK / SR;
	for (i = 0; i < MAXROSTER; i++)
	{
		Rost *r = &roster[i];
		double g0, g1, f, steg, pl, pr;
		int fran;
		if (!r->aktiv) continue;
		if (t >= r->slut) { r->aktiv = 0; continue; }
		if (t1 <= r->t0) continue;
		fran = r->t0 > t ? (int)((r->t0 - t) * SR) : 0;
		g0 = envAt(r, t > r->t0 ? t : r->t0); g1 = envAt(r, t1);
		f = r->vag == V_NOISE ? 0 : fAt(r, (t + t1) / 2);
		steg = f / SR;
		if (r->filt == F_BP && r->ff1 != r->ff)
		{
			double x = (t - r->t0) / r->dur;
			if (x < 0) x = 0;
			if (x > 1) x = 1;
			bq_satt(&r->q, F_BP, r->ff * pow(r->ff1 / r->ff, x), r->Q);
		}
		pl = r->pan <= 0 ? 1 : 1 - r->pan; pr = r->pan >= 0 ? 1 : 1 + r->pan;
		for (k = fran; k < BLOCK; k++)
		{
			double g = g0 + (g1 - g0) * k / BLOCK, s = vag(r->vag, r->fas);
			r->fas += steg; if (r->fas >= 1) r->fas -= floor(r->fas);
			if (r->filt) s = bq(&r->q, s);
			s *= g;
			busL[r->bus][k] += (float)(s * pl); busR[r->bus][k] += (float)(s * pr);
		}
	}
}
static double narma(double x, double mal, double tau, double dt) { return mal + (x - mal) * exp(-dt / tau); }

static void blockMotorer(void)
{
	int i, k;
	double dt = BLOCK / SR;
	for (i = 0; i < HISSAR; i++)
	{
		Motor *m = &motor[i];
		double g0 = m->g, pl, pr;
		m->f = narma(m->f, m->fMal, 0.08, dt); m->g = narma(m->g, m->gMal, 0.12, dt); m->pan = narma(m->pan, m->panMal, 0.1, dt);
		if (g0 < 1e-5 && m->g < 1e-5) continue;
		pl = m->pan <= 0 ? 1 : 1 - m->pan; pr = m->pan >= 0 ? 1 : 1 + m->pan;
		for (k = 0; k < BLOCK; k++)
		{
			double s = vag(V_SAW, m->fas1) + vag(V_TRI, m->fas2), g = g0 + (m->g - g0) * k / BLOCK;
			m->fas1 += m->f / SR; if (m->fas1 >= 1) m->fas1 -= 1;
			m->fas2 += m->f / 2 / SR; if (m->fas2 >= 1) m->fas2 -= 1;
			s = bq(&m->q, s) * g;
			mixL[k] += (float)(s * pl); mixR[k] += (float)(s * pr);
		}
	}
}
static void blockBussar(void)
{
	int s, k;
	double dt = BLOCK / SR, pl, pr;
	/* husmusiken: stycken (med eko), inslagen, allt genom husmusikens volym */
	for (s = 0; s < STYCKEN; s++)
	{
		double g0 = slotG[s];
		slotG[s] = narma(slotG[s], slotMal[s], 0.15, dt);
		for (k = 0; k < BLOCK; k++)
		{
			double g = g0 + (slotG[s] - g0) * k / BLOCK, l = busL[B_SLOT + s][k] * g, r = busR[B_SLOT + s][k] * g;
			if (eko[s])
			{
				float *d = &eko[s][ekoPos[s]], v = *d;
				float wet = (float)(v * stycken[s].echoMix);
				*d = (float)((l + r) * 0.5 + v * stycken[s].echoFb);
				if (++ekoPos[s] >= ekoLen[s]) ekoPos[s] = 0;
				l += wet; r += wet;
			}
			mixL[k] += (float)(l * 0.2); mixR[k] += (float)(r * 0.2);
		}
	}
	for (k = 0; k < BLOCK; k++) { mixL[k] += (float)(busL[B_CUE][k] * 1.3 * 0.2); mixR[k] += (float)(busR[B_CUE][k] * 1.3 * 0.2); }
	/* kassetten: lågpass (öppna dörrar släpper ut musiken), panorering och volym */
	{
		double f0 = kassFade;
		kassLp = narma(kassLp, kassLpMal, 0.12, dt); kassPan = narma(kassPan, kassPanMal, 0.1, dt);
		kassFade = narma(kassFade, kassFadeMal, kassFadeTau, dt); wow = narma(wow, wowMal, 0.03, dt);
		bq_satt(&kassQ[0], F_LP, kassLp, 0.7); kassQ[1].b0 = kassQ[0].b0; kassQ[1].b1 = kassQ[0].b1; kassQ[1].b2 = kassQ[0].b2; kassQ[1].a1 = kassQ[0].a1; kassQ[1].a2 = kassQ[0].a2;
		pl = kassPan <= 0 ? 1 : 1 - kassPan; pr = kassPan >= 0 ? 1 : 1 + kassPan;
		for (k = 0; k < BLOCK; k++)
		{
			double g = f0 + (kassFade - f0) * k / BLOCK, m = bq(&kassQ[0], (busL[B_KASSETT][k] + busR[B_KASSETT][k]) * 0.5) * g;
			mixL[k] += (float)(m * pl); mixR[k] += (float)(m * pr);
		}
	}
	for (k = 0; k < BLOCK; k++) { mixL[k] += busL[B_SFX][k]; mixR[k] += busR[B_SFX][k]; }
}
static short begransa(double x)
{
	/* master 0.5 och en mjuk begränsare (kompressorn i sound.js): många pling samtidigt klipper inte */
	x *= 0.5;
	if (x > 0.6) x = 0.6 + (x - 0.6) / (1 + (x - 0.6) * 2.5);
	else if (x < -0.6) x = -0.6 + (x + 0.6) / (1 - (x + 0.6) * 2.5);
	if (x > 0.999) x = 0.999;
	if (x < -0.999) x = -0.999;
	return (short)(x * 32767);
}
void ljud_mixa(short *ut, int n)
{
	int i, k;
	ljud_init();
	for (i = 0; i < n; i += BLOCK)
	{
		int m = n - i < BLOCK ? n - i : BLOCK;
		memset(mixL, 0, sizeof(mixL)); memset(mixR, 0, sizeof(mixR)); memset(busL, 0, sizeof(busL)); memset(busR, 0, sizeof(busR));
		if (pa)
		{
			blockRoster(tid);
			blockMotorer();
			blockBussar();
		}
		for (k = 0; k < m; k++) { ut[2 * (i + k)] = begransa(mixL[k]); ut[2 * (i + k) + 1] = begransa(mixR[k]); }
		tid += m / SR;
	}
}

/* ================= ljudeffekterna (sound.js) ================= */
#define MAX_VOICES 4
#define MIN_GAP 4.0
#define ALL_GAP 0.8
#define MIN_NEAR 0.5
static double fxSlut[MAX_VOICES];
static int fxLedig(double dur)
{
	int i;
	for (i = 0; i < MAX_VOICES; i++) if (fxSlut[i] <= tid) { fxSlut[i] = tid + dur + 0.1; return 1; }
	return 0;
}
static double pitchOf(const Hiss *e) { return (e->freight ? 0.75 : e->express ? 1.2 : 1) * (1 + ((e->id * 7) % 5) * 0.03); }

static void ding(const Hiss *e, double vol, double pan, double t, double gap)
{
	double k = pitchOf(e), a, b;
	if (!fxLedig(t - tid + gap + 1.1)) return;
	vol *= 0.32;
	a = e->dir < 0 ? 1046.5 : e->dir > 0 ? 784 : 880; b = e->dir < 0 ? 784 : e->dir > 0 ? 1046.5 : 880;
	ton(V_TRI, a * k, t, 1.0, vol, pan); ton(V_SQR, a * k * 2, t, 0.12, 0.12 * vol, pan);
	ton(V_TRI, b * k, t + gap, 1.0, vol, pan); ton(V_SQR, b * k * 2, t + gap, 0.12, 0.12 * vol, pan);
}
static void door(const Hiss *e, int opening, double vol, double pan, double t)
{
	double k = pitchOf(e);
	if (!fxLedig(t - tid + 0.6)) return;
	if (opening) svep(500 * k, 1600 * k, t, 0.5, vol * 0.22, pan); else svep(1500 * k, 450 * k, t, 0.5, vol * 0.22, pan);
}
static void thud(const Hiss *e, double vol, double pan, double t)
{
	Rost *r;
	if (!fxLedig(t - tid + 0.25)) return;
	r = ton(V_SIN, 110 * pitchOf(e), t, 0.18, vol * 0.5, pan);
	if (r) { r->f0 = 110 * pitchOf(e); r->f1 = 45; r->ft0 = r->t0; r->ft1 = r->t0 + 0.15; }
	svep(300, 200, t, 0.06, vol * 0.5 * 0.6, pan);
}
static void buzzer(double vol, double pan)
{
	int i;
	if (!fxLedig(7 * 0.26)) return;
	for (i = 0; i < 7; i++) ton(V_SQR, 1320, tid + i * 0.26, 0.15, vol * 0.18, pan);
}
static void thunder(int near)
{
	double dur = near ? 1.6 : 2.6, v = near ? 0.9 : 0.45;
	if (!fxLedig(dur)) return;
	if (near) svep(4000, 300, tid, 0.35, v, 0);
	svep(near ? 220 : 160, 50, tid + (near ? 0.05 : 0), dur - 0.1, v, 0);
}
static void buzz(void) { int i; if (!fxLedig(0.9)) return; for (i = 0; i < 5; i++) ton(V_SAW, 100, tid + i * 0.17, 0.09, 0.12 * 0.6, 0); }
static void alarm(void) { int i; if (!fxLedig(2.2)) return; for (i = 0; i < 8; i++) ton(V_SQR, i % 2 ? 660 : 880, tid + i * 0.26, 0.2, 0.2, 0); }
static void siren(void)
{
	/* tonen sveper 600 ↔ 950 sex gånger; en röst per svep */
	int i;
	if (!fxLedig(3)) return;
	for (i = 0; i < 6; i++)
	{
		Rost *r = ny(V_TRI, 600, tid + 0.45 * i, B_SFX, -0.4);
		double t0 = tid + 0.45 * i, g = 0.14;
		if (!r) return;
		r->f0 = i % 2 ? 950 : 600; r->f1 = i % 2 ? 600 : 950; r->ft0 = t0; r->ft1 = t0 + 0.45;
		r->env = E_SWEEP; r->vol = g * (i == 0 || i == 5 ? 0.8 : 1); r->dur = 0.9; r->t0 = t0 - 0.225; if (r->t0 < tid) r->t0 = tid;
		r->slut = t0 + 0.5;
	}
}
static void strain(int typ)
{
	int i;
	if (!fxLedig(1.4)) return;
	if (typ == INC_HEAT)
	{
		Rost *r = ton(V_SAW, 55, tid, 1.3, 0.25 * 0.5, 0);
		if (r) { r->f0 = 55; r->f1 = 70; r->ft0 = tid; r->ft1 = tid + 1.2; }
	}
	else if (typ == INC_FAULT) svep(2200, 3400, tid, 0.7, 0.25 * 0.8, 0);
	else for (i = 0; i < 3; i++) svep(320, 170, tid + i * 0.35, 0.3, 0.25 * 0.9, 0);
}

/* ================= husmusiken (score.js) och kassetten (music.js) ================= */
static void play(int bus, int inst, double f, double t, double dur)
{
	Opt o;
	memset(&o, 0, sizeof(o));
	switch (inst)
	{
	case I_SQ: osc(bus, V_SQR, f, t, dur * 0.85, 0.09, 0); break;
	case I_PULSE: o.vib = 12; osc(bus, V_PULSE, f, t, dur * 0.9, 0.12, &o); break;
	case I_TRI: osc(bus, V_TRI, f, t, dur * 0.85, 0.42, 0); break;
	case I_COMP: osc(bus, V_TRI, f, t, dur * 0.7, 0.06, 0); break;
	case I_VIB: o.decay = 1.4 + dur; o.vib = 8; o.rate = 4.5; osc(bus, V_SIN, f, t, dur, 0.2, &o);
		memset(&o, 0, sizeof(o)); o.decay = 0.25; osc(bus, V_SIN, f * 4, t, dur, 0.03, &o); break;
	case I_MUTE: o.lp = 1100; o.sus = 0.4; osc(bus, V_SQR, f, t, dur < 0.16 ? dur : 0.16, 0.1, &o); break;
	case I_SOFT: o.att = 0.06; o.vib = 10; osc(bus, V_TRI, f, t, dur * 0.95, 0.2, &o); break;
	case I_PAD: o.att = 0.5; o.sus = 0.9; o.rel = 0.6; o.vib = 6; o.rate = 3; osc(bus, V_TRI, f, t, dur, 0.06, &o); break;
	case I_BOX: o.decay = 2.2; osc(bus, V_SIN, f, t, dur, 0.17, &o); o.decay = 0.4; osc(bus, V_SIN, f * 3.01, t, dur, 0.025, &o); break;
	case I_BOXLO: o.decay = 2.6; osc(bus, V_SIN, f, t, dur, 0.08, &o); break;
	case I_TUBA: o.lp = 380; o.scoop = 0.94; o.att = 0.03; o.sus = 0.8; osc(bus, V_SQR, f, t, dur * 0.9, 0.3, &o); break;
	case I_HUM: o.detune = vrand(-35, 35); o.att = 0.07; o.sus = 0.8; o.vib = 22; o.rate = 4.8; o.lp = 1500; osc(bus, V_TRI, f, t, dur * 0.95, 0.2, &o); break;
	case I_WHISTLE: o.scoop = 0.93; o.vib = 18; o.rate = 6.5; o.att = 0.02; o.sus = 0.9; osc(bus, V_SIN, f, t, dur, 0.14, &o); break;
	case I_CHIME: o.decay = dur + 0.6; osc(bus, V_TRI, f, t, dur, 0.3, &o); o.decay = 0.3; osc(bus, V_SIN, f * 2, t, dur, 0.06, &o); break;
	case I_SN: brus(bus, t, 1800, 0.8, 0.11, 0.35, 0); break;
	case I_BRUSH: brus(bus, t, 3200, 0.5, 0.2, 0.12, 0); break;
	case I_HAT: brus(bus, t, 8000, 1.2, 0.04, 0.12, 0); break;
	case I_THUMP: brus(bus, t, 200, 1, 0.08, 0.5, 0); o.scoop = 1.6; osc(bus, V_SIN, 70, t, 0.18, 0.5, &o); break;
	}
}
static void cue(int c, double t)
{
	int i;
	for (i = 0; i < ninslag[c]; i++) play(B_CUE, inslag[c][i].inst, inslag[c][i].f, t + inslag[c][i].at, inslag[c][i].dur);
}

/* rytmen i huset (onGrid i music.js): nästa sextondel i musikens rutnät minst lat efter now */
typedef struct { int finns; double next, st, swing; int step; } Rutnat;
static double onGrid(double now, const Rutnat *g, double lat)
{
	double from = now + lat;
	int k, i;
	if (!g || !g->finns || !(g->st > 0)) return from;
	k = (int)ceil((from - g->next) / g->st) - 1;
	for (i = 0; i < 4; i++, k++)
	{
		double sw = g->swing && ((((g->step + k) % 4) + 4) % 4) == 2 ? g->swing * g->st : 0, t = g->next + k * g->st + sw;
		if (t >= from) return t;
	}
	return from;
}

/* ---- husmusiken ---- */
#define AHEAD 0.25
#define FADE_S 2.2
#define HUSH_S 6.0
static struct { double lvl, next; int harNext, step; } slot[STYCKEN];
static double hushUntil, sLastNow;
static int primed;
static double heardWarn = -1, heardBrigade = -1, heardChaos = -1;
static long heardInc = -1;
static int heardTrain;
int trainHere(void);
int tag_info(double *x, int *state, double *doors);

static int current(void)
{
	double h = hour();
	int rush = trafficMode(h);
	if (S.heist.finns && S.heist.ph != KU_DONE) return S_RAG;   /* (kuppens ragtime, sound.piece i incui.js) */
	if (introPa) return S_HUM;   /* (Berit nynnar huvudtemat på rundvisningen) */
	if (moveOn() && hoistWorking()) return S_TUBA;
	if (rush == RUSH_UPP || rush == RUSH_NED) return S_RAG;
	if (rush == RUSH_LUNCH) return S_JAZZ;
	if (h >= 22 || h < 6.5) return S_BOX;
	if (h >= 18.6) return S_LOUNGE;
	return S_WALTZ;
}
static void schedule(int k, double now)
{
	const Stycke *P = &stycken[k];
	double st = 60.0 / P->bpm / 4;
	if (!slot[k].harNext || slot[k].next < now - 0.1) { slot[k].next = now + 0.05; slot[k].step = 0; slot[k].harNext = 1; }
	while (slot[k].next < now + AHEAD)
	{
		double swing = P->swing && slot[k].step % 4 == 2 ? P->swing * st : 0;
		int i, j;
		for (i = P->start[slot[k].step]; i < P->start[slot[k].step + 1]; i++)
		{
			const Ton *e = &P->ton[i];
			double dur = e->len * st;
			if (!e->nf) play(B_SLOT + k, e->inst, 0, slot[k].next + swing, dur);
			else for (j = 0; j < e->nf; j++) play(B_SLOT + k, e->inst, e->f[j], slot[k].next + swing, dur);
		}
		slot[k].step = (slot[k].step + 1) % P->nsteg;
		slot[k].next += st;
	}
}
static void trainSignal(double now, int want)
{
	const Stycke *P = want >= 0 ? &stycken[want] : &stycken[S_WALTZ];
	double beat = 60.0 / P->bpm, t = now + 0.05, at;
	if (want >= 0 && slot[want].harNext && slot[want].lvl > 0.3)
	{
		double st = beat / 4;
		int left = (4 - (slot[want].step % 4)) % 4;
		t = slot[want].next + left * st;
		if (t < now + 0.03) t += beat;
	}
	cue(C_TRAIN, t);
	at = t + (beat * 2 > 1.4 ? beat * 2 : 1.4);
	play(B_CUE, I_PULSE, P->ans[0], at, beat * 0.5);
	play(B_CUE, I_PULSE, P->ans[1], at + beat * 0.5, beat);
}
static void scoreGrid(Rutnat *g)
{
	int k;
	double lvl = 0.3;
	g->finns = 0;
	if (tid < hushUntil) return;
	for (k = 0; k < STYCKEN; k++)
	{
		if (!slot[k].harNext || slot[k].lvl <= lvl) continue;
		lvl = slot[k].lvl;
		g->finns = 1; g->next = slot[k].next; g->step = slot[k].step; g->st = 60.0 / stycken[k].bpm / 4; g->swing = stycken[k].swing;
	}
}
static void updateScore(int live, int house, double stationY, const LjudVy *v)
{
	double now = tid, dt = now - sLastNow;
	int want, k;
	if (dt < 0) dt = 0;
	if (dt > 0.1) dt = 0.1;
	sLastNow = now;
	if (!live || !primed)
	{
		heardWarn = S.warn.finns ? S.warn.t0 : -1; heardInc = S.lastInc.finns ? S.lastInc.id : -1;
		heardBrigade = S.brigade.finns ? S.brigade.t0 : -1; heardTrain = trainHere(); heardChaos = chaos_t0();
		primed = live;
	}
	if (live)
	{
		if (chaos_t0() >= 0 && chaos_t0() != heardChaos) { heardChaos = chaos_t0(); cue(C_CHAOS, now + 0.05); }   /* Murphys lag */
		if (S.warn.finns && S.warn.t0 != heardWarn) { heardWarn = S.warn.t0; cue(C_WARN, now + 0.05); }
		if (S.lastInc.finns && S.lastInc.id != heardInc) { heardInc = S.lastInc.id; cue(C_CLEAR, now + 0.05); }
		if (S.brigade.finns && S.brigade.t0 != heardBrigade) { heardBrigade = S.brigade.t0; hushUntil = now + HUSH_S; cue(C_BRIGADE, now + 0.6); }
	}
	want = live && house && now >= hushUntil ? current() : -1;
	for (k = 0; k < STYCKEN; k++)
	{
		int target = k == want;
		if (target) slot[k].lvl = slot[k].lvl + dt / FADE_S < 1 ? slot[k].lvl + dt / FADE_S : 1;
		else slot[k].lvl = slot[k].lvl - dt / (now < hushUntil ? 0.4 : FADE_S) > 0 ? slot[k].lvl - dt / (now < hushUntil ? 0.4 : FADE_S) : 0;
		slotMal[k] = slot[k].lvl * slot[k].lvl * (talarNu ? 0.3 : 1);
		if (!live || (slot[k].lvl == 0 && !target)) { slot[k].harNext = 0; continue; }
		schedule(k, now);
	}
	/* Stadsturen: guiden visslar när gruppen är i bild */
	{
		static double whistleAt;
		Person *g = S.tour.finns ? personById(S.tour.guide) : 0;
		int seen = g && g->guide && g->state != P_OFFICE && g->state != P_AWAY && K_FLOOR_Y(g->floor) > v->camY && K_FLOOR_Y(g->floor) - K_FLOOR_H < v->camY + v->viewH;
		if (live && seen) { if (now >= whistleAt) { cue(C_WHISTLE, now + 0.05); whistleAt = now + vrand(9, 15); } }
		else { double w = now + vrand(0.5, 2); if (w > whistleAt) whistleAt = w; }
	}
	/* tunnelbanan: tåget som stannar vid perrongen ger signal på slaget, och musiken svarar */
	{
		double x, doors;
		int st, har = tag_info(&x, &st, &doors) && st == 1;
		if (live && har && !heardTrain && V_STATION >= 0 && stationY > v->camY - 1.5 * FLOOR_H && stationY < v->camY + v->viewH + 1.5 * FLOOR_H) trainSignal(now, want);
		heardTrain = har;
	}
}

/* ---- kassetten i hissen (music.js) ---- */
#define KBPM 112.0
#define KSTEP (60 / KBPM / 4)
#define KAHEAD 0.2
#define KVOL 0.26
static double tape, kNext, kLastNow, lastV, dip;
static int kHarNext, kStep, carId = -1;
static Rutnat kGrid;
static void kVoice(int vag_, double f, double t, double dur, double vol, double vib)
{
	Rost *r = ny(vag_, f, t, B_KASSETT, 0);
	if (!r) return;
	r->env = E_ASR; r->vol = vol; r->dur = dur; r->att = 0.012; r->sus = 0.6; r->rel = 0.04; r->hold = 0.018;
	r->slut = r->t0 + dur + 0.25;
	if (vib) { r->vib = vib; r->vibHast = 5.5; r->vibIn = dur < 0.4 ? dur : 0.4; }
}
static void kHit(double t, double f, double q, double dur, double vol) { brus(B_KASSETT, t, f, q, dur, vol, 0); }
static void playStep(int i, double t, double k, double step)
{
	int j, n;
	for (j = kassett_start[i]; j < kassett_start[i + 1]; j++)
	{
		const Ton *e = &kassett_ton[j];
		double dur = e->len * step;
		switch (e->inst)
		{
		case K_MEL: kVoice(V_PULSE, e->f[0] * k, t, dur * 0.92, 0.16, 14); break;
		case K_BASS: kVoice(V_TRI, e->f[0] * k, t, dur * 0.85, 0.5, 0); break;
		case K_COMP: for (n = 0; n < e->nf; n++) kVoice(V_TRI, e->f[n] * k, t, dur * 0.7, 0.07, 0); break;
		case K_RIM: kHit(t, 1900, 6, 0.05, 0.35); break;
		default: kHit(t, 7000, 1.2, e->extra ? 0.06 : 0.035, e->extra ? 0.12 : 0.06); break;
		}
	}
}
static void updateMusic(Hiss *e, double panTo, double hush)
{
	double now = tid, dt = now - kLastNow, v, acc, wear, flutter, slow, k;
	if (dt < 0) dt = 0;
	if (dt > 0.1) dt = 0.1;
	kLastNow = now;
	if (!e)
	{
		kassFadeMal = 0; kassFadeTau = 0.15;
		kHarNext = 0; carId = -1; kGrid.finns = 0;
		return;
	}
	{
		int alive = S.power && e->mode != M_DEAD && e->mode != M_SNAPPED;
		tape = alive ? (tape + dt / 0.7 < 1 ? tape + dt / 0.7 : 1) : (tape - dt / 1.6 > 0 ? tape - dt / 1.6 : 0);
	}
	if (e->id != carId) { carId = e->id; kHarNext = 0; lastV = fabs(e->v) / K_VMAX; }
	if (!kHarNext || kNext < now - 0.1) { kNext = now + 0.05; kStep = (int)fmod(floor(now / KSTEP + e->id * 37), KASSETT_LEN); kHarNext = 1; }
	v = fabs(e->v) / K_VMAX;
	acc = dt > 0 ? (v - lastV) / dt : 0; lastV = v;
	{
		double a = acc * 30;
		if (a < -35) a = -35;
		if (a > 25) a = 25;
		dip += (a - dip) * (dt * 6 < 1 ? dt * 6 : 1);
	}
	wear = e->wear;
	flutter = (4 + wear * 40) * sin(now * 2 * PI * 0.6);
	slow = 1200 * log(tape > 0.05 ? tape : 0.05) / log(2.0);
	wowMal = slow + dip + flutter;
	kassLpMal = e->doorPhase != D_INGEN ? 5000 : 1300;
	kassPanMal = panTo;
	kassFadeMal = KVOL * (tape * 2 < 1 ? tape * 2 : 1) * hush * (talarNu ? 0.3 : 1); kassFadeTau = hush ? 0.2 : 0.08;
	k = pow(2, (e->freight ? -5 : e->express ? 2 : 0) / 12.0);
	while (tape > 0.08 && kNext < now + KAHEAD)
	{
		double st = KSTEP / tape, hopp = (wear - 0.08) * 0.8;
		if (hopp > 0.35) hopp = 0.35;
		if (kStep % 16 == 0 && vrand(0, 1) < (hopp > 0 ? hopp : 0))
		{
			kStep = (kStep - 8 + KASSETT_LEN) % KASSETT_LEN;
			wow = slow - 140;
			kNext += st * 2;
		}
		playStep(kStep, kNext, k, st);
		kStep = (kStep + 1) % KASSETT_LEN;
		kNext += st;
	}
	kGrid.finns = tape > 0.08 && hush > 0 && kHarNext; kGrid.next = kNext; kGrid.step = kStep; kGrid.st = KSTEP / (tape > 0 ? tape : 1); kGrid.swing = 0;
}

/* ================= varje bildruta (updateSound i sound.js) ================= */
static struct { int phase; double flash, last; int finns; } bil[HISSAR];
static double lastAny = -1;
static double heardWarnFx = -1, heardFire = -1, heardBrig = -1, heardStruck = -1, heardPolice = -1;

static double nearness(const Hiss *e, const LjudVy *v)
{
	double y = K_FLOOR_Y(e->pos) - K_CAR_H / 2, half = v->viewH / 2, cy = v->camY + half, out = fabs(y - cy) - half;
	return exp(-(out > 0 ? out : 0) / K_FLOOR_H / 2.5);
}
static double panOf(const Hiss *e)
{
	double mid = (LAND_X0 + W) / 2.0, half = (W - LAND_X0) / 2.0, p = (shaftCX(e->id) - mid) / half * 0.8;
	return p < -0.8 ? -0.8 : p > 0.8 ? 0.8 : p;
}
static void incidentSounds(void)
{
	if (S.warn.finns && S.warn.t0 != heardWarnFx)
	{
		heardWarnFx = S.warn.t0;
		switch (S.warn.type)
		{
		case INC_POWER: case INC_CRASH: buzz(); break;
		case INC_STORM: thunder(0); break;
		case INC_FAULT: case INC_HEAT: case INC_CABLE: case INC_PANIC: strain(S.warn.type); break;
		}
	}
	if (S.fire.finns && S.fire.t0 != heardFire) { heardFire = S.fire.t0; alarm(); }
	if (S.brigade.finns && S.brigade.t0 != heardBrig) { heardBrig = S.brigade.t0; siren(); }
	if (S.storm.finns && DEF(S.storm.struck) && S.storm.struck != heardStruck) { heardStruck = S.storm.struck; thunder(1); }
	if (S.heist.finns && S.heist.police && S.heist.policeAt != heardPolice) { heardPolice = S.heist.policeAt; siren(); }
}
void ljud_bildruta(const LjudVy *v)
{
	int k, still = v->paus, house;
	Hiss *lc;
	double now, at, gap;
	Rutnat sg;
	if (!pa) return;
	ljud_init();
	now = tid;
	incidentSounds();
	lc = v->lyssna >= 0 && v->lyssna < HISSAR ? &S.elevators[v->lyssna] : 0;
	{
		double hush = now < hushUntil ? 0 : 1;
		updateMusic(musik && !still ? lc : 0, lc ? panOf(lc) : 0, hush);
		house = !(musik && !still && lc);
		updateScore(musik && !still, house, K_FLOOR_Y(V_STATION), v);
	}
	if (!musik) sg.finns = 0; else if (lc) sg = kGrid; else scoreGrid(&sg);
	at = onGrid(now, &sg, 0.02);
	gap = sg.finns ? (2 * sg.st < 0.15 ? 0.15 : 2 * sg.st > 0.3 ? 0.3 : 2 * sg.st) : 0.2;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		Motor *m = &motor[k];
		double near = nearness(e, v), pan = panOf(e), vv = still || !S.power ? 0 : fabs(e->v) / K_VMAX, p = pitchOf(e), fl;
		int ph = e->doorPhase, was = bil[k].phase, flashUp;
		if (vv > 1) vv = 1;
		m->fMal = (42 + 38 * vv) * p;
		m->gMal = vv > 0.01 ? (0.04 + 0.1 * vv) * near : 0;
		m->panMal = pan;
		/* engångsljud: bara vid förändringar sedan förra bildrutan */
		fl = e->overloadFlash;
		if (!bil[k].finns) { bil[k].finns = 1; bil[k].phase = ph; bil[k].flash = fl; bil[k].last = -1; continue; }
		bil[k].phase = ph;
		flashUp = fl > bil[k].flash + 0.5; bil[k].flash = fl;
		if (still || near < MIN_NEAR) continue;
		if (flashUp) { buzzer(near, pan); bil[k].last = lastAny = now; continue; }
		if (now - bil[k].last < MIN_GAP || now - lastAny < ALL_GAP) continue;
		if (ph == D_OPENING && was != D_OPENING) { ding(e, near, pan, at, gap); door(e, 1, near, pan, at); }
		else if (ph == D_CLOSING && was != D_CLOSING) door(e, 0, near, pan, at);
		else if (ph == D_INGEN && was == D_CLOSING) thud(e, near, pan, at);
		else continue;
		bil[k].last = lastAny = now;
	}
}
