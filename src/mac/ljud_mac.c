/*
 * Ljudet på Mac OS 9: en Sound Manager-kanal (sampledSynth, stereo) som matas med färdiga buffertar, 16 bitar
 * 22 050 Hz. Huvudslingan fyller på (ljud_pumpa) så att det ligger några buffertar i kö; kanalens callBackCmd
 * räknar bara upp hur många som har spelats – inget räknas på avbrottsnivå, och mixern (ljud.c) körs aldrig
 * därifrån. Stannar huvudslingan (menyer, flyttat fönster) tystnar ljudet tills den går igen.
 */
#include <Sound.h>
#include <string.h>

#include "ljud_mac.h"
#include "../ljud.h"

#define NBUF 4
#define KO 3                 /* så många buffertar som ligger i kö (≈ 0,28 s) */
#define RAMAR 2048           /* ramar per buffert (≈ 93 ms) */

static SndChannelPtr kanal;
static ExtSoundHeader hdr[NBUF];
static short pcm[NBUF][RAMAR * 2];
static volatile long klara;
static long skickade;
static SndCallBackUPP upp;

static pascal void klar(SndChannelPtr c, SndCommand *cmd) { (void)c; (void)cmd; klara++; }

int ljud_mac_start(void)
{
	OSErr err;
	if (kanal) return 1;
	upp = NewSndCallBackUPP(klar);
	err = SndNewChannel(&kanal, sampledSynth, initStereo, upp);
	if (err != noErr) { kanal = 0; return 0; }
	klara = skickade = 0;
	return 1;
}

void ljud_mac_stopp(void)
{
	if (!kanal) return;
	SndDisposeChannel(kanal, true);
	kanal = 0;
}

void ljud_pumpa(void)
{
	if (!kanal) return;
	while (skickade - klara < KO)
	{
		int i = (int)(skickade % NBUF);
		SndCommand c;
		ExtSoundHeader *h = &hdr[i];
		ljud_mixa(pcm[i], RAMAR);
		memset(h, 0, sizeof(*h));
		h->samplePtr = (Ptr)pcm[i];
		h->numChannels = 2;
		h->sampleRate = rate22050hz;
		h->encode = extSH;
		h->baseFrequency = kMiddleC;
		h->numFrames = RAMAR;
		h->sampleSize = 16;
		c.cmd = bufferCmd; c.param1 = 0; c.param2 = (long)h;
		if (SndDoCommand(kanal, &c, true) != noErr) return;
		c.cmd = callBackCmd; c.param1 = 0; c.param2 = 0;
		SndDoCommand(kanal, &c, true);
		skickade++;
	}
}
