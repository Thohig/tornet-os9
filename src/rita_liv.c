/*
 * Det som rör sig ovanpå stillbilden: motvikterna och linorna, hisskorgarna med passagerarna och folket i
 * hallarna. Översatt från pixcars.js (carGeom, drawRopesPx, drawCarPx, cabinPx), pixpeople.js (build,
 * personSprite, CARGO_ROWS), render.js (landPos, visX, carSlot) och pixfolk.js (drawHallPeople).
 *
 * Det som hör till incidenterna (rök, gnistor, nödljus, skyltar på korgarna), tankebubblorna, pratbubblorna,
 * namnbrickorna och personalen som syns i fönstren (kontrollrummet, receptionen, gondolen) kommer senare.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ritintern.h"
#include "beskriv.h"
#include "palett.h"
#include "karna/karna.h"

#define INK PAL_ink
#define PERSON_W 12
#define PERSON_H 24
#define FW 10
#define FH 22

double cabinKg(Hiss *e);
int liftLoadItem(void);
const char *moveItemFigur(int i);
int moveBlanketsOn(void);

static double anim;
/* huvudena som ritades i bildrutan (personHead): hallen och folket i fönstren */
#define MAXHUVUD 256
static struct { long id, x, y; } huvud[MAXHUVUD];
static int n_huvud;

/* ---------- figurerna ---------- */
typedef struct { long c[FH][FW]; } Figur;

static void set(Figur *f, int x, int y, long c) { if (x >= 0 && y >= 0 && x < FW && y < FH && c >= 0) f->c[y][x] = c; }
static void rect(Figur *f, int x0, int y0, int x1, int y1, long c)
{
	int x, y;
	for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) set(f, x, y, c);
}

/* build() i pixpeople.js: en människa ur utseendet; front = framifrån, frame = gångsteg 0-3 */
/* rånarnas luvor under kuppen (masked i pixpeople.js): satt inför bygg() */
static int maskNu;
static int masked(Person *p) { return p->robber && S.heist.finns && (S.heist.ph == KU_HOLD || S.heist.ph == KU_FLEE); }
/* ansiktet: rött när någon är riktigt sur (hot), grått efter röken (smoked) – personSprite i pixpeople.js */
static int byggHot, byggRok;
static void bygg(Figur *f, const Utseende *look, int front, int frame, int mood, int blink, int child)
{
	unsigned long hy_ = byggHot ? blanda(look->skin, 0xff4b3a, 0.55) : look->skin;
	long S_ = (long)(hy_ = byggRok ? blanda(hy_, 0x6b6b7a, 0.45) : hy_), s_ = (long)dark(hy_, 0.18), H_ = (long)look->hairC, h_ = (long)dark(look->hairC, 0.3);
	long T_ = (long)look->shirt, t_ = (long)dark(look->shirt, 0.25), R_ = (long)light(look->shirt, 0.45);
	long L_ = (long)look->pants, l_ = (long)dark(look->pants, 0.3), N_ = (long)look->tieC, B_ = 0x2a1d3a, E_ = INK, W_ = 0xffffff, M_ = 0x7a2033;
	int stride = !front && (frame == 1 || frame == 3);
	int head = child ? 6 : 1, bob = stride ? 1 : 0, hy = head + bob, ty = hy + 6, tl = child ? 4 : 7, hip = ty + tl, feet = FH - 1;
	int ex[2], mx[2], i, swing;
	memset(f, 0xff, sizeof(*f));   /* (-1 = tomt) */
	if (front)
	{
		rect(f, 2, hip + 1, 3, feet - 1, L_); rect(f, 6, hip + 1, 7, feet - 1, L_);
		rect(f, 1, feet, 3, feet, B_); rect(f, 6, feet, 8, feet, B_);
	}
	else if (!stride)
	{
		rect(f, 2, hip + 1, 3, feet - 1, l_); rect(f, 5, hip + 1, 6, feet - 1, L_);
		rect(f, 2, feet, 4, feet, B_); rect(f, 5, feet, 7, feet, B_);
	}
	else
	{
		long fwd = frame == 1 ? L_ : l_, back = frame == 1 ? l_ : L_;
		int n = feet - hip - 1;
		for (i = 0; i < n; i++)
		{
			int y = hip + 1 + i, k = (int)floor((i * 3.0) / n);
			rect(f, 1 - k + 2, y, 2 - k + 2, y, back);
			rect(f, 5 + k, y, 6 + k, y, fwd);
		}
		rect(f, 0, feet, 2, feet, B_); rect(f, 7, feet, 9, feet, B_);
	}
	if (look->hair == 6) { rect(f, 1, hy - 1, 8, hy + 3, H_); rect(f, 0, hy + 1, 9, hy + 2, H_); }
	if (look->hair == 5) { if (front) { rect(f, 1, hy + 1, 1, hy + 7, H_); rect(f, 8, hy + 1, 8, hy + 7, H_); } else rect(f, 1, hy + 1, 2, hy + 7, h_); }
	if (look->acc == 5 && !front) rect(f, 0, ty + 1, 1, ty + tl - 2, 0xff5d52);
	rect(f, 2, ty, 7, hip - 1, T_);
	if (front) { rect(f, 1, ty + 1, 1, hip - 2, t_); rect(f, 8, ty + 1, 8, hip - 2, t_); }
	else rect(f, 2, ty, 2, hip - 1, t_);
	if (look->stripe) rect(f, front ? 2 : 3, ty + 2, 7, ty + 2, R_);
	if (look->tie && !child)
	{
		int tx = front ? 4 : 6;
		rect(f, tx, ty, front ? tx + 1 : tx, ty + 3, N_); set(f, tx, ty + 4, N_);
	}
	rect(f, 2, hip, 7, hip, l_);
	swing = !front && stride ? (frame == 1 ? 1 : -1) : 0;
	if (front) { set(f, 1, hip - 1, S_); set(f, 8, hip - 1, S_); }
	else
	{
		rect(f, 4 + swing, ty + 1, 5 + swing, hip - 2, t_);
		rect(f, 4 + swing, hip - 1, 5 + swing, hip - 1, S_);
		if (look->acc == 1) rect(f, 4 + swing, hip, 7 + swing, hip + 2, 0x8a5a2b);
		if (look->acc == 2) { rect(f, 7, ty + 2, 8, ty + 4, 0xffffff); set(f, 7, ty + 3, 0xff4fa3); set(f, 8, ty + 3, 0xff4fa3); }
	}
	rect(f, 2, hy, 7, hy + 5, S_);
	rect(f, 3, hy + 5, 6, hy + 5, s_);
	ex[0] = front ? 3 : 4; ex[1] = 6; mx[0] = front ? 4 : 5; mx[1] = front ? 5 : 6;
	if (look->acc == 3) rect(f, ex[0] - 1, hy + 2, ex[1] + 1, hy + 2, E_);
	else if (blink) { set(f, ex[0], hy + 2, s_); set(f, ex[1], hy + 2, s_); }
	else { set(f, ex[0], hy + 2, E_); set(f, ex[1], hy + 2, E_); }
	if (mood >= 1) { set(f, ex[0], hy + 1, E_); set(f, ex[1], hy + 1, E_); if (mood == 2) set(f, ex[0] + (front ? -1 : 0), hy + 1, h_); }
	if (mood == 0) { set(f, mx[0], hy + 4, M_); set(f, mx[1], hy + 4, M_); set(f, mx[0] - 1, hy + 3, s_); set(f, mx[1] + 1, hy + 3, s_); }
	else if (mood == 1) { set(f, mx[0], hy + 4, E_); set(f, mx[1], hy + 4, E_); }
	else { rect(f, mx[0], hy + 3, mx[1], hy + 4, E_); set(f, mx[0], hy + 3, W_); }
	/* rånarnas luvor: svart över hela huvudet, bara ögonen syns */
	if (maskNu)
	{
		rect(f, 2, hy - 1, 7, hy + 5, 0x1b1b22); rect(f, ex[0] - 1, hy + 2, ex[1] + 1, hy + 2, S_);
		set(f, ex[0], hy + 2, E_); set(f, ex[1], hy + 2, E_);
		return;
	}
	switch (look->hair)
	{
	case 0: set(f, 3, hy, (long)light(look->skin, 0.5)); break;
	case 1: rect(f, 2, hy - 1, 7, hy, H_); set(f, 2, hy + 1, h_); if (front) set(f, 7, hy + 1, h_); break;
	case 2: case 5:
		rect(f, 2, hy - 1, 7, hy, H_); set(f, 2, hy + 1, H_); set(f, front ? 7 : 3, hy + 1, h_);
		if (!front) set(f, 7, hy + 1, H_);
		break;
	case 3:
		rect(f, 2, hy, 7, hy, H_); set(f, 2, hy - 1, H_); set(f, 4, hy - 1, H_); set(f, 6, hy - 1, H_);
		set(f, front ? 8 : 1, hy - 1, h_); set(f, 2, hy + 1, h_);
		break;
	case 4:
	{
		long C = (long)look->tieC;
		rect(f, 2, hy - 1, 7, hy, C); set(f, 4, hy - 1, (long)light(C, 0.4));
		if (front) rect(f, 1, hy + 1, 8, hy + 1, (long)dark(C, 0.25)); else rect(f, 5, hy + 1, 9, hy + 1, (long)dark(C, 0.25));
		break;
	}
	case 6: rect(f, 1, hy - 1, 8, hy, H_); break;
	}
	if (look->acc == 4)
	{
		rect(f, 2, hy - 1, 7, hy - 1, E_);
		if (front) { rect(f, 1, hy + 1, 1, hy + 3, 0x36c5d6); rect(f, 8, hy + 1, 8, hy + 3, 0x36c5d6); }
		else rect(f, 2, hy + 1, 3, hy + 3, 0x36c5d6);
	}
}

/* en färg i skugga (CSS brightness(k)) */
static unsigned long ljus(unsigned long c, double k)
{
	unsigned long r = (unsigned long)((c >> 16 & 255) * k), g = (unsigned long)((c >> 8 & 255) * k), b = (unsigned long)((c & 255) * k);
	return r << 16 | g << 8 | b;
}
static void punkt(long x, long y, unsigned long c, double alfa, double k)
{
	if (k < 1) c = ljus(c, k);
	if (alfa >= 1) R(x, y, 1, 1, c); else RA(x, y, 1, 1, c, alfa);
}

/* figuren (12 × 24 med svart kontur) med övre vänstra hörnet i (px, py); dir < 0 = spegelvänd */
/* mobilen vid örat för den som ringer (phoneOn): teknikern som ringer hissjouren och guiden som ringer efter en
 * vikarie; (px, py) = figurens övre vänstra hörn, dir = sidovyns riktning (0 = framifrån) */
static long callX, callY;
static int callSyns;
static void mobilen(Person *p, long px, long py, int dir)
{
	long hx, hy;
	if (!((S.techCall.finns && S.techCall.by == p->id && S.t < S.techCall.until) || visning_ringer(p->id))) return;
	hx = dir ? px + PERSON_W / 2 + (dir > 0 ? 1 : -3) : px + PERSON_W - 4; hy = py + 3;
	R(hx - 1, hy - 1, 4, 8, INK); R(hx, hy, 2, 6, 0x3a3f4a); R(hx, hy + 1, 2, 2, 0x7cf06b); R(hx + 1, hy - 4, 1, 3, INK);
	callSyns = 1; callX = hx + 1; callY = hy;
}
/* en person: röken följer med alltid, det röda ansiktet bara där JS ger hot (hotOf) */
static int hotOf(Person *p) { return p->mood == 2 && sin(anim * 8 + p->id) > 0; }
static void byggP(Figur *f, Person *p, int front, int frame, int mood, int blink, int hot)
{
	byggHot = hot; byggRok = p->smoked;
	bygg(f, &p->look, front, frame, mood, blink, p->child);
	byggHot = 0; byggRok = 0;
}
static void rita_figur(long px, long py, const Figur *f, int dir, double alfa, double k)
{
	int x, y, d;
	static const int nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	for (y = 0; y < FH; y++) for (x = 0; x < FW; x++)
	{
		if (f->c[y][x] < 0) continue;
		for (d = 0; d < 4; d++)
		{
			int nx = x + nb[d][0], ny = y + nb[d][1];
			if (nx < 0 || ny < 0 || nx >= FW || ny >= FH || f->c[ny][nx] < 0)
			{
				int sx = 1 + nx;
				punkt(px + (dir < 0 ? PERSON_W - 1 - sx : sx), py + 1 + ny, INK, alfa, k);
			}
		}
	}
	for (y = 0; y < FH; y++) for (x = 0; x < FW; x++)
	{
		int sx = 1 + x;
		if (f->c[y][x] < 0) continue;
		punkt(px + (dir < 0 ? PERSON_W - 1 - sx : sx), py + 1 + y, (unsigned long)f->c[y][x], alfa, k);
	}
}

static int blinkOf(Person *p) { return sin(anim * 0.9 + p->id * 1.7) > 0.985; }

/* porträttet i panelen (drawPortrait i hud.js): figuren framifrån med konturen, som färger; -1 = genomskinligt */
void rita_portratt(Person *p, long ut[PORTRATT_H][PORTRATT_B])
{
	Figur f;
	int x, y, d;
	static const int nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	byggP(&f, p, 1, 0, p->dead ? 0 : p->mood, 0, 0);
	for (y = 0; y < PORTRATT_H; y++) for (x = 0; x < PORTRATT_B; x++) ut[y][x] = -1;
	for (y = 0; y < FH; y++) for (x = 0; x < FW; x++)
	{
		if (f.c[y][x] < 0) continue;
		for (d = 0; d < 4; d++)
		{
			int nx = x + nb[d][0], ny = y + nb[d][1];
			if (nx < 0 || ny < 0 || nx >= FW || ny >= FH || f.c[ny][nx] < 0) ut[1 + ny][1 + nx] = INK;
		}
	}
	for (y = 0; y < FH; y++) for (x = 0; x < FW; x++) if (f.c[y][x] >= 0) ut[1 + y][1 + x] = f.c[y][x];
}

/* en person med eget humör (folket i fönstren ritas med en egen figur, winFig i JS) */
void rita_person(Person *p, long px, long py, int front, int frame, int dir, int mood, int blink)
{
	Figur f;
	maskNu = masked(p); byggRok = p->smoked; bygg(&f, &p->look, front, frame, mood, blink, 0); byggRok = 0;
	rita_figur(px, py, &f, dir, 1, 1);
	if (n_huvud < MAXHUVUD) { huvud[n_huvud].id = p->id; huvud[n_huvud].x = px + PERSON_W / 2; huvud[n_huvud].y = py; n_huvud++; }   /* (folket i fönstren: småprat och walkie-talkie) */
}

/* en figur ur ett utseende (fotgängarna på gatan har inget Person) */
void rita_utseende(const void *lk, long px, long py, int front, int frame, int dir, int mood, int child)
{
	Figur f;
	const Utseende *look = (const Utseende *)lk;
	maskNu = 0; bygg(&f, look, front, frame, mood, 0, child);
	rita_figur(px, py, &f, dir, 1, 1);
}

/* ---------- lasten ---------- */
static const char *lastNamn(Person *p)
{
	switch (p->cargo.kind)
	{
	case LAST_PORTFOLJ: return "portf\232lj";
	case LAST_RYGGSACK: return "ryggs\212ck";
	case LAST_RESVASKA: return "resv\212ska";
	case LAST_STADVAGN: return "st\212dvagn";
	case LAST_VERKTYGSLADA: case LAST_SERVICEVASKA: return "verktygsl\214da";
	case LAST_PIZZA: return "pizza";
	case LAST_BALLONGER: return "ballonger";
	case LAST_TARTA: return "t\214rta";
	case LAST_MOBEL: return p->cargo.figur;
	case LAST_FILTAR: return "filtar";
	case LAST_PAKET: return "paket";
	case LAST_VASKA: return "v\212ska";
	case LAST_BAR: return "b\214r";
	case LAST_BARP: return "b\214rP";
	case LAST_GULD: return "guld";
	}
	return 0;   /* (pudlarna går i koppel: hund) */
}
static const Lastfigur *lastfigur(const char *namn)
{
	int i;
	if (!namn) return 0;
	for (i = 0; i < LASTFIGURER; i++) if (strcmp(lastfigurer[i].namn, namn) == 0) return &lastfigurer[i];
	return 0;
}
/* hundar i koppel (DOGS i pixfolk.js): lastsorten -> figurernas namn (gång, gång2, S = sitter, F = framifrån) */
static const char *hund(Person *p) { return p->dog ? "pudel" : p->cargo.kind == LAST_PUDEL ? "pudel" : p->cargo.kind == LAST_RAGGIG ? "ragg" : 0; }
static const Lastfigur *lastfigur(const char *namn);
static const Lastfigur *hundfigur(const char *bas, const char *slut)
{
	char n[16];
	snprintf(n, sizeof(n), "%s%s", bas, slut);
	return lastfigur(n);
}
/* "VOV!" över hunden, om det finns plats (bark) */
static void skall(long cx, long y)
{
	static const int STEG[2] = { 0, -8 };
	long w = text_w("VOV!") + 2;
	if (plats_hitta(cx - w / 2, y - 7, w, 7, STEG, 2) != -9999) rtext(cx, y - 6, "VOV!", 0xffffff, MITTEN, INK);
}
/* lasten med fötterna (cx, cy): åt höger dx från mitten, spegelvänd åt vänster */
static void rita_last(const Lastfigur *L, long cx, long cy, int dir, double alfa)
{
	int w = L->w + 2, h = L->h + 2, x, y, d;
	long ox = dir < 0 ? -L->dx - w : L->dx, x0 = cx + ox, y0 = cy - h + 1 - L->lift;
	static const int nb[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	for (y = 0; y < L->h; y++) for (x = 0; x < L->w; x++)
	{
		if (L->pix[y * L->w + x] < 0) continue;
		for (d = 0; d < 4; d++)
		{
			int nx = x + nb[d][0], ny = y + nb[d][1];
			if (nx < 0 || ny < 0 || nx >= L->w || ny >= L->h || L->pix[ny * L->w + nx] < 0)
			{
				int sx = 1 + nx;
				punkt(x0 + (dir < 0 ? w - 1 - sx : sx), y0 + 1 + ny, INK, alfa, 1);
			}
		}
	}
	for (y = 0; y < L->h; y++) for (x = 0; x < L->w; x++)
	{
		long c = L->pix[y * L->w + x];
		int sx = 1 + x;
		if (c < 0) continue;
		punkt(x0 + (dir < 0 ? w - 1 - sx : sx), y0 + 1 + y, (unsigned long)c, alfa, 1);
	}
}

/* en lastfigur med övre vänstra hörnet i (x, y), som drawImage(cargoSprite(...).c, x, y) */
int lastfigur_storlek(const char *namn, int *w, int *h)
{
	const Lastfigur *L = lastfigur(namn);
	if (!L) return 0;
	*w = L->w + 2; *h = L->h + 2;
	return 1;
}
void rita_lastfigur(const char *namn, long x, long y, int dir)
{
	const Lastfigur *L = lastfigur(namn);
	if (!L) return;
	rita_last(L, x - (dir < 0 ? -L->dx - (L->w + 2) : L->dx), y + (L->h + 2) - 1 + L->lift, dir, 1);
}

/* ---------- LED-siffrorna ---------- */
static int led_kod(char ch) { return (unsigned char)ch; }
static const Ledtecken *ledtecken_for(int kod)
{
	int i;
	if (kod >= 'a' && kod <= 'z') kod -= 32;
	for (i = 0; i < LEDTECKEN; i++) if (ledtecken[i].kod == kod) return &ledtecken[i];
	return 0;
}
static void led_pixlar(long x, long y, const char *s, unsigned long c, int dx, int dy)
{
	for (s = oversatt_bild(s); *s; s++)
	{
		const Ledtecken *t = ledtecken_for(led_kod(*s));
		int i, r;
		if (!t) continue;
		for (r = 0; r < 7; r++) for (i = 0; i < t->w; i++) if (t->rad[r] & (1 << (t->w - 1 - i))) R(x + i + dx, y + r + dy, 1, 1, c);
		x += t->w + 1;
	}
}
int led_w(const char *s)
{
	int w = 0, n = 0;
	for (s = oversatt_bild(s); *s; s++) { const Ledtecken *t = ledtecken_for(led_kod(*s)); if (t) { w += t->w + 1; n++; } }
	return n ? w - 1 : 0;
}
int led(long x, long y, const char *s, unsigned long c, unsigned long skugga)
{
	if (skugga != 0xFFFFFFFFUL) led_pixlar(x, y, s, skugga, 1, 1);
	led_pixlar(x, y, s, c, 0, 0);
	return led_w(s) + 1;
}

/* ---------- hissarna ---------- */
#define CW (CAR_W_ / PX)
#define CHH (CAR_H / PX)
#define CAR_W_ (SHAFT_W - 8)

static int topF(int e) { return hissdata[e].topF; }
static double shaftTop(int e) { return FLOOR_Y(topF(e) + 1) + 4; }
static double shaftBot(int e) { return FLOOR_Y(hissdata[e].minF) + 4; }

typedef struct { long x, yb, yt; int top; double lv; } Korg;

static int carGeom(Hiss *e, Korg *G)
{
	G->lv = e->level * 2.5;
	G->x = X(hissdata[e->id].shaftX + 4);
	G->top = e->deck2 ? 1 : 0;
	G->yb = Y(FLOOR_Y(e->pos + G->lv) - 4);
	G->yt = Y(FLOOR_Y(e->pos + G->top + G->lv) - 4) - CHH;
	return !(G->yt > yta->h + 40 || G->yb < -40);
}
static long ybOf(Hiss *e, Korg *G, int k) { return Y(FLOOR_Y(e->pos + k + G->lv) - 4); }

/* korgarnas skyltar bokar sin plats innan korgarna och folket ritas (reserveCarSigns): överkanten med namnet och
 * vågen, dubbeldäckarnas däckskylt och skyltarna ovanför och mitt på korgen */
static void boka_korgskyltar(void)
{
	int k, d;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		Korg G;
		if (!carGeom(e, &G)) continue;
		plats_boka(G.x, G.yt, CW, 9);
		for (d = 0; d < G.top; d++) plats_boka(G.x + 2, ybOf(e, &G, d) - CHH + 1, text_w(d ? "\205VRE D\200CK" : "NEDRE D\200CK") + 2, 7);
		rita_inc_boka_korg(e, G.x, CW, CHH, G.yt);
	}
}
static void rita_linor(Hiss *e)
{
	Korg G;
	long st, sb, cwY, cwX, x, cw = CW, k;
	double span, frac;
	static const int dxs[4] = { -6, -2, 2, 6 };
	if (e->facade || !carGeom(e, &G)) return;
	x = G.x;
	span = e->maxF - e->minF > 1 ? e->maxF - e->minF : 1;
	frac = (e->pos - e->minF) / span;
	st = Y(shaftTop(e->id)); sb = Y(shaftBot(e->id));
	cwX = X(hissdata[e->id].shaftX + SHAFT_W - 15);
	cwY = jr(st + 4 + frac * (sb - st - 23 - 8));
	/* (avslitna linor vid linbrott och linor som svänger i stormen: rita_inc.c) */
	if (!rita_inc_linor_alla(e, x, cw, st, sb, cwX, cwY, G.yt))
	{
		R(cwX + 2, st, 1, cwY - st, INK);
		box(cwX, cwY, 5, 23, PAL_basement);
		for (k = 1; k < 5; k++) R(cwX + 1, cwY + k * 4, 3, 1, 0x4a4170);
		for (k = 0; k < 4; k++) R(x + cw / 2 + dxs[k], st, 1, G.yt - st, INK);
		R(x + cw / 2 - 9, G.yt - 4, 19, 1, INK); R(x + cw / 2 - 9, G.yt - 4, 1, 4, INK); R(x + cw / 2 + 9, G.yt - 4, 1, 4, INK);
	}
	rita_inc_linor(e, x, cw, st, G.yt);
}

/* platserna i korgen: bakre raden (0-3) och främre (4-7); hörnen först */
static double carSlotX(int i) { return i < 4 ? 12 + i * (CAR_W_ - 24) / 3.0 : 16 + (i - 4) * (CAR_W_ - 32) / 3.0; }
static const int CORNERS[8] = { 0, 3, 1, 2, 4, 7, 5, 6 };

static void hyttfigur(Person *p, long px, long py, long ix, long iw, int back)
{
	const char *ln = p->cargo.kind && p->cargo.kind != LAST_RYGGSACK ? lastNamn(p) : 0;
	const Lastfigur *L = lastfigur(ln);
	long cx = px + PERSON_W / 2, cy = py + PERSON_H - 1;
	int ldir = cx > ix + iw / 2 ? -1 : 1, resvaska = p->cargo.kind == LAST_RESVASKA;
	Figur f;
	if (L && resvaska) rita_last(L, cx, cy, ldir, 1);
	maskNu = masked(p); byggP(&f, p, 1, 0, p->mood, blinkOf(p), hotOf(p));
	rita_figur(px, py, &f, 1, 1, back ? 0.82 : 1);
	mobilen(p, px, py, 0);
	if (L && !resvaska) rita_last(L, cx, cy, ldir, 1);
}

static void cabinPx(Hiss *e, int k, long x, long yb, unsigned long body, int head)
{
	long cw = CW, chh = CHH, yt = yb - chh, ix = x + 2, iy = yt + 9, iw = cw - 4, ih = chh - 11, half, open, n;
	unsigned long inner = e->facade ? PAL_cabinGlass : e->freight ? PAL_cabinFreight : PAL_cabin, sh;
	int worn, i, j, side;
	Person *ps[64];
	int slot[64], np = 0;
	R(x, yt + (e->facade ? 2 : 0), cw, chh - (e->facade ? 2 : 0), INK);
	if (e->facade) { R(x + 2, yt, cw - 4, 2, INK); R(x + 1, yt + 1, cw - 2, 1, INK); }
	R(x + 1, yt + 1, cw - 2, chh - 2, body);
	R(x + 1, yt + 1, cw - 2, 1, light(body, 0.4)); R(x + 1, yb - 2, cw - 2, 1, dark(body, 0.3));
	R(ix - 1, iy - 1, iw + 2, ih + 2, INK);
	R(ix, iy, iw, ih, inner);
	R(ix, iy + ih - 6, iw, 6, dark(inner, 0.12));
	if (e->freight && moveBlanketsOn())
	{
		long yy, xx;
		R(ix, iy, iw, ih - 6, 0x3f5f9f);
		for (yy = 0; yy < ih - 6; yy += 6) for (xx = (yy / 6) % 2 ? 3 : 0; xx < iw; xx += 6) R(ix + xx, iy + yy, 3, 3, 0x5577b8);
	}
	else if (e->freight) for (n = 0; n < 4; n++) RA(ix, iy + 5 + n * 8, iw, 1, 0x1b1033, 0.18);
	else for (n = 1; n < 4; n++) R(ix + n * jr(iw / 4.0), iy, 1, ih - 6, dark(inner, 0.08));
	if (e->facade) { line(ix + 3, iy + ih - 3, ix + 10, iy + 3, 0xffffff); line(ix + 7, iy + ih - 3, ix + 14, iy + 3, 0xffffff); }
	worn = (int)floor((e->wear < 0 ? 0 : e->wear > 1 ? 1 : e->wear) * 18);
	for (i = 0; i < worn; i++)
	{
		long hh = (e->id * 31 + k * 17 + i * 53) % 211;
		R(ix + 1 + (hh % (iw - 4)), iy + ih - 5 + (hh % 5), i % 3 ? 3 : 2, 1, i % 2 ? dark(inner, 0.55) : 0x8a6a46);
	}
	/* passagerarna: bakre raden först (en stabil sortering på om platsen är i främre raden) */
	klipp(ix, iy, iw, ih);
	for (i = 0; i < e->npass; i++)
	{
		Person *p = e->passengers[i];
		if (e->deck2 && p->deck != k) continue;
		ps[np] = p; slot[np] = CORNERS[np % 8]; np++;
	}
	for (j = 0; j < 2; j++)
		for (i = 0; i < np; i++)
		{
			int back = slot[i] < 4;
			if ((j == 0) != back || ps[i]->dog) continue;   /* (den lösa hunden sitter på golvet, nedan) */
			hyttfigur(ps[i], x + jr(carSlotX(slot[i]) / PX) - PERSON_W / 2 + (back ? 0 : 2), yb - (back ? 7 : 1) - PERSON_H, ix, iw, back);
		}
	/* pudlar i korgen sitter längst fram vid matte/husses fötter */
	for (i = 0; i < np; i++)
	{
		const char *hn = hund(ps[i]);
		const Lastfigur *D = hn ? hundfigur(hn, "F") : 0;
		long px, py;
		if (!D) continue;
		px = x + jr(carSlotX(slot[i]) / PX) + 2; py = yb - 1 - (D->h + 2);
		rita_last(D, px - D->dx, yb - 2 + D->lift, 1, 1);
		if (sin(anim * 0.8 + ps[i]->id * 2.3) > 0.97) skall(px + 4, py);
	}
	if (k == 0 && e->mode == M_LIFT && liftLoadItem() >= 0)
	{
		const Lastfigur *L = lastfigur(moveItemFigur(liftLoadItem()));
		if (L) rita_last(L, x + jr((cw - (L->w + 2)) / 2.0) - L->dx, yb - 2 + L->lift, 1, 1);
	}
	if (k == 0 && e->mode == M_SERVICE && e->techId != SAKNAS)
	{
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			Figur f;
			if (p->id != e->techId || p->state != P_OFFICE || p->floor != e->floor) continue;
			maskNu = masked(p); byggP(&f, p, 1, 0, p->mood, blinkOf(p), 0);
			rita_figur(x + jr(cw / 2.0) - PERSON_W / 2 + (sin(anim * 3) > 0 ? 1 : 0), yb - 1 - PERSON_H, &f, 1, 1, 1);
		}
	}
	klipp_av();
	/* dörrarna av tonat glas */
	half = iw / 2;
	open = jr(half * (1 - e->door));
	if (open > 0)
		for (side = 0; side < 2; side++)
		{
			long px = side ? ix + iw - open : ix;
			RA(px, iy, open, ih, 0xc0c0c0, 0.4);
			RA(px, iy + ih - 7, open, 7, 0x969696, 0.8);
			R(px, iy, open, 1, PAL_doorTop);
			R(side ? px : px + open - 1, iy, 1, ih, PAL_doorEdge);
			if (open > 4) RA(side ? px + 2 : px + open - 3, iy + 3, 1, ih - 12 < 10 ? ih - 12 : 10, 0xffffff, 0.6);
		}
	if (e->sleep) RA(ix, iy, iw, ih, 0x140e3c, 0.45);
	sh = dark(body, 0.65);
	if (!head) { rtext(x + 3, yt + 2, k ? "\205VRE D\200CK" : "NEDRE D\200CK", 0xffffff, VANSTER, (long)sh); return; }
	{
		char ks[16];
		double kg = cabinKg(e);
		long nw = led(x + 2, yt + 1, e->name, 0xffffff, sh), kw;
		unsigned long hot = kg > e->ratedKg ? 0xff5d52 : kg >= e->ratedKg * K_FULL_LOAD ? 0xff9f1c : 0xffd23f;
		double fr;
		if (e->dir && e->state == H_MOVING) { char pil[2]; pil[0] = (char)(e->dir > 0 ? 1 : 2); pil[1] = 0; led(x + 3 + nw, yt + 1, pil, 0xffffff, sh); }
		{
			long v = jr(kg), m = 0;
			char tmp[16];
			do { tmp[m++] = (char)('0' + v % 10); v /= 10; } while (v);
			for (i = 0; i < m; i++) ks[i] = tmp[m - 1 - i];
			ks[m] = 0;
		}
		kw = text_w(ks) + text_w("KG") + 6;
		box(x + cw - kw - 1, yt + 1, kw, 8, 0x101418);
		rtext(x + cw - kw + 2, yt + 1, ks, hot, VANSTER, -1);
		rtext(x + cw - 3, yt + 1, "KG", 0x8a8f99, HOGER, -1);
		fr = kg / e->ratedKg < 1 ? kg / e->ratedKg : 1;
		RA(ix, yb - 3, iw, 2, 0x1b1033, 0.6);
		R(ix, yb - 3, jr(iw * fr), 2, kg > e->ratedKg ? 0xff2d55 : kg >= e->ratedKg * K_FULL_LOAD ? 0xff8c42 : 0x7cf06b);
	}
}

/* myror: en streckad ram som rör sig (den man följer) */
void ants(long x, long y, long w, long h, unsigned long c)
{
	long o = (long)(anim * 8) % 4, i;
	for (i = 0; i < w; i++) if ((i + o) % 4 < 2) { R(x + i, y, 1, 1, c); R(x + w - 1 - i, y + h - 1, 1, 1, c); }
	for (i = 0; i < h; i++) if ((i + o) % 4 < 2) { R(x + w - 1, y + i, 1, 1, c); R(x, y + h - 1 - i, 1, 1, c); }
}

static void rita_korg(Hiss *e, int follow)
{
	Korg G;
	unsigned long body;
	int off, k;
	if (!carGeom(e, &G)) return;
	off = e->off || e->mode == M_LOCKED || e->sleep || e->zoneLock || e->mode == M_BROKEN || e->mode == M_SNAPPED || e->mode == M_SERVICE
		|| e->hold || e->hot || e->windLock;
	body = off ? PAL_carOff : hissdata[e->id].farg;
	if (e->deck2)
	{
		long y0 = ybOf(e, &G, 1), y1 = G.yb - CHH, kk;
		R(G.x, y0 - 1, CW, y1 - y0 + 2, INK); R(G.x + 1, y0, CW - 2, y1 - y0, dark(body, 0.35));
		for (kk = 0; kk < CW - 8; kk += 8)
		{
			line(G.x + 2 + kk, y0, G.x + 8 + kk, y1 - 1, dark(body, 0.6));
			line(G.x + 8 + kk, y0, G.x + 2 + kk, y1 - 1, dark(body, 0.6));
		}
	}
	for (k = 0; k <= G.top; k++) cabinPx(e, k, G.x, ybOf(e, &G, k), body, k == G.top);
	if (follow == e->id) ants(G.x - 3, G.yt - 3, CW + 6, G.yb - G.yt + 6, 0x7dff9a);
	if (e->sleep)
		for (k = 0; k < 3; k++)
		{
			double kk = fmod(anim * 0.5 + k / 3.0, 1);
			rita_alfa = 1 - kk;   /* (tonar ut, och det tredje Z:t är dubbelt så stort) */
			if (k == 2) rtext_skala(G.x + CW / 2 + 3 + jr(kk * 7), G.yt - 3 - jr(kk * 13), "Z", 0xbfeaff, VANSTER, INK, 2);
			else rtext(G.x + CW / 2 + 3 + jr(kk * 7), G.yt - 3 - jr(kk * 13), "Z", 0xbfeaff, VANSTER, INK);
			rita_alfa = 1;
		}
	rita_inc_korg(e, G.x, CW, CHH, G.yt, G.yb);   /* hissfelen, linbrottet och skyltarna (rita_inc.c) */
}

/* ---------- folket i hallarna (landPos i render.js) ---------- */
#define QA 60.0
static double visX(double x)
{
	double qb = K_WAIT_X1 - DOOR_X, d = K_WAIT_X1 - x, r;
	if (d <= QA) return x;
	r = qb - QA;
	return K_WAIT_X1 - (QA + r * (1 - exp(-(d - QA) / r)));
}
static int shown(int st) { return st == P_TOQUEUE || st == P_WAIT || st == P_BOARDING || st == P_EXITING || st == P_STAIRS || st == P_PLATFORM; }
static int inWindow(Person *p) { return p->state == P_OFFICE && p->spot && p->spot->win && p->spot->win != SYNS_HALL; }
static double klamp(double v, double a, double b) { return v < a ? a : v > b ? b : v; }

typedef struct { double x, a; int dir, face; } Syns;

static int landPos(Person *p, Syns *out)
{
	double vx, a = 1;
	if (p->state == P_OFFICE && p->spot && p->spot->win == SYNS_HALL)
	{
		double hx = p->spot->x;
		p->syn.har = 1; p->syn.state = p->state; p->syn.floor = p->floor; p->syn.vis = 1; p->syn.vx = hx; p->syn.win = 1;
		out->x = hx; out->a = 1; out->dir = 0; out->face = 0;
		return 1;
	}
	if (p->state == P_RIDE || !shown(p->state))
	{
		int vis = p->state == P_RIDE, win = inWindow(p);
		if (p->syn.har) { p->syn.state = p->state; p->syn.vis = (char)vis; p->syn.floor = p->floor; p->syn.win = (char)win; if (win) p->syn.vx = p->spot->x; }
		else { p->syn.har = 1; p->syn.state = p->state; p->syn.floor = p->floor; p->syn.vis = (char)vis; p->syn.vx = win ? p->spot->x : DOOR_X; p->syn.win = (char)win; }
		return 0;
	}
	if (!p->syn.har || p->syn.state != p->state || (p->syn.floor != p->floor && p->syn.state != P_RIDE))
	{
		int prev = (!p->syn.har && p->fromTrain) || (p->syn.har && (p->syn.state == P_RIDE || ((p->syn.vis || p->syn.win) && p->syn.floor == p->floor)));
		double vx0 = !prev ? DOOR_X : (!p->syn.har || p->syn.state == P_RIDE) ? p->x : p->syn.vx;
		p->syn.har = 1; p->syn.state = p->state; p->syn.floor = p->floor; p->syn.vis = 0; p->syn.vx = vx0; p->syn.x0 = p->x; p->syn.vx0 = vx0;
		p->syn.fromDoor = (char)!prev; p->syn.win = 0;
	}
	if (p->state == P_WAIT || p->state == P_PLATFORM) vx = visX(p->x);
	else
	{
		int toWin = p->state == P_EXITING && p->spot && p->spot->win;
		int toDoor = (p->state == P_EXITING && !p->toTrain && !toWin) || p->state == P_STAIRS;
		double vxT, Dw, t, from, to, f, u;
		if (p->syn.fromDoor && toDoor) { p->syn.vis = 0; return 0; }
		vxT = toDoor ? DOOR_X : p->state == P_BOARDING || toWin ? p->tx : visX(p->tx);
		Dw = fabs(p->tx - p->syn.x0);
		t = Dw > 1 ? klamp(fabs(p->x - p->syn.x0) / Dw, 0, 1) : 1;
		from = p->syn.vx0; to = vxT;
		if (p->syn.fromDoor) from = vxT - 1.6 * Dw > DOOR_X ? vxT - 1.6 * Dw : DOOR_X;
		else if (toDoor) to = from - 1.6 * Dw > DOOR_X ? from - 1.6 * Dw : DOOR_X;
		f = Dw > 1 ? klamp(fabs(to - from) / Dw, 0.05, 1) : 1;
		if (p->syn.fromDoor) { u = klamp((t - (1 - f)) / f, 0, 1); a = klamp(u * 4, 0, 1); }
		else if (toDoor) { u = klamp(t / f, 0, 1); a = klamp((1 - u) * 4, 0, 1); }
		else u = t;
		vx = from + (to - from) * u;
	}
	out->dir = sgn(vx - p->syn.vx);
	p->syn.vx = vx; p->syn.vis = a > 0.3;
	if (a <= 0) return 0;
	out->x = vx; out->a = a; out->face = 0;
	return 1;
}

static long folj_p = -1;

/* ---------- text i hallarna: tankebubblor, repliker och namnbrickor (drawHallPeople i pixfolk.js) ---------- */
static int pratar(Person *p) { return p->sayText && DEF(p->sayUntil) && S.t < p->sayUntil; }
static const int TANKE_STEG[3] = { 0, -10, -20 };
static const int TANKE_UPP[9] = { 0, -11, -22, -33, -44, -55, -66, -77, -88 };
static const int BRICKA_STEG[2] = { 0, -10 };

/* tankebubblan: målet och den tilldelade hissen (n = hur många som tänker samma sak) */
int rita_brickor;   /* namnbrickor på alla (S.tags, tangenten T) */
static void tanke(Person *p, long x, long y, int n)
{
	/* KNAPPAR: personen vet bara vilken knapp hen tryckt – ingen hiss är "hens" */
	int buttons = buttonsMode() && !p->vip;
	Hiss *e = !buttons && p->assigned != SAKNAS ? &S.elevators[p->assigned] : 0;
	char txt[64], many[8];
	long tw, chip, mw, w, h = 9, bx, y0 = y - h, by;
	int sel = p->id == folj_p, k;
	txt[0] = 0;
	if (rita_brickor) { strncat(txt, p->name, 30); strcat(txt, " "); }
	if (buttons) strcat(txt, p->fixAt ? "?! " : p->dir > 0 ? "^ " : "v ");
	k = (int)strlen(txt); txt[k] = 3; txt[k + 1] = 0; strcat(txt, vaning_et(p->dest));
	many[0] = 0;
	if (n > 1) { many[0] = 'x'; strcpy(many + 1, taltext(n)); }
	tw = text_w(txt); chip = e ? text_w(e->name) + 4 : 0; mw = many[0] ? text_w(many) + 3 : 0;
	w = tw + 6 + (e ? chip + 2 : 0) + mw; bx = x - w / 2;
	by = sel ? plats_hitta(bx, y0, w, h, TANKE_UPP, 9) : plats_hitta(bx, y0, w, h, TANKE_STEG, 3);
	if (by == -9999) { if (!sel) return; by = y0; }
	R(x - 1, y + 2, 2, 2, INK); R(x + 1, y, 2, 2, INK); R(x + 1, y, 1, 1, 0xffffff);
	if (by < y0) { long yy; for (yy = by + h + 1; yy < y; yy += 3) R(x + 1, yy, 1, 1, INK); }
	pill(bx, by, w, h, sel ? 0xffe14d : 0xffffff);
	rtext(bx + 3, by + 1, txt, INK, VANSTER, -1);
	if (e)
	{
		long cx = bx + tw + 5;
		unsigned long c = hissdata[e->id].farg;
		R(cx, by + 1, chip, 7, c);
		rtext(cx + 2, by + 1, e->name, (((c >> 16) & 255) * 299 + ((c >> 8) & 255) * 587 + (c & 255) * 114) / 1000 > 150 ? INK : 0xffffff, VANSTER, -1);
	}
	if (many[0]) rtext(bx + w - mw, by + 1, many, 0x606878, VANSTER, -1);
}
static void prat(Person *p, long cx, long y)
{
	char s[300];
	replik(s, sizeof(s), p->name, p->sayText, p->sayV);
	bubbla(s, cx, y, 0xffffff, 0);
}
static void hallText(Person **lista, Syns *syns, int n)
{
	int i, j;
	static char grupp[MAXFOLK];
	/* den man följer först (dess tankebubbla ska alltid synas), sedan replikerna, korgarnas repliker, de andras tankar */
	for (i = 0; i < n; i++)
		if (lista[i]->id == folj_p && lista[i]->state == P_WAIT)
			tanke(lista[i], X(syns[i].x) + 3, Y(SURF(lista[i]->floor) + lista[i]->depth * 0.6) - 30, 1);
	for (i = 0; i < n; i++)
		if (pratar(lista[i]) && syns[i].a > 0.5)
			prat(lista[i], X(syns[i].x), Y(SURF(lista[i]->floor) + lista[i]->depth * 0.6) - 38 - (lista[i]->state == P_WAIT ? 12 : 0));
	for (j = 0; j < HISSAR; j++)
	{
		Hiss *e = &S.elevators[j];
		Korg G;
		for (i = 0; i < e->npass; i++) if (pratar(e->passengers[i])) break;
		if (i < e->npass && carGeom(e, &G)) prat(e->passengers[i], G.x + CW / 2, G.yt - 23);
	}
	/* tankebubblorna: de som väntar på samma hiss till samma våning delar en ("->6 L1 x3"); den längst till höger leder */
	memset(grupp, 0, n);
	for (i = 0; i < n; i++)
	{
		Person *p = lista[i];
		int lead = i, cnt = 0;
		if (grupp[i] || p->state != P_WAIT || p->id == folj_p) continue;
		for (j = i; j < n && (j == i || !rita_brickor); j++)   /* (med namnbrickorna har var och en sin bubbla) */
		{
			Person *q = lista[j];
			if (grupp[j] || q->state != P_WAIT || q->id == folj_p || q->floor != p->floor || q->dest != p->dest || q->assigned != p->assigned
				|| (buttonsMode() && (q->dir != p->dir || !q->fixAt != !p->fixAt))) continue;
			grupp[j] = 1; cnt++;
			if (syns[j].x > syns[lead].x) lead = j;
		}
		tanke(lista[lead], X(syns[lead].x) + 3, Y(SURF(lista[lead]->floor) + lista[lead]->depth * 0.6) - 30, cnt);
	}
	/* namnbrickor: alla med T, stamgästerna alltid (med en stjärna) */
	for (i = 0; i < n; i++)
	{
		Person *p = lista[i];
		char s[32];
		long w, cx, y;
		if ((p->cast < 0 && !rita_brickor) || p->state == P_WAIT || syns[i].a <= 0.5 || pratar(p)) continue;
		strcpy(s, p->cast >= 0 ? "* " : ""); strncat(s, p->name, 28);
		w = text_w(s) + 5; cx = X(syns[i].x);
		y = plats_hitta(cx - w / 2, Y(SURF(p->floor) + p->depth * 0.6) - 36, w, 9, BRICKA_STEG, 2);
		if (y != -9999) { pill(cx - w / 2, y, w, 9, p->cast >= 0 ? 0xffe14d : 0xffffff); rtext(cx - w / 2 + 3, y + 1, s, INK, VANSTER, -1); }
	}
}


/* ---------- spårlappen, telefonsamtalet och småpratet (pixfolk.js) ---------- */
/* var huvudet syns för den man följer och för dem i hallen (personHead i render.js), från rita_hallfolk */
static int spar_syns;
static long spar_hx, spar_hy;

static unsigned long gslump = 12345;
static double grand(double a, double b) { gslump = gslump * 1103515245UL + 12345UL; return a + ((gslump >> 8) & 0xFFFF) / 65536.0 * (b - a); }
static unsigned long ljus_pa(unsigned long c) { double l = 0.3 * ((c >> 16) & 255) + 0.59 * ((c >> 8) & 255) + 0.11 * (c & 255); return l > 140 ? 0x1a1a1a : 0xffffff; }
/* lappen med namn, läge i färg och vad personen gör (trackNote); side = vid korridoren med en pil åt vänster */
static void spar_lapp(Person *p, long x, long yb, int side)
{
	char namn[64], lb[64], det[200], *s;
	const char *et;
	unsigned long col = person_lage(p, &et);
	long w1, w2, w3, w, h = 18, bx, by;
	snprintf(namn, sizeof(namn), "%s%s", p->name, p->state == P_INSTAIRS ? oversatt(" (i trapphuset)") : "");
	s = (char *)oversatt_bild(person_lagestext(p, lb));
	person_detalj(p, det, sizeof(det));
	w1 = text_w(namn); w2 = text_w(s) + 5; w3 = text_w(det);
	w = (w1 + w2 + 4 > w3 ? w1 + w2 + 4 : w3) + 8;
	bx = side ? x + 4 : x - w / 2;
	if (!side && bx > rita_synlig - w - 2) bx = rita_synlig - w - 2;
	if (!side && bx < 2) bx = 2;
	by = yb - h;
	pill(bx, by, w, h, PAL_note); plats_boka(bx, by, w, h);
	if (side) { R(bx - 3, by + 7, 4, 1, INK); R(bx - 2, by + 6, 1, 3, INK); R(bx - 1, by + 5, 1, 5, INK); R(bx, by + 6, 1, 3, PAL_note); }
	else { R(x - 2, by + h, 5, 1, INK); R(x - 1, by + h + 1, 3, 1, INK); R(x, by + h + 2, 1, 1, INK); R(x - 1, by + h - 1, 3, 1, PAL_note); R(x, by + h, 1, 1, PAL_note); }
	rtext(bx + 4, by + 1, namn, INK, VANSTER, -1);
	R(bx + 7 + w1, by + 2, w2, 7, col); rtext(bx + 10 + w1, by + 1, s, ljus_pa(col), VANSTER, -1);
	rtext(bx + 4, by + 9, det, PAL_noteText, VANSTER, -1);
}
/* den man följer: hissen hen väntar på får en ram, och över hen en gungande pil och lappen (drawSelectionPx) */
static void rita_spar(void)
{
	Person *p = folj_p >= 0 ? personById(folj_p) : 0;
	Korg G;
	if (!p || p->dead) return;
	if (p->state == P_WAIT && p->assigned != SAKNAS)
	{
		Hiss *e = &S.elevators[p->assigned];
		char s[48];
		if (carGeom(e, &G))
		{
			ants(G.x - 2, G.yt - 2, CW + 4, G.yb - G.yt + 4, 0xffe14d);
			snprintf(s, sizeof(s), "\003%s", p->name);
			etikett(s, G.x + CW / 2, G.yt - 12, 0xffe14d, INK, MITTEN);
		}
	}
	if (spar_syns)
	{
		long bob = jr(sin(anim * 6) * 1.5), hx = spar_hx, hy = spar_hy - (p->state == P_WAIT ? 9 : 0) - 2 + bob;
		R(hx - 3, hy - 7, 7, 1, INK); R(hx - 3, hy - 6, 7, 1, 0xffe14d); R(hx - 2, hy - 5, 5, 1, 0xffe14d); R(hx - 1, hy - 4, 3, 1, 0xffe14d); R(hx, hy - 3, 1, 1, 0xffe14d);
		R(hx - 4, hy - 7, 1, 2, INK); R(hx + 4, hy - 7, 1, 2, INK);
		spar_lapp(p, hx, hy - 9, 0);
	}
	else if ((p->state == P_RIDE || p->state == P_BOARDING) && p->car && carGeom(p->car, &G)) spar_lapp(p, G.x + CW / 2, G.yt - 4, 0);
	else if (p->state == P_OFFICE || p->state == P_INSTAIRS) spar_lapp(p, X(K_DOOR_X) + 14, Y(FLOOR_Y(p->floor)) - 14, 1);
}
long rita_hover_person = -1, rita_sparad = -1;
int rita_hover_dorr = -1;
/* musen över bilden (drawHoverPx): korridoren säger hur många som är inne, personen vem hen är och vart hen ska */
static void rita_hover(void)
{
	char s[120], u[120];
	int i;
	if (rita_hover_dorr >= 0 && rita_hover_dorr < V_FLOORS && rita_hover_person < 0)
	{
		int f = rita_hover_dorr, n = 0;
		Text t;
		for (i = 0; i < S.npeople; i++)
		{
			Person *q = S.people[i];
			if (!q->dead && q->floor == f && ((q->state == P_OFFICE && !(q->spot && q->spot->win)) || q->state == P_INSTAIRS)) n++;
		}
		t = n ? Tx("{0}: {1} inne \320 klicka f\232r att sp\214ra", vaningsdata[f].kort, taltext(n)) : Tx("{0}: ingen inne", vaningsdata[f].kort);
		plain(T_str(&t), u, sizeof(u));
		etikett(u, X(LAND_X0) + 3, Y(FLOOR_Y(f) - 80) - 4, 0xffffff, INK, VANSTER);
	}
	if (rita_hover_person >= 0 && rita_hover_person != folj_p)
	{
		Person *p = personById(rita_hover_person);
		if (!p || p->dead) return;
		for (i = 0; i < n_huvud; i++)
			if (huvud[i].id == p->id)
			{
				char a[24];
				if (p->state == P_OFFICE) snprintf(s, sizeof(s), "%s \341 %s", p->name, vaningsdata[p->floor].kort);
				else { strcpy(a, vaning_et(p->floor)); snprintf(s, sizeof(s), "%s \341 %s->%s", p->name, a, vaning_et(p->dest)); }
				plain(s, u, sizeof(u));
				etikett(u, huvud[i].x, huvud[i].y - (p->state == P_WAIT ? 20 : 10), 0xffffff, INK, MITTEN);
				break;
			}
	}
}
/* teknikern ringer hissjouren: luren, ringvågorna och samtalet i två bubblor (drawCallPx) */
static void rita_samtal(void)
{
	Person *p;
	long ax, ay;
	int n, k, i;
	char s[200];
	if (!S.techCall.finns || S.t >= S.techCall.until) return;
	p = personById(S.techCall.by);
	if (!p || p->dead) return;
	if (callSyns) { ax = callX; ay = callY; }   /* (luren vid örat: ringvågorna går därifrån) */
	else
	{
		/* teknikern syns inte (i ett rum eller i trappan): en telefon vid korridoren på hens våning */
		for (i = 0; i < n_huvud && huvud[i].id != p->id; i++) ;
		if (i < n_huvud) { ax = huvud[i].x + 3; ay = huvud[i].y + 3; }
		else { ax = X(K_DOOR_X) + 12; ay = Y(FLOOR_Y(p->floor)) - 30; }
		R(ax - 3, ay - 1, 6, 9, INK); R(ax - 2, ay, 4, 7, 0x3a3f4a); R(ax - 2, ay + 1, 4, 2, 0x7cf06b); R(ax + 1, ay - 4, 1, 3, INK);
	}
	n = (int)floor(anim * 5) % 4;
	for (k = 1; k <= n; k++)
	{
		long x = ax + 2 + k * 2;
		R(x, ay - k + 2, 1, 2 * k - 1, 0xffe14d); R(x - 1, ay - k + 1, 1, 1, 0xffe14d); R(x - 1, ay + k + 1, 1, 1, 0xffe14d);
	}
	if (S.t - S.techCall.t0 >= 3.5) { Text t = Tx("Hissjouren: \042Uppfattat \320 vi skickar en kollega direkt!\042"); snprintf(s, sizeof(s), "%s", T_str(&t)); }
	else if (S.techCall.trapped >= 0) { Text t = Tx("{0}: \042Jouren? Folk sitter fast i {1} \320 skicka en till!\042", p->name, S.elevators[S.techCall.trapped].name); snprintf(s, sizeof(s), "%s", T_str(&t)); }
	else { Text t = Tx("{0}: \042Jouren? {1} hissar trasiga i k\232 \320 skicka en till!\042", p->name, taltext(S.techCall.n)); snprintf(s, sizeof(s), "%s", T_str(&t)); }
	bubbla(s, ax, ay - 18, S.t - S.techCall.t0 >= 3.5 ? 0xfff6a8 : 0xffffff, 1);
}
/* småpratet från rummen (drawGagsPx): en replik i taget per våning, ur våningens, rollens eller personalens repliker */
#define GAG_MAX 24
static struct { long id; int floor; const char *text; double life; } gag[GAG_MAX];
static int ngag;
static double gagT = 2;
static const char *const *arbetsrader(Person *p, int *finns)
{
	*finns = 1;
	if (p->dutyKind > 0 && p->dutyKind < 5) return gag_uppdrag[p->dutyKind][0] ? gag_uppdrag[p->dutyKind] : gag_roll[ROLL_VAKTMASTARE];
	if (p->role == ROLL_FONSTERPUTSARE && S.gondola.finns && S.gondola.ph == GO_STUCK) return gag_fast;
	if (p->crewId >= 0) return personal_rader[p->crewId][p->onBreak || (p->spot && p->spot->brk) ? 1 : 0];
	if (p->role > 0 && p->role < ROLL_ANTAL && gag_roll_har[p->role]) return gag_roll[p->role];
	*finns = 0;
	return 0;
}
static int antal(const char *const *l) { int n = 0; while (l && n < GAG_RADER && l[n]) n++; return n; }
static void rita_smaprat(double dt)
{
	int i, k;
	if (dt > 0)
	{
		gagT -= dt;
		if (gagT <= 0)
		{
			static Person *cand[MAXFOLK];
			int nc = 0;
			gagT = grand(1.8, 4);
			for (i = 0; i < S.npeople && nc < MAXFOLK; i++)
			{
				Person *p = S.people[i];
				int fy, finns, upptagen = 0;
				const char *const *w;
				if (p->dead || p->state != P_OFFICE || p->sleeping || !p->spot || p->spot->k == PLATS_DOOR || p->spot->post == POST_CHIEF || p->touring) continue;
				w = arbetsrader(p, &finns);
				if (finns && !antal(w)) continue;
				fy = (int)Y(FLOOR_Y(p->floor));
				if (fy < -20 || fy > yta->h + 20) continue;
				for (k = 0; k < ngag; k++) if (gag[k].floor == p->floor) upptagen = 1;
				if (!upptagen) cand[nc++] = p;
			}
			if (nc && ngag < GAG_MAX)
			{
				Person *p = cand[(int)grand(0, nc - 0.001)];
				int finns, th = vaningsdata[p->floor].tema;
				const char *const *w = arbetsrader(p, &finns), *const *own = antal(gag_tema[th]) ? gag_tema[th] : 0, *const *l;
				l = finns ? w : own && grand(0, 1) < 0.75 ? own : gag_vanlig;
				if (antal(l)) { gag[ngag].id = p->id; gag[ngag].floor = p->floor; gag[ngag].text = l[(int)grand(0, antal(l) - 0.001)]; gag[ngag].life = 3.2; ngag++; }
			}
		}
	}
	for (i = 0, k = 0; i < ngag; i++)
	{
		Person *p = personById(gag[i].id);
		const char *s;
		long w, x, y0, y;
		static const int STEG[2] = { 0, 10 };
		gag[i].life -= dt;
		if (!p || p->dead || p->state != P_OFFICE) gag[i].life = 0;
		if (gag[i].life <= 0) continue;
		gag[k++] = gag[i];
		s = oversatt(gag[i].text);
		rita_alfa = gag[i].life * 2 < 1 ? gag[i].life * 2 : 1;   /* (tonar ut) */
		if (p->spot && p->spot->win)
		{
			/* den som syns där hen är (i hallen, personalrummet, receptionen, gondolen): bubblan över huvudet
			 * (småprat – hoppas över hellre än att täcka skyltar) */
			int j;
			for (j = 0; j < n_huvud && huvud[j].id != p->id; j++) ;
			if (j < n_huvud) bubbla(s, huvud[j].x, huvud[j].y - 3, 0xffffff, 1);
			rita_alfa = 1;
			continue;
		}
		/* repliken hörs från rummen: bubblan till höger om trappskylten med en pil mot korridoren */
		w = text_w(s) + 7;
		x = X(K_DOOR_X) + 56 < X(K_INNER_X1) - w - 1 ? X(K_DOOR_X) + 56 : X(K_INNER_X1) - w - 1;
		y0 = Y(FLOOR_Y(p->floor + 1) + 4) + 24;
		y = plats_hitta(x, y0, w, 10, STEG, 2);
		if (y == -9999) { if (gag[k - 1].life > 0.3) gag[k - 1].life = 0.3; rita_alfa = 1; continue; }
		pill(x, y, w, 10, 0xffffff); rtext(x + 4, y + 2, s, INK, VANSTER, -1);
		R(x - 2, y + 4, 2, 1, INK); R(x - 3, y + 5, 1, 1, INK);
		rita_alfa = 1;
	}
	ngag = k;
}

/* ljudeffekterna (drawFxPx i pixfolk.js): samma effekt på samma våning visas en gång, med "xn" när flera hissar säger
 * samma sak – annars staplas de och täcker displayerna */
static void rita_fx(double dt)
{
	int i, j, k, gjord[FX_MAX];
	char s[160];
	for (i = 0; i < fx_n; i++)
	{
		Fx *f = &fx_lista[i];
		f->life -= dt; f->y -= 30 * dt;
		if (f->band == -99999) f->band = (int)jsround(f->y / K_FLOOR_H);
		gjord[i] = 0;
	}
	for (i = 0; i < fx_n; i++)
	{
		const char *ti;
		double xs = 0, lv = -1;
		int n = 0, olika = 0, bast = i;
		double xr[FX_MAX];
		if (gjord[i]) continue;
		ti = T_str(&fx_lista[i].t);
		strncpy(s, ti, sizeof(s) - 8); s[sizeof(s) - 8] = 0;
		for (j = i; j < fx_n; j++)
		{
			if (gjord[j] || fx_lista[j].band != fx_lista[i].band || strcmp(T_str(&fx_lista[j].t), s)) continue;
			gjord[j] = 1;
			xs += fx_lista[j].x;
			if (fx_lista[j].life > lv) { lv = fx_lista[j].life; bast = j; }
			for (k = 0; k < olika && xr[k] != jsround(fx_lista[j].x); k++) ;
			if (k == olika) xr[olika++] = (double)jsround(fx_lista[j].x);
			n++;
		}
		if (fx_lista[bast].life <= 0) continue;
		if (olika > 1) { char m[8]; sprintf(m, " x%d", olika); strcat(s, m); }
		rita_alfa = fx_lista[bast].life < 1 ? fx_lista[bast].life : 1;   /* (tonar ut) */
		rtext_skala(X(xs / n), Y(fx_lista[bast].y) - 6, s, fx_lista[bast].color, MITTEN, INK, fx_lista[bast].size > 24 ? 3 : 2);
		rita_alfa = 1;
	}
	for (i = 0, k = 0; i < fx_n; i++) if (fx_lista[i].life > 0) fx_lista[k++] = fx_lista[i];
	fx_n = k;
}

/* chefens pratbubbla vid kontrollbordet (drawChiefPx i pixhall.js) */
static void chefBubbla(void)
{
	char s[400];
	const char *cn = chef_namn(hour());
	long ax = chefX, ay = chefY;
	Person *cp = 0;
	int i;
	if (!S.chiefOn || !chef_say.until || chef_say.who[0] || S.t - chef_say.t0 > 3.5) return;
	for (i = 0; i < S.npeople && !cp; i++)
		if (S.people[i]->role == ROLL_DRIFTCHEF && !S.people[i]->dead && !strncmp(S.people[i]->name, cn, strlen(cn))) cp = S.people[i];
	/* chefen är inte vid bordet (fikar, är på väg): det sägs i walkie-talkien där hen är */
	if (cp && !(chefX >= 0 && cp->state == P_OFFICE && cp->spot && cp->spot->win && cp->spot->win != SYNS_HALL && cp->spot->post == POST_CHIEF))
		for (i = 0; i < n_huvud; i++) if (huvud[i].id == cp->id) { ax = huvud[i].x; ay = huvud[i].y + 11; break; }
	if (ax < 0) return;
	snprintf(s, sizeof(s), "%s: \"%s\"", cn, T_str(&chef_say.text));
	bubbla(s, ax, ay - 14, chef_say.dec ? 0xfff6a8 : 0xffffff, 1);
}

static void rita_hallfolk(void)
{
	static Person *lista[MAXFOLK];
	static Syns syns[MAXFOLK];
	int n = 0, i, j;
	spar_syns = 0;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		Syns s;
		if (p->dead || !landPos(p, &s)) continue;
		/* insättningssortering på djup och id (stabil, som sort i JS) */
		for (j = n; j > 0 && (lista[j - 1]->depth > p->depth || (lista[j - 1]->depth == p->depth && lista[j - 1]->id > p->id)); j--)
		{ lista[j] = lista[j - 1]; syns[j] = syns[j - 1]; }
		lista[j] = p; syns[j] = s; n++;
	}
	for (i = 0; i < n; i++)
	{
		Person *p = lista[i];
		Syns *lp = &syns[i];
		int walking = p->state != P_WAIT && p->state != P_OFFICE;
		int dir = walking && lp->dir ? lp->dir : (lp->face ? lp->face : p->face ? p->face : 1);
		int frame = walking ? (int)floor(fmod(p->walkPhase, M_PI * 2) / (M_PI / 2)) % 4 : 0;
		long fx = X(lp->x), fy = Y(SURF(p->floor) + p->depth * 0.6);
		int inLook = (p->cargo.kind == LAST_PORTFOLJ && p->look.acc == 1) || (p->cargo.kind == LAST_RYGGSACK && p->look.acc == 5);
		const char *hn = p->dog ? 0 : hund(p);
		const Lastfigur *L = hn ? hundfigur(hn, walking ? (frame % 2 ? "2" : "") : "S") : p->cargo.kind && !inLook ? lastfigur(lastNamn(p)) : 0;
		Figur f;
		if (fy < -40 || fy - 40 > yta->h) continue;
		if (p->dog)   /* den lösa hunden (dog.js) ritas som en pudel, och skäller ibland */
		{
			const Lastfigur *D = lastfigur(walking ? (frame % 2 ? "pudel2" : "pudel") : "pudelS");
			if (D)
			{
				long w = D->w + 2;
				rita_last(D, dir < 0 ? fx + w / 2 + D->dx : fx - w / 2 - D->dx, fy + D->lift, dir, lp->a);
				if (sin(anim * 1.7 + p->id) > 0.9) rtext(fx, fy - D->h - 9, "VOV!", 0xffffff, MITTEN, INK);
			}
			continue;
		}
		if (L && p->cargo.kind == LAST_RESVASKA) rita_last(L, fx, fy, dir, lp->a);
		if (p->state == P_OFFICE && p->spot && p->spot->win == SYNS_HALL && p->spot->k == PLATS_CHAIR)
		{
			/* på bänken på perrongen: framifrån, överkroppen ovanför sitsen och benen hängande framför den (seated) */
			long bot = Y(SURF(p->floor)), seatY = bot - 8, top = seatY - (PERSON_H - 9), bx = X(362), bw = X(398) - bx, lx;
			unsigned long pants = p->look.pants ? p->look.pants : 0x3a3f48;
			maskNu = masked(p); byggP(&f, p, 1, 0, p->mood, blinkOf(p), hotOf(p));
			klipp((int)(fx - PERSON_W), (int)(top - 2), PERSON_W * 2, (int)(seatY + 1 - (top - 2)));
			rita_figur(fx - PERSON_W / 2, top, &f, 1, lp->a, 1);
			klipp_av();
			R(bx, bot - 8, bw, 2, 0xb08a5a); R(bx, bot - 6, bw, 1, 0x6b4a2b);
			for (lx = fx - 3; lx <= fx + 1; lx += 4) { R(lx, seatY + 2, 2, 5, pants); R(lx, bot - 4, 2, 1, INK); }
			if (p->id == folj_p) { spar_syns = 1; spar_hx = fx; spar_hy = top; }
			if (n_huvud < MAXHUVUD) { huvud[n_huvud].id = p->id; huvud[n_huvud].x = fx; huvud[n_huvud].y = top; n_huvud++; }
			continue;
		}
		maskNu = masked(p); byggP(&f, p, 0, frame, p->mood, blinkOf(p), hotOf(p));
		rita_figur(fx - PERSON_W / 2, fy - PERSON_H + 1, &f, dir, lp->a, 1);
		mobilen(p, fx - PERSON_W / 2, fy - PERSON_H + 1, dir);
		if (L && p->cargo.kind != LAST_RESVASKA) rita_last(L, fx, fy, dir, lp->a);
		if (hn && L)
		{
			/* pudelns koppel från handen till halsbandet, och ett "VOV!" då och då (poodleExtras) */
			long w = L->w + 2, h = L->h + 2, x0 = fx + (dir < 0 ? -L->dx - w : L->dx);
			line(fx + dir * 2, fy - 9, x0 + (dir > 0 ? 6 : w - 7), fy - h + 5, 0xff4fa3);
			if (sin(anim * 0.8 + p->id * 2.3) > 0.97) skall(x0 + w / 2, fy - h - 1);
		}
		if (p->ff && lp->face && S.fire.finns && p->floor == S.fire.floor && p->state == P_OFFICE)
		{
			/* brandmannen: slangen längs golvet och vattenstrålen mot lågorna vid korridoren (hoseSpray) */
			long nx = fx - 6, ny = fy - 15, tx = X(K_DOOR_X + 4 + (p->id % 3) * 14), len = nx - tx;
			R(fx + 2, fy - 1, 26, 1, 0xc81e3a);
			R(nx - 2, ny, 3, 2, 0x9aa3ad);
			if (len >= 6 && !(!DEF(S.fire.outAt) && p->id % 3))
				for (j = 0; j < 12; j++)
				{
					double k = fmod(anim * 1.6 + j / 12.0 + p->id * 0.37, 1);
					R(jr(nx - 2 - k * len), jr(ny - sin(k * M_PI) * 9 + k * 8), k < 0.8 ? 2 : 1, 1, k < 0.85 ? 0x9fd3ff : 0xffffff);
				}
		}
		if (p->guide)   /* (guiden på Stadsturen håller upp flaggan som gruppen följer) */
		{
			long px = fx + (dir > 0 ? 6 : -7), fw = dir > 0 ? 1 : -6;
			int wv = sin(anim * 6 + p->id) > 0 ? 1 : 0;
			R(px, fy - 33, 1, 23, 0xc8a46e); box(px + fw, fy - 34 + wv, 7, 5, 0xff8c42);
		}
		if (p->id == folj_p) { spar_syns = 1; spar_hx = fx; spar_hy = fy - PERSON_H; }   /* (spårlappen ritas sedan, rita_spar) */
		if (n_huvud < MAXHUVUD) { huvud[n_huvud].id = p->id; huvud[n_huvud].x = fx; huvud[n_huvud].y = fy - PERSON_H; n_huvud++; }
		if (p->mood == 2)
			for (j = 0; j < 2; j++)
			{
				double k = fmod(anim * 1.4 + j * 0.5 + p->id * 0.13, 1);
				RA(fx + (j ? 4 : -5), fy - 25 - jr(k * 7), k < 0.5 ? 2 : 1, k < 0.5 ? 2 : 1, 0xffffff, 1 - k);
			}
	}
	hallText(lista, syns, n);
}

/* ---------- allt som rör sig ---------- */
/* flyttdagen: det som står packat utanför lägenheten och det som väntar vid flyttbilen på lastkajen (drawMovePilesPx) */
int moveOn(void);
int moveFloor(void);
const char *flytt_lass(int st, int nr);
static void flytthog(int f, int st)
{
	long fy = Y(SURF(f)), top = Y(FLOOR_Y(f + 1) + 4), x = X(K_DOOR_X) + 20;
	int i, n = 0, w, h;
	const char *fig;
	if (fy < 0 || top > yta->h) return;
	while (flytt_lass(st, n)) n++;
	for (i = 0; i < n && i < 4; i++)
	{
		fig = flytt_lass(st, i);
		if (!lastfigur_storlek(fig, &w, &h)) continue;
		rita_lastfigur(fig, x, fy - h + 1, 1);
		x += w + 2;
	}
	if (n > 4) { char s[16]; sprintf(s, "+%d", n - 4); rtext(x + 2, fy - 8, s, 0xffffff, VANSTER, INK); }
}
static void rita_flyttlass(void)
{
	if (!moveOn()) return;
	flytthog(V_DOCK, 3);          /* (ST_DOCK) */
	flytthog(moveFloor(), 0);     /* (ST_HOME) */
}

void rita_liv(Rityta *y, double a, double dt, int follow, long folj_person)
{
	int k;
	double h = hour();
	yta = y;
	anim = a;
	folj_p = folj_person;
	klipp_av();
	plats_tom();
	rita_inc_tid(a);
	callSyns = 0; n_huvud = 0;
	/* i samma ordning som renderPixel i pixel.js */
	rita_himmel(h, anim, dt);
	rita_gatan_och_rampen(h, anim, dt);
	rita_hallar(h, anim);
	rita_rulltrappa(anim);
	rita_dackskyltar();
	rita_terrassen(h);
	for (k = 0; k < HISSAR; k++) rita_linor(&S.elevators[k]);
	rita_displayer();
	boka_korgskyltar();
	for (k = 0; k < HISSAR; k++) rita_korg(&S.elevators[k], follow);
	rita_flyttlass();
	rita_gatan(h, anim, dt);
	rita_inc_boka_skyltar();
	rita_hallfolk();
	rita_inc_sent(h, dt);
	rita_taket_och_skenan(h, anim, dt);
	rita_samtal();
	chefBubbla();
	rita_spar();
	rita_hover();
	rita_smaprat(dt);
	rita_fx(dt);
	rita_inc_banderoller();
}

/* ---------- klick och kameran ---------- */
/* vad som ligger under en punkt i bilden (hitPerson, hitCar, hitDoor och hitFloor i input.js, i den ordningen):
 * 2 = en person (inte de som åker), 1 = en hisskorg, 4 = en våningskorridor (dörren), 3 = en våning, 0 = inget */
int rita_traff(double wx, double wy, int *hiss, long *person, int *vaning)
{
	int k, i, f;
	double bast = 1e9;
	*person = -1;
	for (i = 0; i < S.npeople; i++)
	{
		Person *p = S.people[i];
		double d, s = SURF(p->floor) + p->depth * 0.6;
		if (p->dead || !p->syn.har || !p->syn.vis || p->state == P_RIDE) continue;
		if (wy < s - 52 || wy > s + 2) continue;
		d = fabs(wx - p->syn.vx);
		if (d < 14 && d < bast) { bast = d; *person = p->id; }
	}
	if (*person >= 0) return 2;
	for (k = 0; k < HISSAR; k++)
	{
		Hiss *e = &S.elevators[k];
		double x0 = hissdata[k].shaftX + 4, yb = FLOOR_Y(e->pos) - 4, yt = FLOOR_Y(e->pos + (e->deck2 ? 1 : 0)) - 4 - CAR_H;
		if (wx >= x0 && wx < x0 + CAR_W_ && wy >= yt && wy < yb) { *hiss = k; return 1; }
	}
	if (fabs(wx - DOOR_X) <= 26 && wy <= FLOOR_Y(0))
	{
		f = (int)floor(V_LOBBY + (K_GROUND_Y - wy) / FLOOR_H);
		if (f >= 0 && f <= V_TOP && wy > FLOOR_Y(f) - 4 - 62) { *vaning = f; return 4; }
	}
	for (f = 0; f < V_FLOORS; f++)
		if (wy >= FLOOR_Y(f + 1) && wy < FLOOR_Y(f) && wx < SHAFT_X0) { *vaning = f; return 3; }
	return 0;
}

int folj_y(int hiss, long person, int vaning, double *y)
{
	int i;
	if (hiss >= 0) { *y = FLOOR_Y(S.elevators[hiss].pos) - 4 - CAR_H / 2; return 1; }
	if (person >= 0)
	{
		for (i = 0; i < S.npeople; i++)
		{
			Person *p = S.people[i];
			if (p->id != person) continue;
			if (p->dead) return 0;
			if (p->state == P_RIDE && p->car) *y = FLOOR_Y(p->car->pos + (p->car->deck2 ? p->deck : 0)) - 4 - CAR_H / 2;
			else *y = SURF(p->floor) - 40;
			return 1;
		}
		return 0;
	}
	if (vaning >= 0) { *y = FLOOR_Y(vaning) - FLOOR_H / 2; return 1; }
	return 0;
}
