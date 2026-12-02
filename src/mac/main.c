/*
 * Tornet för Mac OS 9 - steg 3: huset lever.
 *
 * Kärnan (src/karna) kör simuleringen med fast tidssteg (1/30 s) i den takt klockan går, som advance() i JS:
 * verklig tid samlas på hög och simuleringen tar alltid hela steg. Bilden byggs i två offscreen-GWorlds med
 * 16 bitars färg: bakgrunden är stillbilden av huset (rita_huset, ritas om när ljuset ändras under dygnet),
 * och bildrutan är bakgrunden plus det som rör sig (rita_liv). Bara raderna som syns kopieras och ritas.
 *
 * Tangenter som i JS-versionen: mellanslag = paus, 1 / - = långsammare, 2 / + = fortare (1/4, 1/2, 1 och 2 gånger),
 * Esc = sluta följa, pilarna, Page Up/Down, Home och End rullar. Ett klick följer en hiss, en person eller
 * en våning.
 *
 * Loggen skrivs till "Tornet log" i Preferences, en rad i taget, så att mac9 kan hämta den.
 * Text som visas på Macen är Mac Roman: å = \x8C, ä = \x8A, ö = \x9A, Ö = \x85, tankstreck = \xD0.
 */
#include <Quickdraw.h>
#include <QDOffscreen.h>
#include <Windows.h>
#include <Controls.h>
#include <ControlDefinitions.h>
#include <Menus.h>
#include <Devices.h>
#include <Fonts.h>
#include <Events.h>
#include <TextEdit.h>
#include <Dialogs.h>
#include <AppleEvents.h>
#include <Files.h>
#include <Folders.h>
#include <Gestalt.h>
#include <ToolUtils.h>
#include <Timer.h>
#include <Sound.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>

#include "rita.h"
#include "karna/karna.h"
#include "panel.h"
#include "kopiera.h"
#include "tornet_version.h"   /* (build/: skrivs av cmake/version.cmake) */
#include "../kort.h"
#include "../regi.h"
#include "../ljud.h"
#include "ljud_mac.h"
#include "tal_mac.h"
#include "start_mac.h"

enum { kAppleMenu = 128, kArkivMenu = 129, kVisaMenu = 130 };
enum { kOm = 1 };
enum { kAvsluta = 1 };
enum { kLiten = 1, kStor = 2 };

enum { kLista = 15 };      /* rullningslistens bredd */

static WindowPtr win;
static ControlHandle lista;
static GWorldPtr bakgrund, ram;
static int klar;
static short skala = 2;
static short rulla;        /* översta synliga raden i bilden */

/* simuleringen */
static const double FARTER[4] = { 0.25, 0.5, 1, 2 };
static int fart = 2, paus;
/* spola fram natten (toggleSkip i input.js): 12x från kl 21 till morgonen; stannar när något händer */
#define SPOLA_FART 12.0
#define SPOLA_FRAN 21.0
#define SPOLA_TILL 29.9
static int spola;
static long spola_inc;
static int kan_spola(void) { return hour() >= SPOLA_FRAN && hour() < SPOLA_TILL - 0.15; }
static double fartx(void) { return spola ? SPOLA_FART : FARTER[fart]; }
static int bio;            /* biografläget (H): bara bilden och textskylten */
static short bild_x0 = PANEL_B;   /* bildens vänsterkant i fönstret */
static int forra_nollstall;   /* (efter en ruta: räkna inte tiden den stod öppen) */
static Val val;           /* spelarens val, sparade mellan gångerna (start_mac.c) */
static long spar_person = -1;   /* personen panelen spårar (S.sel); kameran följer hen bara om folj_person också är hen */
static int brandval = -1;      /* Framkallas brandvåning (-1 = slumpad) */
static double kaos_armad;      /* när kaosknappens lock fälldes upp (sekunder, 0 = stängt) */
static int senast_typ;     /* det kameran senast följde (F kopplar på igen): 1 hiss, 2 person, 3 våning */
static long senast_id;
static double acc, anim, ram_dt;   /* ram_dt: simuleringstid sedan förra bildrutan */
static int ljus = -1;      /* nattsteget som bakgrunden ritades för */
static int folj_hiss = -1, folj_vaning = -1;
static long folj_person = -1;
static int minut = -1;
static int ljud_paslaget, musik_paslagen;
static int erbjud = 1;           /* Berit erbjuder en rundvisning när spelet startar (offerVisning) */
static double erbjudT0 = -1, foljdVisning = -1;   /* (av från början, som i JS) */
static int regi_aktiv = 1;   /* regissören har kameran (VIEW.auto) */
static double regi_fri;      /* verkliga sekunder sedan spelaren tog kameran */

/* bildfrekvensen (loggas en gång i minuten) */
static long bilder, steg;
static double matt0, ritsek, simsek, panelsek, ljudsek;

/* ------------------------------------------------------------------ */
/* logg: Preferences:Tornet log                                        */
/* ------------------------------------------------------------------ */

static void logga(const char *fmt, ...)
{
	char rad[200];
	FSSpec spec;
	short vref, ref;
	long dir, n, eof;
	va_list ap;
	unsigned long sek;
	DateTimeRec dt;
	int len;
	OSErr err;

	GetDateTime(&sek);
	SecondsToDate(sek, &dt);
	len = snprintf(rad, sizeof(rad), "%02d:%02d:%02d ", dt.hour, dt.minute, dt.second);
	va_start(ap, fmt);
	vsnprintf(rad + len, sizeof(rad) - len - 1, fmt, ap);
	va_end(ap);
	len = strlen(rad);
	rad[len++] = '\r';

	if (FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder, &vref, &dir) != noErr) return;
	err = FSMakeFSSpec(vref, dir, "\pTornet log", &spec);
	if (err == fnfErr) FSpCreate(&spec, 'ttxt', 'TEXT', smSystemScript);
	else if (err != noErr) return;
	if (FSpOpenDF(&spec, fsRdWrPerm, &ref) != noErr) return;
	if (GetEOF(ref, &eof) == noErr) SetFPos(ref, fsFromStart, eof);
	n = len;
	FSWrite(ref, &n, rad);
	FSClose(ref);
	FlushVol(NULL, vref);
}

static double sekunder(void)
{
	UnsignedWide us;
	Microseconds(&us);
	return (us.hi * 4294967296.0 + us.lo) / 1e6;
}

/* ------------------------------------------------------------------ */
/* bilden                                                              */
/* ------------------------------------------------------------------ */

static void yta_av(GWorldPtr g, Rityta *y, int cy, int h)
{
	PixMapHandle pm = GetGWorldPixMap(g);
	y->radbyte = (**pm).rowBytes & 0x3FFF;
	y->pix = (unsigned short *)(GetPixBaseAddr(pm) + (long)cy * y->radbyte);
	y->cy = cy; y->h = h;
}

/* nattsteget (som nightStep i JS): bakgrunden ritas om när det ändras */
static int nattsteg(double h)
{
	double n;
	h = fmod(fmod(h, 24) + 24, 24);
	n = h < 6.6 ? 1 : h < 7.6 ? 7.6 - h : h > 19 ? ((h - 19) / 0.8 < 1 ? (h - 19) / 0.8 : 1) : 0;
	return (int)floor(n * 32 + 0.5);
}

static void rita_bakgrunden(void)
{
	PixMapHandle pm = GetGWorldPixMap(bakgrund);
	Rityta yta;
	double t0 = sekunder();
	LockPixels(pm);
	yta_av(bakgrund, &yta, 0, BILD_H);
	rita_huset(&yta, (float)hour());
	UnlockPixels(pm);
	ljus = nattsteg(hour());
	logga("bakgrunden ritad kl %.2f (nattsteg %d) p\214 %.0f ms", hour(), ljus, (sekunder() - t0) * 1000);
}

/* bildytan i fönstret: allt utom rullningslisten */
static Rect bildytan(void)
{
	Rect r = win->portRect;
	if (!bio) r.left += PANEL_B;
	r.right -= kLista - 1;
	return r;
}

static short synliga_rader(void)
{
	Rect r = bildytan();
	return (short)((r.bottom - r.top + skala - 1) / skala);
}

static void satt_lista(void)
{
	short max = BILD_H - synliga_rader();
	if (max < 0) max = 0;
	if (rulla > max) rulla = max;
	if (rulla < 0) rulla = 0;
	SetControlMaximum(lista, max);
	SetControlValue(lista, rulla);
}

static void placera_lista(void)
{
	Rect r = win->portRect;
	MoveControl(lista, r.right - kLista + 1, -1);
	SizeControl(lista, kLista, r.bottom - r.top - kLista + 3);
	satt_lista();
}

/* textskylten längst ner i bilden (#lower i panels.js): vad regissören visar och det driftchefen just sa */
static const RGBColor svart_c = { 0, 0, 0 };
static Rect bildytan(void);
static void textskylt(const Rect *bild)
{
	char rad1[300], rad2[400];
	const char *show, *nyckel = sprak_en ? "H / Esc = back" : "H / Esc = tillbaka";
	short w1, w2, w3 = 0, w, hrad, x, y, n = 1, i;
	Rect r;
	RGBColor bg = { 0x1000, 0x1400, 0x1800 }, vit = { 0xFFFF, 0xFFFF, 0xFFFF }, rod = { 0xFFFF, 0x5D5D, 0x5252 }, gul = { 0xFFFF, 0xD2D2, 0x3F3F };
	if (regi_aktiv)
	{
		const Tagning *tg = regi_tagning();
		show = tg ? regi_visar(tg) : "\311";
	}
	else
	{
		Text t;
		char vad[60];
		if (folj_hiss >= 0) { snprintf(vad, sizeof(vad), "hiss %s", S.elevators[folj_hiss].name); t = Tx("Du f\232ljer {0}", vad); }
		else if (folj_vaning >= 0) { t = Tx("Du f\232ljer {0}", T_in(Tx("v\214ning {0}", vaningsdata[folj_vaning].etikett))); }
		else if (folj_person >= 0 && personById(folj_person)) t = Tx("Du f\232ljer {0}", personById(folj_person)->name);
		else t = Tx("Fri kamera \320 du scrollar sj\212lv");
		show = T_str(&t);
	}
	snprintf(rad1, sizeof(rad1), "%s %s  %s", regi_aktiv ? "\245 LIVE" : "||", regi_vem(), show);
	rad2[0] = 0;
	if (S.chiefOn && chef_say.dec && S.t < chef_say.until) { snprintf(rad2, sizeof(rad2), "%s: %s", chef_say_vem(), T_str(&chef_say.text)); n++; }
	if (bio) n++;
	TextFont(kFontIDGeneva); TextSize(bio ? 12 : 9); TextFace(bio ? bold : normal);
	hrad = bio ? 16 : 12;
	w1 = TextWidth(rad1, 0, (short)strlen(rad1)); w2 = rad2[0] ? TextWidth(rad2, 0, (short)strlen(rad2)) : 0;
	if (bio) w3 = TextWidth(nyckel, 0, (short)strlen(nyckel));
	w = w1 > w2 ? w1 : w2; if (w3 > w) w = w3;
	w += 16;
	if (w > bild->right - bild->left - 12) w = bild->right - bild->left - 12;
	x = (short)((bild->left + bild->right - w) / 2);
	y = (short)(bild->bottom - (bio ? 24 : 6) - n * hrad - 6);
	{
		Rect yta = bildytan();
		if (y + n * hrad + 6 > yta.bottom - 4) y = (short)(yta.bottom - 4 - n * hrad - 6);
	}
	SetRect(&r, x, y, x + w, y + n * hrad + 6);
	ClipRect(&r);
	RGBForeColor(&bg); PaintRect(&r);
	RGBForeColor(&gul); FrameRect(&r);
	/* rundvisningen pekar på skylten i driftcentralen (spot '#lower'): den blinkar med en tjockare ram */
	if ((visning_fokus() & VF_SKYLT) && (TickCount() / 30) % 2) { PenSize(2, 2); FrameRect(&r); PenSize(1, 1); }
	i = 0;
	MoveTo(x + 8, y + 3 + hrad - 3);
	RGBForeColor(regi_aktiv ? &rod : &vit);
	{
		/* (märket i rött, resten vitt) */
		const char *mark = regi_aktiv ? "\245 LIVE" : "||";
		DrawText(mark, 0, (short)strlen(mark));
		RGBForeColor(&vit);
		DrawText(rad1 + strlen(mark), 0, (short)strlen(rad1 + strlen(mark)));
	}
	i++;
	TextFace(normal);
	if (rad2[0]) { RGBForeColor(&gul); MoveTo(x + 8, y + 3 + (i + 1) * hrad - 3); DrawText(rad2, 0, (short)strlen(rad2)); i++; }
	if (bio) { RGBForeColor(&vit); MoveTo(x + 8, y + 3 + (i + 1) * hrad - 3); DrawText(nyckel, 0, (short)strlen(nyckel)); }
	TextSize(9);
	RGBForeColor(&svart_c);
	{ Rect yta = bildytan(); ClipRect(&yta); }
}

/* bildrutan: bakgrundens synliga rader, det som rör sig ovanpå, och sedan till fönstret */
static void visa(void)
{
	PixMapHandle pb = GetGWorldPixMap(bakgrund), pr = GetGWorldPixMap(ram);
	RGBColor svart = { 0, 0, 0 }, vit = { 0xFFFF, 0xFFFF, 0xFFFF };
	RgnHandle gammal = NewRgn();
	Rect yta = bildytan(), src, dst;
	short b = (short)((yta.right - yta.left) / skala), h = synliga_rader(), r;
	Rityta ry, rb;
	double t0 = sekunder();

	if (b > BILD_B) b = BILD_B;
	rita_synlig = b;
	if (rulla + h > BILD_H) h = BILD_H - rulla;
	LockPixels(pb);
	LockPixels(pr);
	yta_av(bakgrund, &rb, rulla, h);
	yta_av(ram, &ry, rulla, h);
	for (r = 0; r < h; r++)
		memcpy((char *)ry.pix + (long)r * ry.radbyte, (char *)rb.pix + (long)r * rb.radbyte, BILD_B * 2);
	rita_liv(&ry, anim, ram_dt, folj_hiss, folj_person);
	ram_dt = 0;

	SetRect(&src, 0, rulla, b, rulla + h);
	bild_x0 = yta.left + (bio && yta.right - yta.left > b * skala ? (yta.right - yta.left - b * skala) / 2 : 0);
	SetRect(&dst, bild_x0, 0, bild_x0 + b * skala, h * skala);
	SetPort(win);
	GetClip(gammal);
	ClipRect(&yta);
	RGBForeColor(&svart);
	RGBBackColor(&vit);
	kopiera_till_fonstret(pr, &src, win, &dst);   /* (via skärmens färgdjup, kopiera.c) */
	UnlockPixels(pr);
	UnlockPixels(pb);
	if (bio)
	{
		/* (i biografläget är det mörkt runt bilden) */
		Rect q = yta;
		RGBColor m = { 0x1000, 0x1400, 0x1800 };
		RGBForeColor(&m);
		q.right = dst.left; PaintRect(&q);
		q = yta; q.left = dst.right; PaintRect(&q);
		q = yta; q.top = dst.bottom; PaintRect(&q);
		RGBForeColor(&svart);
	}
	else
	{
		if (dst.right < yta.right) { Rect q = yta; q.left = dst.right; EraseRect(&q); }
		if (dst.bottom < yta.bottom) { Rect q = yta; q.top = dst.bottom; EraseRect(&q); }
	}
	textskylt(&dst);
	SetClip(gammal);
	DisposeRgn(gammal);
	bilder++;
	ritsek += sekunder() - t0;
}

static void rulla_till(short y)
{
	short gammal = rulla;
	rulla = y;
	satt_lista();
	if (rulla != gammal) visa();
}

/* manuell rullning: kameran slutar följa */
static void sluta_folja(void)
{
	/* (kameran minns vad den följde – F kopplar på igen) */
	if (folj_hiss >= 0) { senast_typ = 1; senast_id = folj_hiss; }
	else if (folj_person >= 0) { senast_typ = 2; senast_id = folj_person; }
	else if (folj_vaning >= 0) { senast_typ = 3; senast_id = folj_vaning; }
	folj_hiss = -1; folj_person = -1; folj_vaning = -1; minut = -1;
}
/* spelaren tar kameran: regissören pausar (tar den igen när spelaren släpper den, regi_tillbaka) */
static void manuellt(void) { sluta_folja(); regi_aktiv = 0; regi_fri = 0; }
static void byt_regi(void)
{
	regi_pa = !regi_pa;
	regi_aktiv = regi_pa; regi_fri = 0;
	if (regi_pa) { sluta_folja(); regi_borja(); }
}

static pascal void lista_steg(ControlHandle c, short del)
{
	short sida = synliga_rader() - 16;
	manuellt();
	switch (del)
	{
	case kControlUpButtonPart: rulla_till(rulla - 8); break;
	case kControlDownButtonPart: rulla_till(rulla + 8); break;
	case kControlPageUpPart: rulla_till(rulla - sida); break;
	case kControlPageDownPart: rulla_till(rulla + sida); break;
	}
}

static void anpassa_fonstret(int ny)
{
	Rect skarm = qd.screenBits.bounds;
	short b = PANEL_B + BILD_B * skala + kLista - 1, h = BILD_H * skala;
	if (b > skarm.right - 16) b = skarm.right - 16;
	if (h > skarm.bottom - 70) h = skarm.bottom - 70;   /* (fönstret börjar på 44 och slutar ovanför Control Strip längst ner) */
	if (ny)
	{
		Rect fr;
		SetRect(&fr, 8, 44, 8 + b, 44 + h);
		win = NewCWindow(NULL, &fr, "\pTornet", false, documentProc, (WindowPtr)-1, true, 0);
	}
	else SizeWindow(win, b, h, true);
}

static void byt_skala(short s)
{
	MenuHandle m = GetMenuHandle(kVisaMenu);
	short mitt = rulla + synliga_rader() / 2;
	skala = s;
	CheckItem(m, kLiten, skala == 1);
	CheckItem(m, kStor, skala == 2);
	anpassa_fonstret(0);
	rulla = mitt - synliga_rader() / 2;
	placera_lista();
	SetPort(win);
	InvalRect(&win->portRect);
}

/* fönstrets titel: klockan, farten och det som följs */
static void titel(void)
{
	char s[200], ut[6];
	Str255 p;
	int m = (int)floor(hour() * 60), n;
	static const char *const FART[4] = { "1/4x", "1/2x", "1x", "2x" };   /* (Mac Roman har inget × eller ¼) */
	if (m == minut) return;
	minut = m;
	klockstrang(hour(), ut);
	n = snprintf(s, sizeof(s), "Tornet%s \320 %s \245 %s%s", TORNET_UTV ? " " TORNET_VERSION_TEXT : "", ut, paus ? "paus" : spola ? "12x >>" : FART[fart], "");   /* (ett utvecklingsbygge visar sin version) */
	if (regi_aktiv) n += snprintf(s + n, sizeof(s) - n, " \245 %s", oversatt("Regiss\232ren"));
	else if (folj_hiss >= 0) n += snprintf(s + n, sizeof(s) - n, " \245 %s %s", sprak_en ? "following" : "f\232ljer", S.elevators[folj_hiss].name);
	else if (folj_person >= 0)
	{
		int i;
		for (i = 0; i < S.npeople; i++)
			if (S.people[i]->id == folj_person) { n += snprintf(s + n, sizeof(s) - n, " \245 %s %s", sprak_en ? "following" : "f\232ljer", S.people[i]->name); break; }
	}
	else if (folj_vaning >= 0) n += snprintf(s + n, sizeof(s) - n, " \245 %s %s", sprak_en ? "following floor" : "f\232ljer v\214ning", vaningsdata[folj_vaning].etikett);
	if (n > (int)sizeof(s) - 1) n = (int)sizeof(s) - 1;   /* (snprintf ger längden texten skulle ha fått) */
	p[0] = (unsigned char)n;
	memcpy(p + 1, s, n);
	SetWTitle(win, p);
}

/* ------------------------------------------------------------------ */
/* simuleringen                                                        */
/* ------------------------------------------------------------------ */

/* advance() i JS: verklig tid samlas på hög (högst 2 s) och simuleringen tar hela steg */
static long dag = 1;
static void framat(double dt)
{
	double t0 = sekunder();
	acc += dt * fartx();
	if (acc > 2) acc = 2;
	while (acc >= DT)
	{
		step(DT);
		acc -= DT;
		steg++;
		if (S.day != dag) { dag = S.day; logga("dag %ld b\x9Arjar (fr\232 %lu)", S.day, S.seed); ljus = -1; }   /* (det mjuka dygnsskiftet, rollDay) */
	}
	simsek += sekunder() - t0;
}

/* en incident börjar: kameran tittar till våningen i 5 s utan att släppa det den följer (peekFloor i view.js) */
static double titta_t;
static double titta_y;
static void titta_till(int floor) { titta_y = FLOOR_Y(floor) - FLOOR_H / 2; titta_t = anim + 5; }

/* kameran följer det man klickat på */
static void kameran(double dt)
{
	double y;
	short mal, nu;
	if (!regi_aktiv && anim < titta_t)
	{
		/* (regissören klipper själv dit – det gäller bara när spelaren har kameran) */
		mal = (short)(titta_y / PX - synliga_rader() / 2);
		nu = (short)(rulla + (mal - rulla) * 0.2);
		if (nu == rulla && mal != rulla) nu += mal > rulla ? 1 : -1;
		rulla = nu;
		satt_lista();
		return;
	}
	if (!regi_aktiv && regi_pa)
	{
		regi_fri += dt;
		if (regi_tillbaka(regi_fri, folj_hiss >= 0 || folj_person >= 0, paus)) { sluta_folja(); regi_aktiv = 1; regi_borja(); logga("regiss\232ren tar kameran igen"); }
	}
	if (regi_aktiv)
	{
		const Tagning *t0 = regi_tagning(), *t1;
		regi_tick(dt, paus);
		t1 = regi_tagning();
		if (t1 && t1 != t0) minut = -1;
		if (!regi_y(&y)) return;
		/* (som i director.js: kameran rör sig bara när tagningen hamnar utanför mittenbandet, eller följer en hiss) */
		{
			double top = (rulla + synliga_rader() * 0.3) * PX, bot = (rulla + synliga_rader() * 0.7) * PX;
			if (!(t1 && (t1->sort == TG_HISS || regi_klipp())) && y >= top && y <= bot) return;
		}
	}
	else
	{
		static int jagar;   /* (personen gick utanför mittenbandet: kameran glider tills hen är mitt i bild) */
		if (folj_hiss < 0 && folj_person < 0 && folj_vaning < 0) { jagar = 0; return; }
		if (!folj_y(folj_hiss, folj_person, folj_vaning, &y)) { sluta_folja(); return; }
		if (folj_person >= 0)
		{
			/* som updateCamera i view.js: kameran flyttar sig bara när personen hamnar utanför 22–78 % av bilden */
			double top = (rulla + synliga_rader() * 0.22) * PX, bot = (rulla + synliga_rader() * 0.78) * PX;
			if (y < top || y > bot) jagar = 1;
			if (!jagar) return;
			if (fabs(y / PX - synliga_rader() / 2 - rulla) < 1) { jagar = 0; return; }
		}
		else jagar = 0;
	}
	mal = (short)(y / PX - synliga_rader() / 2);
	nu = (short)(rulla + (mal - rulla) * 0.2);
	if (nu == rulla && mal != rulla) nu += mal > rulla ? 1 : -1;
	rulla = nu;
	satt_lista();
}

/* ljudet: Sound Manager-kanalen öppnas första gången det slås på */
static void byt_ljud(int lj, int mu)
{
	if (lj && !ljud_mac_start()) { logga("ljudet: ingen ljudkanal"); lj = 0; }
	ljud_paslaget = lj; musik_paslagen = mu;
	ljud_satt(lj, mu);
	logga("ljud %s, musik %s", lj ? "p\x8C" : "av", mu ? "p\x8C" : "av");
}
/* varje bildruta: vad som syns och vilken hiss man lyssnar på (den man följer, eller den personen åker i) */
/* rundvisningen varje bildruta (introTick i intro.js): erbjudandet, kameran som följer guiden och rösten */
static void rundvisningen(void)
{
	int fas = visning_fas();
	if (erbjud)
	{
		if (erbjudT0 < 0) erbjudT0 = S.t;
		if (S.t - erbjudT0 > 90 || S.t < erbjudT0 || S.warn.finns || S.fire.finns || S.outage.finns || crewAlarm()) erbjud = 0;
	}
	if (fas == VP_GO && foljdVisning != visning_t0() && visning_host() >= 0) { foljdVisning = visning_t0(); manuellt(); folj_person = visning_host(); }
	if ((fas < 0 || fas == VP_DONE) && foljdVisning >= 0) { if (regi_pa && folj_person >= 0) { sluta_folja(); regi_aktiv = 1; regi_borja(); } foljdVisning = -1; }
	tal_bildruta(ljud_paslaget, paus);
	ljud_rundvisning(touringNow(), tal_pratar());
}
static void ljudet(void)
{
	LjudVy v;
	rundvisningen();
	if (!ljud_paslaget) return;
	v.camY = rulla * (double)PX; v.viewH = synliga_rader() * (double)PX; v.paus = paus; v.lyssna = folj_hiss;
	if (v.lyssna < 0 && folj_person >= 0)
	{
		Person *p = personById(folj_person);
		if (p && p->state == P_RIDE && p->car) v.lyssna = p->car->id;
	}
	ljud_bildruta(&v);
}

/* menyerna på valt språk (resurserna är svenska): titlarna och raderna byts när språket byts */
static StringPtr pstr(Str255 p, const char *s) { p[0] = (unsigned char)strlen(s); memcpy(p + 1, s, p[0]); return p; }
static void sprak_menyer(void)
{
	static int var = -1;
	static const char *const SV[6] = { "Arkiv", "Avsluta", "Visa", "Liten (1x)", "Stor (2x)", "Om Tornet\311" };
	static const char *const EN[6] = { "File", "Quit", "View", "Small (1x)", "Large (2x)", "About Tornet\311" };
	const char *const *s;
	Str255 p;
	MenuHandle m;
	if (var == sprak_en) return;
	var = sprak_en;
	s = sprak_en ? EN : SV;
	if ((m = GetMenuHandle(kArkivMenu)) != 0)
	{
		pstr(p, s[0]); memcpy((**m).menuData, p, p[0] + 1);
		SetMenuItemText(m, kAvsluta, pstr(p, s[1])); CalcMenuSize(m);
	}
	if ((m = GetMenuHandle(kVisaMenu)) != 0)
	{
		pstr(p, s[2]); memcpy((**m).menuData, p, p[0] + 1);
		SetMenuItemText(m, kLiten, pstr(p, s[3])); SetMenuItemText(m, kStor, pstr(p, s[4])); CalcMenuSize(m);
	}
	if ((m = GetMenuHandle(kAppleMenu)) != 0) { SetMenuItemText(m, kOm, pstr(p, s[5])); CalcMenuSize(m); }
	/* (titlarnas bredd räknas när menyn sätts in: ta ut och sätt in Arkiv och Visa igen) */
	{
		MenuHandle a = GetMenuHandle(kArkivMenu), v = GetMenuHandle(kVisaMenu);
		if (a && v) { DeleteMenu(kVisaMenu); DeleteMenu(kArkivMenu); InsertMenu(a, 0); InsertMenu(v, 0); }
	}
	InvalMenuBar();
	DrawMenuBar();
}

/* spara spelarens val när de ändras (rememberPrefs i start.js) */
static void minns_val(void)
{
	Val nu = val;
	nu.v[VAL_STRATEGI] = S.strategy; nu.v[VAL_SLUMPEN] = S.incLevel; nu.v[VAL_CHEFEN] = S.chiefOn; nu.v[VAL_FELKNAPPAR] = S.mistakes;
	nu.v[VAL_UNDERHALL] = S.maint == 1; nu.v[VAL_REGI] = regi_pa; nu.v[VAL_SPRAK] = sprak_en;
	if (memcmp(&nu, &val, sizeof(val))) { val = nu; val_spara(&val); }
}
/* Hjälp (? eller Om Tornet): välkomstrutan, spelet pausar under tiden; "Be Berit visa runt" beställer en rundvisning */
static void panel_nu(void);
static void rita_allt(void) { SetPort(win); visa(); panel_nu(); DrawControls(win); }
static void hjalpen(void)
{
	int var = paus;
	paus = 1;
	if (start_valkomst(win, 1, guideName()) == 1 && visning_fas() < 0) { erbjud = 0; orderVisning(1); }
	paus = var;
	forra_nollstall = 1;
}

/* N: spola fram natten, eller sluta spola (toggleSkip) */
static void byt_spola(void)
{
	if (spola) { spola = 0; minut = -1; return; }
	if (!kan_spola()) return;
	spola = 1; spola_inc = S.stats.incidents; paus = 0; minut = -1;
}
/* spolningen stannar på morgonen, vid en förvarning eller när en ny incident börjar (skipTick) */
static void spola_tick(void)
{
	if (spola && (hour() >= SPOLA_TILL || hour() < SPOLA_FRAN || S.warn.finns || S.stats.incidents != spola_inc)) { spola = 0; minut = -1; }
}
/* F: koppla loss kameran om den följer något, annars koppla på den igen (toggleCam) */
static void byt_kamera(void)
{
	if (folj_hiss >= 0 || folj_person >= 0 || folj_vaning >= 0) { manuellt(); return; }
	if (senast_typ == 2 && !personById(senast_id)) { senast_typ = 0; return; }
	if (!senast_typ) return;
	{
		int typ = senast_typ;
		long id = senast_id;
		manuellt();
		if (typ == 1) folj_hiss = (int)id; else if (typ == 2) folj_person = id; else folj_vaning = (int)id;
	}
}
/* H: biografläget – panelen döljs, bilden står mitt i fönstret och textskylten blir större (setCinema) */
static void byt_bio(int pa)
{
	bio = pa;
	if (bio && !regi_pa) byt_regi();   /* (biografläget startar regissören, som i JS) */
	SetPort(win);
	InvalRect(&win->portRect);
}

static void byt_fart(int d)
{
	spola = 0;
	fart += d;
	if (fart < 0) fart = 0;
	if (fart > 3) fart = 3;
	minut = -1;
}

/* ------------------------------------------------------------------ */
/* menyer och Apple-händelser                                          */
/* ------------------------------------------------------------------ */

static void meny(long val)
{
	short m = HiWord(val), rad = LoWord(val);
	if (m == kAppleMenu)
	{
		if (rad == kOm) hjalpen();
		else
		{
			Str255 namn;
			GetMenuItemText(GetMenuHandle(kAppleMenu), rad, namn);
			OpenDeskAcc(namn);
		}
	}
	else if (m == kArkivMenu && rad == kAvsluta) klar = 1;
	else if (m == kVisaMenu) byt_skala(rad == kLiten ? 1 : 2);
	HiliteMenu(0);
}

static pascal OSErr ae_ok(const AppleEvent *e, AppleEvent *r, long ref) { return noErr; }
static pascal OSErr ae_avsluta(const AppleEvent *e, AppleEvent *r, long ref)
{
	logga("avsluta (Apple-h\x8Andelse)");
	klar = 1;
	return noErr;
}

static void apple_handelser(void)
{
	AEInstallEventHandler(kCoreEventClass, kAEOpenApplication, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEOpenDocuments, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEPrintDocuments, NewAEEventHandlerUPP(ae_ok), 0, false);
	AEInstallEventHandler(kCoreEventClass, kAEQuitApplication, NewAEEventHandlerUPP(ae_avsluta), 0, false);
}

/* ------------------------------------------------------------------ */
/* händelser                                                           */
/* ------------------------------------------------------------------ */

/* sluta följa (unfollow i input.js): kameran står kvar och regissören tar över direkt om den är vald */
static void sluta(void)
{
	manuellt();
	spar_person = -1;
	regi_fri = 1e9;
}
/* följ nästa som är inne på våningen f (followInside) */
static void folj_inne(int f)
{
	long inne[200];
	int n = panel_inne(f, inne, 200), i, nasta = 0;
	for (i = 0; i < n; i++) if (inne[i] == spar_person) nasta = (i + 1) % n;
	if (n) { manuellt(); folj_person = inne[nasta]; spar_person = folj_person; }
}
/* ett klick i bilden följer det man klickar på (click i input.js); på tomt händer ingenting */
static void klick_i_bilden(Point p)
{
	double wx = LAND_X0 + (double)p.h / skala * PX, wy = (rulla + (double)p.v / skala) * PX;
	int hiss = -1, vaning = -1;
	long person = -1;
	int vad = rita_traff(wx, wy, &hiss, &person, &vaning);
	if (vad == 2) { manuellt(); folj_person = person; }
	else if (vad == 1) { if (folj_hiss == hiss) sluta(); else { manuellt(); folj_hiss = hiss; } }
	else if (vad == 4) folj_inne(vaning);
	else if (vad == 3) { manuellt(); folj_vaning = vaning; }
	logga("klick (%.0f, %.0f): f\232ljer hiss %d, person %ld, v\214ning %d", wx, wy, folj_hiss, folj_person, folj_vaning);
}
/* dra i bilden för att scrolla (view.js); ett tryck utan rörelse är ett klick. (WaitNextEvent varje varv:
 * annars får sshd ingen tid, och musknappens släpp kommer därifrån när någon klickar på distans) */
#define DRA_PX 8
static void dra_eller_klick(Point p)
{
	EventRecord e;
	Point q;
	short r0 = rulla;
	int drar = 0;
	for (;;)
	{
		if (WaitNextEvent(mUpMask, &e, 1, 0)) break;
		GetMouse(&q);
		if (!drar && (q.v - p.v) * (q.v - p.v) + (q.h - p.h) * (q.h - p.h) < DRA_PX * DRA_PX) continue;
		if (!drar) { drar = 1; manuellt(); }
		rulla_till((short)(r0 - (q.v - p.v) / skala));
	}
	if (!drar) { p.h -= bild_x0; klick_i_bilden(p); }
}

/* musen över bilden (mousemove i input.js): vem eller vilken korridor den är över, och muspekaren – en hand över
 * det som går att klicka på, ett hårkors annars (Mac OS 9 har ingen hand: den ritas här) */
static Cursor handen = {
	{ 0x0600, 0x0900, 0x0900, 0x0900, 0x09C0, 0x0938, 0x6924, 0x9809, 0x8801, 0x4001, 0x2001, 0x2002, 0x1002, 0x0804, 0x0404, 0x07FC },
	{ 0x0600, 0x0F00, 0x0F00, 0x0F00, 0x0FC0, 0x0FF8, 0x6FFC, 0xFFFF, 0xFFFF, 0x7FFF, 0x3FFF, 0x3FFE, 0x1FFE, 0x0FFC, 0x07FC, 0x07FC },
	{ 0, 5 } };
static int pekare = -1;   /* 0 = pil, 1 = hand, 2 = hårkors */
static void musen(void)
{
	int ny = 0, hiss = -1, vaning = -1, vad;
	long person = -1;
	rita_hover_person = -1; rita_hover_dorr = -1;
	rita_sparad = spar_person >= 0 ? spar_person : folj_person;
	if (win == FrontWindow())
	{
		Point p;
		Rect yta = bildytan();
		SetPort(win);
		GetMouse(&p);
		if (PtInRect(p, &yta) && p.h >= bild_x0)
		{
			double wx = LAND_X0 + (double)(p.h - bild_x0) / skala * PX, wy = (rulla + (double)p.v / skala) * PX;
			vad = rita_traff(wx, wy, &hiss, &person, &vaning);
			if (vad == 2) rita_hover_person = person;
			else if (vad == 4) rita_hover_dorr = vaning;
			ny = vad ? 1 : 2;
		}
	}
	if (ny == pekare) return;
	pekare = ny;
	if (ny == 1) SetCursor(&handen);
	else if (ny == 2) { CursHandle k = GetCursor(crossCursor); if (k) SetCursor(*k); else SetCursor(&qd.arrow); }
	else SetCursor(&qd.arrow);
}

/* verktygstipset (panels.js): när musen vilar TIPS_S på en knapp med en förklaring visas den; den försvinner när
 * musen går därifrån eller man klickar. Panelen ritas om var fjärdedels sekund, så tipset ritas om efter den. */
#define TIPS_S 0.25
static Knapp tipsK;
static double tipsT0;
static int tipsVisas, tipsHar;
static void tips_dolj(void) { if (tipsVisas) { tipsVisas = 0; panel_nu(); } tipsHar = 0; }
static void tips_tick(double nu)
{
	Point p;
	const Knapp *k = 0;
	if (win != FrontWindow() || bio) { tips_dolj(); return; }
	SetPort(win);
	GetMouse(&p);
	if (p.h >= 0 && p.h < PANEL_B && p.v >= 0) k = panel_klick(p);
	if (!k || !k->tips[0]) { tips_dolj(); return; }
	if (!tipsHar || !EqualRect(&k->r, &tipsK.r) || strcmp(k->tips, tipsK.tips))
	{
		tips_dolj();
		tipsK = *k; tipsHar = 1; tipsT0 = nu;
		return;
	}
	if (!tipsVisas && nu - tipsT0 >= TIPS_S) { tipsVisas = 1; panel_tips_rita(win, &tipsK); }
}

/* en knapp i panelen */
static double panel_t;
static void panel_knapp(Point p)
{
	const Knapp *k = panel_klick(p);
	if (!k) return;
	if (k->handling == PK_PAUS) { paus = !paus; minut = -1; }
	else if (k->handling == PK_FART) { paus = 0; spola = 0; fart = k->arg; minut = -1; }
	else if (k->handling == PK_SPOLA) byt_spola();
	else if (k->handling == PK_INNE) folj_inne(k->arg);
	else if (k->handling == PK_VANING_TRIG) logga("framkalla %d p\214 v\214ning %d: %s", k->g, k->arg, act_framkalla_vaning(k->g, k->arg) ? "ja" : "g\214r inte nu");
	else if (k->handling == PK_BESOK) { long id = act_besokare(k->arg); if (id >= 0) { manuellt(); folj_person = id; spar_person = id; } }
	else if (k->handling == PK_BRANDVAL)
	{
		/* nästa brandvåning: slumpad, sedan kontorsvåningarna ovanför entrén (FIRE_FLOORS) */
		int f = brandval;
		do { f = f < 0 ? V_LOBBY + 1 : f + 1; } while (f <= V_TOP && vaningsdata[f].tema == TEMA_ROOF);
		brandval = f > V_TOP ? -1 : f;
	}
	else if (k->handling == PK_KAOS)
	{
		if (kaos_armad > 0 && sekunder() - kaos_armad < 3) { kaos_armad = 0; logga("Murphys lag: %s", act_framkalla(TRIG_KAOS) ? "ja" : "g\214r inte nu"); }
		else kaos_armad = sekunder();
	}
	else if (k->handling == PK_KAMERA_MED) { manuellt(); folj_person = k->arg; spar_person = k->arg; }
	else if (k->handling == PK_SPRAK) sprak_en = !sprak_en;
	else if (k->handling == PK_KORT) { logga("val: %s %d %d", k->nyckel, k->g, k->arg); kort_gor(k->g, k->arg, k->nyckel); }
	else if (k->handling == PK_FRAMKALLA) logga("framkalla %d: %s", k->arg, (k->arg == INC_FIRE && brandval >= 0 ? act_framkalla_vaning(INC_FIRE, brandval) : act_framkalla(k->arg)) ? "ja" : "g\214r inte nu");
	else if (k->handling == PK_STYRLOGIK) act_styrlogik(k->arg);
	else if (k->handling == PK_SLUMPEN) act_slumpen(k->arg);
	else if (k->handling == PK_CHEF) act_chef(k->arg);
	else if (k->handling == PK_VISA_HISS) { manuellt(); folj_hiss = k->arg; }
	else if (k->handling == PK_VISA_VANING) { manuellt(); folj_vaning = k->arg; }
	else if (k->handling == PK_REGI) byt_regi();
	else if (k->handling == PK_VISNING)
	{
		switch (k->arg)
		{
		case VK_JA: erbjud = 0; orderVisning(0); break;
		case VK_NEJ: erbjud = 0; break;
		case VK_NASTA: tal_tyst(); nextVisning(); break;
		case VK_SLUT: tal_tyst(); if (visning_fas() < 0) erbjud = 0; else endVisning(); break;
		case VK_FOLJ: if (visning_host() >= 0) { manuellt(); folj_person = visning_host(); } break;
		case VK_IGEN: tal_igen(); break;
		case VK_NU: if (visning_fas() < 0) { erbjud = 0; orderVisning(1); } break;
		}
	}
	else if (k->handling == PK_LJUD) byt_ljud(!ljud_paslaget, musik_paslagen);
	else if (k->handling == PK_MUSIK) byt_ljud(ljud_paslaget || !musik_paslagen, !musik_paslagen);
	else if (k->handling == PK_NOTIS) { if (k->arg < 0) panel_notis_oppna(-(long)k->arg); else notis_stang(k->arg); }
	else if (k->handling == PK_GARDAGEN) panel_gardagen_knapp(k->arg);
	else if (k->handling == PK_KORT_VIK) panel_kort_oppna(k->nyckel);
	else if (k->handling == PK_VY) panel_vy(k->arg);
	else if (k->handling == PK_FILTER) panel_filter(k->arg);
	else if (k->handling == PK_PERSON) { manuellt(); folj_person = k->arg; }
	else if (k->handling == PK_INST) { if (k->arg / 10 == 2) sprak_en = k->arg % 10; else act_installning(k->arg / 10, k->arg % 10); }
	else if (k->handling == PK_GARDAGEN_VISA) panel_visa_gardagen();
	else if (k->handling == PK_BIO) byt_bio(1);
	else if (k->handling == PK_BRICKOR) rita_brickor = !rita_brickor;
	else if (k->handling == PK_HJALP) hjalpen();
	else if (k->handling == PK_SLUTA) { if (k->arg) panel_stang_vy(); else sluta(); }
	else if (k->handling == PK_KORT_STANG) panel_kort_stang(k->nyckel);
	else if (k->handling == PK_HISS)
	{
		static const int TYP[7] = { 0, 0, 0, INC_FAULT, INC_HEAT, INC_CABLE, INC_PANO };
		int id = k->arg / 10, vad = k->arg % 10;
		if (vad == 0) act_ur_drift(id);
		else if (vad == 1) act_service(id);
		else if (vad == 2) act_nodsank(id);
		else logga("framkalla %d i hiss %d: %s", TYP[vad], id, act_framkalla_hiss(TYP[vad], id) ? "ja" : "g\214r inte nu");
	}
	panel_t = 0;
}
static void panel_nu(void)
{
	PanelLage L;
	L.paus = paus; L.fart = fart; L.hiss = folj_hiss; L.person = folj_person; L.regi = regi_aktiv;
	L.ljud = ljud_paslaget; L.musik = musik_paslagen; L.erbjud = erbjud;
	L.spola = spola; L.kanSpola = kan_spola();
	/* (spåras en person följer panelen hen även när kameran är loss) */
	if (folj_person >= 0) spar_person = folj_person;
	if (folj_hiss >= 0 || folj_vaning >= 0 || (spar_person >= 0 && !personById(spar_person))) spar_person = -1;
	L.person = spar_person; L.kamera = folj_person >= 0 && folj_person == spar_person;
	L.vaning = regi_aktiv ? -1 : folj_vaning; L.brandval = brandval;   /* (regissörens startpunkt i entrén är inget spelaren valt) */
	L.kaosArmad = kaos_armad > 0 && sekunder() - kaos_armad < 3;
	L.brickor = rita_brickor;
	if (bio) return;   /* (biografläget: ingen panel) */
	panel_rita(win, &L);
}

static void klick(EventRecord *ev)
{
	WindowPtr fw;
	ControlHandle c;
	Point p;
	short del;
	tipsVisas = 0; tipsHar = 0;   /* (ett klick tar bort verktygstipset – panelen ritas om ändå) */

	switch (FindWindow(ev->where, &fw))
	{
	case inMenuBar: meny(MenuSelect(ev->where)); break;
	case inSysWindow: SystemClick(ev, fw); break;
	case inDrag: DragWindow(fw, ev->where, &qd.screenBits.bounds); break;
	case inGoAway: if (TrackGoAway(fw, ev->where)) klar = 1; break;
	case inGrow:
	{
		Rect gr;
		long ny;
		SetRect(&gr, PANEL_B + 160, 120, PANEL_B + BILD_B * skala + kLista, BILD_H * skala + 1);
		ny = GrowWindow(fw, ev->where, &gr);
		if (ny)
		{
			SizeWindow(fw, LoWord(ny), HiWord(ny), true);
			placera_lista();
			SetPort(win);
			InvalRect(&win->portRect);
		}
		break;
	}
	case inContent:
		if (fw != FrontWindow()) { SelectWindow(fw); break; }
		SetPort(win);
		p = ev->where;
		GlobalToLocal(&p);
		del = FindControl(p, win, &c);
		if (c == lista)
		{
			manuellt();
			if (del == kControlIndicatorPart)
			{
				TrackControl(c, p, NULL);
				rulla_till(GetControlValue(c));
			}
			else if (del) TrackControl(c, p, NewControlActionUPP(lista_steg));
		}
		else if (!bio && p.h < PANEL_B) panel_knapp(p);
		else if (p.h >= bild_x0) dra_eller_klick(p);
		break;
	}
}

static void tangent(EventRecord *ev)
{
	char c = (char)(ev->message & charCodeMask);
	short sida = synliga_rader() - 16;
	if (ev->modifiers & cmdKey) { if (ev->what == keyDown) meny(MenuKey(c)); return; }
	switch (c)
	{
	case ' ': if (ev->what == keyDown) { paus = !paus; minut = -1; } break;
	case '1': case '2': if (ev->what == keyDown) { spola = 0; fart = c == '1' ? 2 : 3; minut = -1; } break;   /* (1× och 2×) */
	case '-': if (ev->what == keyDown) byt_fart(-1); break;   /* − och + stegar mellan farterna */
	case '+': case '=': if (ev->what == keyDown) byt_fart(1); break;
	case 'a': case 'A': if (ev->what == keyDown) byt_regi(); break;
	case 'm': case 'M': if (ev->what == keyDown) byt_ljud(!ljud_paslaget, musik_paslagen); break;
	case 'n': case 'N': if (ev->what == keyDown) byt_spola(); break;
	case 'f': case 'F': if (ev->what == keyDown) byt_kamera(); break;
	case 's': case 'S':
		if (ev->what == keyDown)
		{
			static const char *const STRAT[6] = { "SMART", "RUSNING", "ENERGISN\201L", "N\200RMAST", "KAOS", "KNAPPAR" };
			act_styrlogik((S.strategy + 1) % 6);
			logg(LOGG_SYS, -1, -1, "Styrlogik: {0}", STRAT[S.strategy]);
		}
		break;
	case 't': case 'T': if (ev->what == keyDown) rita_brickor = !rita_brickor; break;
	case 'h': case 'H': if (ev->what == keyDown) byt_bio(!bio); break;
	case '?': case '/': if (ev->what == keyDown) hjalpen(); break;
	case 0x1B: if (ev->what == keyDown) { if (bio) byt_bio(0); else if (!panel_stang_vy()) sluta(); } break;   /* Esc: biografläget, vyn, sluta följa */
	case 0x1E: manuellt(); rulla_till(rulla - FLOOR_H / PX); break;   /* pil upp: en våning */
	case 0x1F: manuellt(); rulla_till(rulla + FLOOR_H / PX); break;   /* pil ner */
	case 0x0B: manuellt(); rulla_till(rulla - sida); break;        /* Page Up */
	case 0x0C: manuellt(); rulla_till(rulla + sida); break;        /* Page Down */
	case 0x01: manuellt(); rulla_till(0); break;                   /* Home */
	case 0x04: manuellt(); rulla_till(BILD_H); break;              /* End */
	}
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

static int ny_gworld(GWorldPtr *g)
{
	Rect r;
	QDErr qerr;
	SetRect(&r, 0, 0, BILD_B, BILD_H);
	qerr = NewGWorld(g, 16, &r, NULL, NULL, 0);
	if (qerr != noErr) qerr = NewGWorld(g, 16, &r, NULL, NULL, useTempMem);
	if (qerr != noErr) logga("NewGWorld misslyckades: %d", qerr);
	return qerr == noErr;
}

int main(void)
{
	Rect skarm;
	EventRecord ev;
	long sysv = 0;
	short djup;
	double forra;

	InitGraf(&qd.thePort);
	InitFonts();
	InitWindows();
	InitMenus();
	TEInit();
	InitDialogs(NULL);
	InitCursor();
	FlushEvents(everyEvent, 0);

	Gestalt(gestaltSystemVersion, &sysv);
	skarm = qd.screenBits.bounds;
	djup = (**(**GetMainDevice()).gdPMap).pixelSize;
	logga("=== start Tornet %s (byggd %s %s), Mac OS %lx.%lx.%lx, sk\x8Arm %dx%d i %d bitar", TORNET_VERSION_TEXT,
	      __DATE__, __TIME__, (sysv >> 8) & 0xF, (sysv >> 4) & 0xF, sysv & 0xF,
	      skarm.right - skarm.left, skarm.bottom - skarm.top, djup);
	apple_handelser();

	SetMenuBar(GetNewMBar(128));
	AppendResMenu(GetMenuHandle(kAppleMenu), 'DRVR');
	DrawMenuBar();

	if (!ny_gworld(&bakgrund) || !ny_gworld(&ram) || !panel_init(skarm.bottom - skarm.top)) { SysBeep(10); return 1; }
	val_las(&val);
	sprak_en = val.v[VAL_SPRAK];
	regi_pa = val.v[VAL_REGI]; regi_aktiv = regi_pa;
	erbjud = !val.v[VAL_RUNDVISNING];   /* (Berit erbjuder en rundvisning första gången) */
	{
		unsigned long sek;
		GetDateTime(&sek);
		sim_mjuk = 1;                    /* (spelet rullar vidare kl 06, som start.js) */
		sim_dygnsslut = panel_gardagen;  /* (gårdagens sammanfattning sparas just före skiftet) */
#ifdef PROV_FRO
		/* provbygge (cmake -DPROV_FRO=1 -DPROV_TIMME=15.5): ett bestämt dygn, framspolat till ett klockslag */
		(void)sek;
		newSimLage(PROV_FRO, LAGE_NORMAL);
		while (hour() < PROV_TIMME) step(DT);
#else
		/* spelarens val från förra gången (prefs i start.js) */
		sim_strategi = val.v[VAL_STRATEGI];
		newSimOpt(sek % 100000, val.v[VAL_SLUMPEN], val.v[VAL_FELKNAPPAR], val.v[VAL_UNDERHALL], 1);
		S.chiefOn = (char)val.v[VAL_CHEFEN];
		sim_strategi = STRAT_SMART;
#endif
		logga("dygnet: fr\232 %lu", S.seed);
	}
	rita_bakgrunden();

	skala = skarm.right >= PANEL_B + BILD_B * 2 + kLista + 16 ? 2 : 1;
	CheckItem(GetMenuHandle(kVisaMenu), kLiten, skala == 1);
	CheckItem(GetMenuHandle(kVisaMenu), kStor, skala == 2);
	anpassa_fonstret(1);
	SetPort(win);
	lista = NewControl(win, &win->portRect, "\p", true, 0, 0, 0, kControlScrollBarProc, 0);
	folj_vaning = V_LOBBY;   /* (rullar dit första bildrutan; sedan klipper regissören) */   /* (bÃ¶rjar vid entrÃ©n) */
	rulla = (short)((FLOOR_Y(V_LOBBY) - FLOOR_H / 2) / PX - synliga_rader() / 2);
	placera_lista();
	ShowWindow(win);
	logga("f\x9Anstret %dx%d, skala %d", win->portRect.right, win->portRect.bottom, skala);
	/* första gången: uppstarten i DOS-svart och välkomstrutan (startGame i start.js) */
	if (!val.v[VAL_UPPSTART]) { val.v[VAL_UPPSTART] = 1; val_spara(&val); start_uppstart(win); }
	start_rita_om = rita_allt;
	sim_incident = titta_till;
	if (!val.v[VAL_VALKOMST]) { val.v[VAL_VALKOMST] = 1; val_spara(&val); visa(); panel_nu(); DrawControls(win); start_valkomst(win, 0, guideName()); }
	if (erbjud) { val.v[VAL_RUNDVISNING] = 1; val_spara(&val); }
	logg(LOGG_SYS, -1, -1, "Dag 1 b\232rjar \320 d\232rrarna \232ppnas!");

	forra = matt0 = sekunder();
	while (!klar)
	{
		double nu;
		if (WaitNextEvent(everyEvent, &ev, 0, NULL))
		{
			WindowPtr fw;
			switch (ev.what)
			{
			case mouseDown: klick(&ev); break;
			case keyDown:
			case autoKey: tangent(&ev); break;
			case updateEvt:
				fw = (WindowPtr)ev.message;
				BeginUpdate(fw);
				if (fw == win) { visa(); panel_nu(); DrawControls(win); DrawGrowIcon(win); }
				EndUpdate(fw);
				break;
			case activateEvt:
				if ((WindowPtr)ev.message == win) { HiliteControl(lista, (ev.modifiers & activeFlag) ? 0 : 255); DrawGrowIcon(win); }
				break;
			case kHighLevelEvent:
				AEProcessAppleEvent(&ev);
				break;
			}
		}
		if (ljud_paslaget) { double l0 = sekunder(); ljud_pumpa(); ljudsek += sekunder() - l0; }
		nu = sekunder();
		if (forra_nollstall) { forra = nu; forra_nollstall = 0; }
		/* en bildruta högst 30 gånger i sekunden */
		if (nu - forra >= 1.0 / 30)
		{
			double dt = nu - forra;
			forra = nu;
			if (!paus) { double sl = regi_slowmo(dt, paus); framat(dt * sl); anim += dt * fartx(); ram_dt += dt * fartx() * sl; }
			if (nattsteg(hour()) != ljus) rita_bakgrunden();
			kameran(dt);
			{ double l0 = sekunder(); ljudet(); ljudsek += sekunder() - l0; }
			spola_tick();
			sprak_menyer();
			titel();
			musen();
			visa();
			if (nu - panel_t >= 0.25) { double p0 = sekunder(); panel_t = nu; panel_nu(); panelsek += sekunder() - p0; minns_val(); if (tipsVisas) panel_tips_rita(win, &tipsK); }
			tips_tick(nu);
		}
		if (nu - matt0 >= 60)
		{
			logga("kl %.2f, %d personer: %.1f bilder/s, %.0f steg/s; ritning %.1f ms och simulering %.1f ms per bild; panelen %.1f ms och ljudet %.1f ms per sekund",
			      hour(), S.npeople, bilder / (nu - matt0), steg / (nu - matt0), ritsek * 1000 / (bilder ? bilder : 1), simsek * 1000 / (bilder ? bilder : 1), panelsek * 1000 / (nu - matt0), ljudsek * 1000 / (nu - matt0));
			bilder = 0; steg = 0; ritsek = 0; simsek = 0; panelsek = 0; ljudsek = 0; matt0 = nu;
		}
	}

	ljud_mac_stopp();
	tal_stopp();
	DisposeGWorld(ram);
	DisposeGWorld(bakgrund);
	logga("=== slut");
	return 0;
}
