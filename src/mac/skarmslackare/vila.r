/* Resurserna till Tornet vila (vila.c): SIZE (docs/skarmslackare.md). */
#include "Processes.r"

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
