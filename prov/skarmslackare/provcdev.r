/* Kontrollpanelen ProvCdev: 'cdev' som accelererad PowerPC-resurs, plus det som MoreToolbox kap. 8 kräver. */
#include "MixedMode.r"
#include "Dialogs.r"

type 'cdev' as 'rdes';

resource 'cdev' (-4064) {
	0x000FEAB0,                 /* uppControlPanelDefProcInfo i Processes.h */
	$$Read("ProvCdev.pef")
};

/* soft $FFFF, hard $0000: kör på alla datorer */
data 'mach' (-4064) { $"FFFF 0000" };

/* en rektangel, 0,0 – 80,320 */
data 'nrct' (-4064) { $"0001 0000 0000 0050 0140" };

resource 'DITL' (-4064) {
	{
		{ 12, 12, 32, 308 }, StaticText { disabled, "ProvCdev: v\0x8Antar p\0x8C initDev" },
		{ 40, 12, 58, 308 }, CheckBox { enabled, "Klicka h\0x8Ar (hitDev)" }
	}
};
