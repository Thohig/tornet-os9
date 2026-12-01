#include "Menus.r"
#include "Processes.r"

resource 'MBAR' (128) { { 128, 129 } };

resource 'MENU' (128) {
	128, textMenuProc, allEnabled, enabled, apple,
	{ "Om Tornet...", noIcon, noKey, noMark, plain;
	  "-", noIcon, noKey, noMark, plain }
};

resource 'MENU' (129) {
	129, textMenuProc, allEnabled, enabled, "Arkiv",
	{ "Avsluta", noIcon, "Q", noMark, plain }
};

/* bilden i 16 bitar (800x540) tar ungefär 850 kB */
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
	4096 * 1024,
	2048 * 1024
};
