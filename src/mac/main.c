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
#include "../kort.h"
#include "../regi.h"
#include "../ljud.h"
#include "ljud_mac.h"
#include "tal_mac.h"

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
	r.left += PANEL_B;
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
	SetRect(&dst, PANEL_B, 0, PANEL_B + b * skala, h * skala);
	SetPort(win);
	GetClip(gammal);
	ClipRect(&yta);
	RGBForeColor(&svart);
	RGBBackColor(&vit);
	CopyBits((BitMap *)*pr, &((GrafPtr)win)->portBits, &src, &dst, srcCopy, NULL);
	UnlockPixels(pr);
	UnlockPixels(pb);
	if (dst.right < yta.right) { Rect q = yta; q.left = dst.right; EraseRect(&q); }
	if (dst.bottom < yta.bottom) { Rect q = yta; q.top = dst.bottom; EraseRect(&q); }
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
static void sluta_folja(void) { folj_hiss = -1; folj_person = -1; folj_vaning = -1; minut = -1; }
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
	if (h > skarm.bottom - 52) h = skarm.bottom - 52;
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
	char s[80], ut[6];
	Str255 p;
	int m = (int)floor(hour() * 60), n;
	static const char *const FART[4] = { "1/4x", "1/2x", "1x", "2x" };   /* (Mac Roman har inget × eller ¼) */
	if (m == minut) return;
	minut = m;
	klockstrang(hour(), ut);
	n = snprintf(s, sizeof(s), "Tornet \320 %s \245 %s%s", ut, paus ? "paus" : FART[fart], "");
	if (regi_aktiv) n += snprintf(s + n, sizeof(s) - n, " \245 %s", oversatt("Regiss\232ren"));
	else if (folj_hiss >= 0) n += snprintf(s + n, sizeof(s) - n, " \245 %s %s", sprak_en ? "following" : "f\232ljer", S.elevators[folj_hiss].name);
	else if (folj_person >= 0)
	{
		int i;
		for (i = 0; i < S.npeople; i++)
			if (S.people[i]->id == folj_person) { n += snprintf(s + n, sizeof(s) - n, " \245 %s %s", sprak_en ? "following" : "f\232ljer", S.people[i]->name); break; }
	}
	else if (folj_vaning >= 0) n += snprintf(s + n, sizeof(s) - n, " \245 %s %s", sprak_en ? "following floor" : "f\232ljer v\214ning", vaningsdata[folj_vaning].etikett);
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
	acc += dt * FARTER[fart];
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

/* kameran följer det man klickat på */
static void kameran(double dt)
{
	double y;
	short mal, nu;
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
		if (folj_hiss < 0 && folj_person < 0 && folj_vaning < 0) return;
		if (!folj_y(folj_hiss, folj_person, folj_vaning, &y)) { sluta_folja(); return; }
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

static void byt_fart(int d)
{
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
		if (rad == kOm) SysBeep(10);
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

static void klick_i_bilden(Point p)
{
	double wx = LAND_X0 + (double)p.h / skala * PX, wy = (rulla + (double)p.v / skala) * PX;
	int hiss = -1, vaning = -1;
	long person = -1;
	int vad = rita_traff(wx, wy, &hiss, &person, &vaning);
	manuellt();
	if (vad == 1) folj_hiss = hiss;
	else if (vad == 2) folj_person = person;
	else if (vad == 3) folj_vaning = vaning;
	logga("klick (%.0f, %.0f): f\232ljer hiss %d, person %ld, v\214ning %d", wx, wy, folj_hiss, folj_person, folj_vaning);
}

/* en knapp i panelen */
static double panel_t;
static void panel_knapp(Point p)
{
	const Knapp *k = panel_klick(p);
	if (!k) return;
	if (k->handling == PK_PAUS) { paus = !paus; minut = -1; }
	else if (k->handling == PK_FART) { paus = 0; fart = k->arg; minut = -1; }
	else if (k->handling == PK_SPRAK) sprak_en = !sprak_en;
	else if (k->handling == PK_KORT) { logga("val: %s %d %d", k->nyckel, k->g, k->arg); kort_gor(k->g, k->arg, k->nyckel); }
	else if (k->handling == PK_FRAMKALLA) logga("framkalla %d: %s", k->arg, act_framkalla(k->arg) ? "ja" : "g\214r inte nu");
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
		}
	}
	else if (k->handling == PK_LJUD) byt_ljud(!ljud_paslaget, musik_paslagen);
	else if (k->handling == PK_MUSIK) byt_ljud(ljud_paslaget || !musik_paslagen, !musik_paslagen);
	else if (k->handling == PK_NOTIS) { if (k->arg < 0) panel_notis_oppna(-(long)k->arg); else notis_stang(k->arg); }
	else if (k->handling == PK_GARDAGEN) panel_stang_gardagen();
	else if (k->handling == PK_KORT_VIK) panel_kort_oppna(k->nyckel);
	else if (k->handling == PK_VY) panel_vy(k->arg);
	else if (k->handling == PK_FILTER) panel_filter(k->arg);
	else if (k->handling == PK_PERSON) { manuellt(); folj_person = k->arg; }
	else if (k->handling == PK_INST) { if (k->arg / 10 == 2) sprak_en = k->arg % 10; else act_installning(k->arg / 10, k->arg % 10); }
	else if (k->handling == PK_GARDAGEN_VISA) panel_visa_gardagen();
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
	panel_rita(win, &L);
}

static void klick(EventRecord *ev)
{
	WindowPtr fw;
	ControlHandle c;
	Point p;
	short del;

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
		else if (p.h < PANEL_B) panel_knapp(p);
		else { p.h -= PANEL_B; klick_i_bilden(p); }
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
	case '1': case '-': if (ev->what == keyDown) byt_fart(-1); break;
	case '2': case '+': if (ev->what == keyDown) byt_fart(1); break;
	case 'a': case 'A': if (ev->what == keyDown) byt_regi(); break;
	case 'm': case 'M': if (ev->what == keyDown) byt_ljud(!ljud_paslaget, musik_paslagen); break;
	case 0x1B: manuellt(); break;                                  /* Esc */
	case 0x1E: manuellt(); rulla_till(rulla - 16); break;          /* pil upp */
	case 0x1F: manuellt(); rulla_till(rulla + 16); break;          /* pil ner */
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
	logga("=== start (byggd %s %s), Mac OS %lx.%lx.%lx, sk\x8Arm %dx%d i %d bitar",
	      __DATE__, __TIME__, (sysv >> 8) & 0xF, (sysv >> 4) & 0xF, sysv & 0xF,
	      skarm.right - skarm.left, skarm.bottom - skarm.top, djup);
	apple_handelser();

	SetMenuBar(GetNewMBar(128));
	AppendResMenu(GetMenuHandle(kAppleMenu), 'DRVR');
	DrawMenuBar();

	if (!ny_gworld(&bakgrund) || !ny_gworld(&ram) || !panel_init(skarm.bottom - skarm.top)) { SysBeep(10); return 1; }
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
		newSimLage(sek % 100000, LAGE_NORMAL);   /* (spelets vanliga dygn: slumpen normal; spelarens val och ?seed= kommer i steg 5) */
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
		/* en bildruta högst 30 gånger i sekunden */
		if (nu - forra >= 1.0 / 30)
		{
			double dt = nu - forra;
			forra = nu;
			if (!paus) { double sl = regi_slowmo(dt, paus); framat(dt * sl); anim += dt * FARTER[fart]; ram_dt += dt * FARTER[fart] * sl; }
			if (nattsteg(hour()) != ljus) rita_bakgrunden();
			kameran(dt);
			{ double l0 = sekunder(); ljudet(); ljudsek += sekunder() - l0; }
			titel();
			visa();
			if (nu - panel_t >= 0.25) { double p0 = sekunder(); panel_t = nu; panel_nu(); panelsek += sekunder() - p0; }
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
