/* Resurserna till Tornet vila (vila.c): SIZE, och MDim-flaggorna som MacDim läser (docs/skarmslackare.md). */
#include "Processes.r"

/* MacDims flaggor (ResEdit-mallen TMPL "MDim" i MacDims moduler): tre reservbyte, sedan från högsta biten
 * tre reserverade, Inhibit Drawing, Only PowerPC, Runtime Prefs, Forbid Dimming combined with program, Have Prefs.
 * 0x18 = Inhibit Drawing (MacDim ritar inte ovanpå) och Only PowerPC. */
data 'MDim' (400) {
	$"0000 0018"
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
