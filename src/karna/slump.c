/* Slumpströmmarna (rng.js). Alla tal räknas i 32 bitar utan tecken, och & 0xFFFFFFFF efter varje steg gör
 * att det blir rätt även där unsigned long är 64 bitar (macOS). Math.imul och >>> 0 i JS motsvaras av
 * multiplikation modulo 2^32. */
#include <math.h>
#include <string.h>

#include "slump.h"

#define M32 0xFFFFFFFFUL
#define MAX_STROMMAR 64

static Strom strommar[MAX_STROMMAR];
static int antal;
static u32 fro0 = 1;

static u32 mul(u32 a, u32 b) { return (a * b) & M32; }

/* FNV-1a över namnets tecken (Latin-1 = JS-strängens teckenkoder för svenska bokstäver) */
static u32 hash_namn(const char *namn)
{
	u32 h = 0x811c9dc5UL;
	const unsigned char *p;
	for (p = (const unsigned char *)namn; *p; p++) h = mul(h ^ *p, 0x01000193UL);
	return h;
}

static u32 seed_av(const char *namn)
{
	u32 z = (fro0 ^ hash_namn(namn)) & M32;
	z = mul(z ^ (z >> 16), 0x85ebca6bUL);
	z = mul(z ^ (z >> 13), 0xc2b2ae35UL);
	return (z ^ (z >> 16)) & M32;
}

void slump_seed(u32 fro)
{
	int i;
	fro0 = (fro & M32) ? (fro & M32) : 1;
	for (i = 0; i < antal; i++) strommar[i].s = seed_av(strommar[i].namn);
}

Strom *strom(const char *namn)
{
	Strom *s;
	int i;
	for (i = 0; i < antal; i++)
		if (strcmp(strommar[i].namn, namn) == 0) return 0; /* samma namn två gånger är ett fel, som i rng.js */
	if (antal == MAX_STROMMAR) return 0;
	s = &strommar[antal++];
	s->namn = namn;
	s->s = seed_av(namn);
	return s;
}

/* mulberry32 */
double s_rng(Strom *st)
{
	u32 t;
	st->s = (st->s + 0x6D2B79F5UL) & M32;
	t = st->s;
	t = mul(t ^ (t >> 15), t | 1);
	t = (t ^ ((t + mul(t ^ (t >> 7), t | 61)) & M32)) & M32;
	return (double)((t ^ (t >> 14)) & M32) / 4294967296.0;
}

double s_rand(Strom *s, double a, double b) { return a + s_rng(s) * (b - a); }
long s_randi(Strom *s, long a, long b) { return (long)floor(s_rand(s, a, b + 1)); }
long s_pick(Strom *s, long n) { return (long)floor(s_rng(s) * n); }

void s_shuffle(Strom *s, long *a, long n)
{
	long i, j, t;
	for (i = n - 1; i > 0; i--)
	{
		j = (long)floor(s_rng(s) * (i + 1));
		t = a[i]; a[i] = a[j]; a[j] = t;
	}
}
