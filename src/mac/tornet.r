#include "Menus.r"
#include "Processes.r"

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

/* bilden i 16 bitar (552x1164) tar ungefär 1,3 MB */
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
	6144 * 1024,
	3072 * 1024
};
