/* Inställningspanelen för skärmsläckaren (vaktpanel.c): ett program av typen 'APPC' i Kontrollpaneler.
 * Texterna är Mac Roman: \$8A = ä, \$9A = ö, \$8C = å, \$80 = Ä. */
#include "Processes.r"
#include "Menus.r"
#include "Dialogs.r"
#include "Controls.r"

resource 'MBAR' (128) { { 128, 129 } };

resource 'MENU' (128) {
	128, textMenuProc, allEnabled, enabled, apple,
	{ "Om Tornet sk\$8Armsl\$8Ackare\$C9", noIcon, noKey, noMark, plain;
	  "-", noIcon, noKey, noMark, plain }
};

resource 'MENU' (129) {
	129, textMenuProc, allEnabled, enabled, "Arkiv",
	{ "St\$8Ang", noIcon, "W", noMark, plain;
	  "Avsluta", noIcon, "Q", noMark, plain }
};

/* popupmenyerna */
resource 'MENU' (200) {
	200, textMenuProc, allEnabled, enabled, "",
	{ "1 minut", noIcon, noKey, noMark, plain;
	  "2 minuter", noIcon, noKey, noMark, plain;
	  "5 minuter", noIcon, noKey, noMark, plain;
	  "10 minuter", noIcon, noKey, noMark, plain;
	  "15 minuter", noIcon, noKey, noMark, plain;
	  "30 minuter", noIcon, noKey, noMark, plain;
	  "Aldrig", noIcon, noKey, noMark, plain }
};

resource 'MENU' (201) {
	201, textMenuProc, allEnabled, enabled, "",
	{ "Inget", noIcon, noKey, noMark, plain;
	  "Starta nu", noIcon, noKey, noMark, plain;
	  "Aldrig", noIcon, noKey, noMark, plain }
};

resource 'MENU' (202) {
	202, textMenuProc, allEnabled, enabled, "",
	{ "Av", noIcon, noKey, noMark, plain;
	  "F\$9Are Tornet", noIcon, noKey, noMark, plain;
	  "I st\$8Allet f\$9Ar Tornet", noIcon, noKey, noMark, plain }
};

resource 'MENU' (203) {
	203, textMenuProc, allEnabled, enabled, "",
	{ "10 %", noIcon, noKey, noMark, plain;
	  "20 %", noIcon, noKey, noMark, plain;
	  "30 %", noIcon, noKey, noMark, plain;
	  "40 %", noIcon, noKey, noMark, plain;
	  "50 %", noIcon, noKey, noMark, plain;
	  "60 %", noIcon, noKey, noMark, plain;
	  "70 %", noIcon, noKey, noMark, plain;
	  "80 %", noIcon, noKey, noMark, plain;
	  "90 %", noIcon, noKey, noMark, plain }
};

/* popupknapparna: värdet är titelns stil, max titelns bredd, min menyns id, procID popupMenuCDEFproc + popupFixedWidth */
resource 'CNTL' (128) { { 16, 20, 36, 300 }, 0, visible, 150, 200, 1009, 0, "Starta Tornet efter:" };
/* hörnen: popupmenyer utan titel, med etiketterna som egna textrutor (Appearance kortade titlarna) */
resource 'CNTL' (129) { { 72, 116, 92, 205 }, 0, visible, 0, 201, 1009, 0, "" };
resource 'CNTL' (130) { { 72, 311, 92, 400 }, 0, visible, 0, 201, 1009, 0, "" };
resource 'CNTL' (131) { { 98, 116, 118, 205 }, 0, visible, 0, 201, 1009, 0, "" };
resource 'CNTL' (132) { { 98, 311, 118, 400 }, 0, visible, 0, 201, 1009, 0, "" };
resource 'CNTL' (133) { { 140, 20, 160, 260 }, 0, visible, 70, 202, 1009, 0, "Dimning:" };
resource 'CNTL' (134) { { 140, 270, 160, 400 }, 0, visible, 55, 203, 1009, 0, "M\$9Arker:" };

/* rutornas nummer används i vaktpanel.c */
resource 'DITL' (128) {
	{
		{ 222, 300, 242, 400 }, Button { enabled, "Prova" };
		{ 222, 150, 242, 290 }, Button { enabled, "Starta vakten" };
		{ 16, 20, 36, 300 }, Control { enabled, 128 };
		{ 50, 20, 66, 400 }, StaticText { disabled, "Heta h\$9Arn (musen i ett h\$9Arn av sk\$8Armen)" };
		{ 72, 116, 92, 205 }, Control { enabled, 129 };
		{ 72, 311, 92, 400 }, Control { enabled, 130 };
		{ 98, 116, 118, 205 }, Control { enabled, 131 };
		{ 98, 311, 118, 400 }, Control { enabled, 132 };
		{ 140, 20, 160, 260 }, Control { enabled, 133 };
		{ 140, 270, 160, 400 }, Control { enabled, 134 };
		{ 200, 20, 216, 140 }, StaticText { disabled, "" };
		{ 166, 20, 196, 400 }, StaticText { disabled, "\$80ndringar g\$8Aller direkt. Vakten startar av sig sj\$8Alv vid start om den ligger i Till\$8Agg." };
		{ 75, 20, 91, 114 }, StaticText { disabled, "Uppe v\$8Anster:" };
		{ 75, 215, 91, 309 }, StaticText { disabled, "Uppe h\$9Ager:" };
		{ 101, 20, 117, 114 }, StaticText { disabled, "Nere v\$8Anster:" };
		{ 101, 215, 117, 309 }, StaticText { disabled, "Nere h\$9Ager:" }
	}
};

resource 'DLOG' (128) {
	{ 60, 40, 314, 460 }, noGrowDocProc, invisible, goAway, 0, 128, "Tornet sk\$8Armsl\$8Ackare", centerMainScreen
};

/* Appearance: temats bakgrund och kontroller */
resource 'dlgx' (128) { versionZero { 7 } };

resource 'SIZE' (-1) {
	reserved,
	acceptSuspendResumeEvents,
	reserved,
	canBackground,
	doesActivateOnFGSwitch,
	backgroundAndForeground,
	dontGetFrontClicks,
	ignoreChildDiedEvents,
	is32BitCompatible,
	isHighLevelEventAware,
	onlyLocalHLEvents,
	notStationeryAware,
	dontUseTextEditServices,
	reserved,
	reserved,
	reserved,
	512 * 1024,
	384 * 1024
};
