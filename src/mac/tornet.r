#include "Menus.r"
#include "Processes.r"
#include "Finder.r"

/* Programikonen: ICN#, icl8 och de andra i id 128 ritas av tools/ikon.py (src/mac/ikon.r). */
data 'TrnT' (0, "Owner resource") {
	$"0654 6F72 6E65 74"                                  /* "Tornet" */
};

resource 'FREF' (128) { 'APPL', 0, "" };

resource 'BNDL' (128) {
	'TrnT', 0,
	{
		'ICN#', { 0, 128 },
		'FREF', { 0, 128 }
	}
};

resource 'MBAR' (128) { { 128, 129, 130 } };

resource 'MENU' (128) {
	128, textMenuProc, allEnabled, enabled, apple,
	{ "Om Tornet...", noIcon, noKey, noMark, plain;
	  "-", noIcon, noKey, noMark, plain }
};

resource 'MENU' (129) {
	129, textMenuProc, allEnabled, enabled, "Arkiv",
	{ "Avsluta", noIcon, "Q", noMark, plain }
};

resource 'MENU' (130) {
	130, textMenuProc, allEnabled, enabled, "Visa",
	{ "Liten (1x)", noIcon, "1", noMark, plain;
	  "Stor (2x)", noIcon, "2", noMark, plain }
};

/* två bilder i 16 bitar (552x1164) tar ungefär 2,6 MB, simuleringen drygt 1 MB */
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
	8192 * 1024,
	6144 * 1024
};
