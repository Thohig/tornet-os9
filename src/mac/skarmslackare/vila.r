/* Resurserna till Tornet vila (vila.c): SIZE och ikonen (docs/skarmslackare.md). */
#include "Processes.r"
#include "Finder.r"

/* Ikonen är tornets (ICN#, icl8 och de andra i id 128 i src/mac/ikon.r), med BNDL för skaparen TrnV. */
data 'TrnV' (0, "Owner resource") {
	$"0B54 6F72 6E65 7420 7669 6C61"                      /* "Tornet vila" */
};

resource 'FREF' (128) { 'APPL', 0, "" };

resource 'BNDL' (128) {
	'TrnV', 0,
	{
		'ICN#', { 0, 128 },
		'FREF', { 0, 128 }
	}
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
