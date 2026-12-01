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
