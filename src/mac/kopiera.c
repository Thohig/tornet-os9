/* Bilden till fönstret via en mellanbild i skärmens färgdjup (kopiera.h). */
#include <Quickdraw.h>
#include <QDOffscreen.h>

#include "kopiera.h"

static GWorldPtr mellan;     /* mellanbilden: skärmens djup, minst lika stor som det som kopieras */
static short mellanDjup, mellanB, mellanH;
static char saknas;          /* mellanbilden gick inte att skapa: kopiera direkt */

/* mellanbilden för en bild som är b x h punkter, i djupet djup; 0 om den inte finns */
static GWorldPtr mellanbild(short djup, short b, short h)
{
	Rect r;
	QDErr fel;
	if (mellan && mellanDjup == djup && mellanB >= b && mellanH >= h) return mellan;
	if (saknas && mellanDjup == djup) return 0;
	if (mellan) { DisposeGWorld(mellan); mellan = 0; }
	SetRect(&r, 0, 0, b, h);
	fel = NewGWorld(&mellan, djup, &r, NULL, NULL, 0);
	if (fel != noErr) fel = NewGWorld(&mellan, djup, &r, NULL, NULL, useTempMem);
	mellanDjup = djup;
	if (fel != noErr) { mellan = 0; saknas = 1; return 0; }
	saknas = 0; mellanB = b; mellanH = h;
	return mellan;
}

void kopiera_till_fonstret(PixMapHandle bild, const Rect *src, WindowPtr win, const Rect *dst)
{
	PixMapHandle skarm = ((CGrafPtr)win)->portPixMap;
	short djup = (**skarm).pixelSize, b = src->right - src->left, h = src->bottom - src->top;
	GWorldPtr m = djup != (**bild).pixelSize ? mellanbild(djup, b, h) : 0;
	PixMapHandle pm;
	Rect r;
	CGrafPtr port;
	GDHandle enhet;
	if (!m)
	{
		CopyBits((BitMap *)*bild, &((GrafPtr)win)->portBits, src, dst, srcCopy, NULL);
		return;
	}
	pm = GetGWorldPixMap(m);
	if (!LockPixels(pm))
	{
		CopyBits((BitMap *)*bild, &((GrafPtr)win)->portBits, src, dst, srcCopy, NULL);
		return;
	}
	SetRect(&r, 0, 0, b, h);
	/* (CopyBits mellan två offscreen-bilder: porten sätts till mellanbilden, och tillbaka till fönstret med
	 * den riktiga skärmenheten, som SetGWorld kräver) */
	GetGWorld(&port, &enhet);
	SetGWorld(m, NULL);
	{
		RGBColor svart = { 0, 0, 0 }, vit = { 0xFFFF, 0xFFFF, 0xFFFF };   /* (annars färgar CopyBits bilden) */
		RGBForeColor(&svart);
		RGBBackColor(&vit);
	}
	CopyBits((BitMap *)*bild, (BitMap *)*pm, src, &r, srcCopy, NULL);
	SetGWorld(port, enhet);
	CopyBits((BitMap *)*pm, &((GrafPtr)win)->portBits, &r, dst, srcCopy, NULL);
	UnlockPixels(pm);
}
