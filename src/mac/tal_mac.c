/*
 * Guidens röst på rundvisningen (voice i intro.js): repliken läses upp med Speech Manager på spelarens språk – en
 * kvinnlig röst om någon finns (Victoria, Agnes …). Finns ingen röst på språket (oftast ingen svensk på Mac OS 9),
 * eller är ljudet av, blir det bara text i panelen. Musiken sänks medan hon pratar (ljud.c).
 */
#include <Gestalt.h>
#include <Speech.h>
#include <string.h>

#include "tal_mac.h"
#include "../karna/karna.h"

static SpeechChannel kanal;
static int finns = -1, kanalSprak = -1, pausad;
static long sagd = -1;
static char buf[1024];

static int harTal(void)
{
	long r;
	if (finns < 0) finns = Gestalt(gestaltSpeechAttr, &r) == noErr && (r & (1L << gestaltSpeechMgrPresent));
	return finns;
}
/* rösten på språket (langEnglish = 0, langSwedish = 7): en kvinnlig om någon finns */
static int valjRost(int sprak, VoiceSpec *ut)
{
	short n, i;
	int hittad = 0;
	if (CountVoices(&n) != noErr) return 0;
	for (i = 1; i <= n; i++)
	{
		VoiceSpec v;
		VoiceDescription d;
		if (GetIndVoice(i, &v) != noErr || GetVoiceDescription(&v, &d, sizeof(d)) != noErr) continue;
		if (d.language != (sprak ? langEnglish : langSwedish)) continue;
		if (d.gender == kFemale) { *ut = v; return 1; }
		if (!hittad) { *ut = v; hittad = 1; }
	}
	return hittad;
}
void tal_tyst(void)
{
	if (kanal) StopSpeech(kanal);
}
void tal_igen(void) { sagd = -1; }
int tal_pratar(void) { return kanal && SpeechBusy() > 0; }

void tal_bildruta(int ljudPa, int paus)
{
	int fas = visning_fas();
	const Text *t = visning_line();
	long n = visning_lineN();
	if (!harTal()) return;
	if (fas < 0 || !ljudPa || !t || fas == VP_ORDER || fas == VP_DONE) { tal_tyst(); sagd = n; return; }
	if (kanal && paus != pausad) { pausad = paus; if (paus) PauseSpeechAt(kanal, kImmediate); else ContinueSpeech(kanal); }
	if (n == sagd) return;
	sagd = n;
	if (!kanal || kanalSprak != sprak_en)
	{
		VoiceSpec v;
		if (kanal) { DisposeSpeechChannel(kanal); kanal = 0; }
		kanalSprak = sprak_en;
		if (!valjRost(sprak_en, &v) || NewSpeechChannel(&v, &kanal) != noErr) { kanal = 0; return; }
	}
	StopSpeech(kanal);
	strncpy(buf, T_str(t), sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	{ char *q = strstr(buf, ".."); if (q) memmove(q, q + 1, strlen(q)); }   /* (driftText: replace('..', '.')) */
	SpeakText(kanal, buf, (long)strlen(buf));
}
void tal_stopp(void)
{
	if (kanal) { StopSpeech(kanal); DisposeSpeechChannel(kanal); kanal = 0; }
}
