# Tornet som skärmsläckare

Tornet kan visa skyskrapan på hela skärmen när datorn har stått orörd en stund, med regissören (`src/regi.c`) som
klipper mellan det sevärda, som i JS-versionens biografläge. Mac OS 9 har ingen egen skärmsläckare, så den består av
tre små program. Hur man installerar den står i README under *Som skärmsläckare*. Det här dokumentet beskriver hur
den är byggd, vad som är provat och vad som valdes bort.

Skrivet 2026-12-02. Det som inte är provat står som obekräftat.

## Delarna

| Program | Filer (`src/mac/skarmslackare/`) | Typ / skapare | Var det ligger | Minne |
|---|---|---|---|---|
| **Tornet vakt** | `vakt.c`, `vakt.r` | `appe` / `TrnW` | Systemmappen: Tillägg | 322 kB |
| **Tornet skärmsläckare** (inställningarna) | `vaktpanel.c`, `vaktpanel.r` | `APPC` / `TrnP` | Systemmappen: Kontrollpaneler | 630 kB när den är öppen |
| **Tornet vila** | `vila.c`, `vila.r` | `APPL` / `TrnV` | var som helst | 8 MB när den visas |

`vaktprefs.c` och `vaktprefs.h` delas av vakten och panelen. `las-mig.txt` är *Läs mig* på skivavbilden.

**Tornet vila** byggs av samma kärna, ritning och regissör som Tornet, men har ett tunnare skal än `main.c`. Den visar
hela skärmen utan menyrad, panel och markör, och regissören har alltid kameran. Dygnet spolas fram till ett slumpat
klockslag mellan 8 och 18, i högst två sekunder. På en skärm som är minst 994 punkter bred blir skalan 2, och då skärs
bilden till höger (512 av 552 punkter på 1024). På mindre skärmar blir skalan 1, med svarta kanter. Programmet
avslutar sig vid Apple-händelsen `quit`, ett musklick, en tangent, när musen flyttas mer än 6 punkter, och när en
annan process tar över. Klick och tangenter under första sekunden räknas inte, så att dubbelklicket som startade
programmet inte avslutar det. Det finns inget ljud. Loggen är *Tornet vila log*.

**Tornet vakt** är ett bakgrundsprogram utan fönster. Var tionde tick läser den musens läge (`LMGetMouseLocation`),
tangentbordet (`GetKeys`) och musknappen, och frågar Power Manager (`GetLastActivity(UsrActivity)`, PowerMgrLib).
Den startar Tornet vila med `LaunchApplication`:

- när ingen aktivitet har märkts på väntetiden,
- genast när musen har legat en sekund i ett hörn satt till *Starta nu*. När Tornet vila har slutat måste musen först
  lämna hörnet.

Den startar däremot inte när musen ligger i ett hörn satt till *Aldrig*, när menyraden är dold (helskärmsspel och
film), eller när ett program i undantagslistan kör (förval QuickTime Player, `TVOD`).

Tornet vila letas upp bredvid vakten (*Tornet vila* eller *TornetVila*), och annars genom skrivbordsdatabasen
(`PBDTGetAPPL` för `TrnV`). Databasen kan ha kvar poster för program som har tagits bort, så vakten går igenom dem tills
den hittar en fil som finns. Märker vakten aktivitet när Tornet vila har kört i minst två sekunder, och den inte har
avslutat sig själv två sekunder senare, skickar vakten `aevt`/`quit` som reservavslut. Loggen är *Tornet vakt log*.

**Dimningen** sköts också av vakten, med DrawSprocket: `DSpContext_FadeGamma(NULL, procent, NULL)` på alla skärmar.
När väntetiden har gått tonar vakten ner skärmen under två sekunder till den valda mörkerhalten.
- *Före Tornet*: skärmen är mörk i tio sekunder, tonas upp, och sedan startar Tornet vila.
- *I stället för Tornet*: skärmen förblir mörk.

Aktivitet tonar upp skärmen genast. Ett *Starta nu*-hörn startar Tornet vila utan dimning. Vakten tonar alltid upp
skärmen när den avslutas. Om DrawSprocket saknas går vakten utan dimning.

**Tornet skärmsläckare** är ett vanligt program av typen `APPC`, som de flesta av Mac OS 9:s egna kontrollpaneler (24
av 33 i UTM, Energy Saver och Monitors inräknade). Den har ett fönster med Appearance-tema:
- väntetiden: 1, 2, 5, 10, 15 eller 30 minuter, eller aldrig,
- de fyra hörnen, vart och ett satt till inget, *Starta nu* eller *Aldrig*,
- dimningen: av, före Tornet eller i stället för Tornet, och mörkerhalten,
- en statusrad som säger om vakten går,
- knapparna *Starta vakten* och *Prova*.

Varje ändring sparas genast, och vakten får Apple-händelsen `TrnW`/`prfs` så att den läser om filen. *Prova* skickar
`TrnW`/`prov`, och då startar vakten Tornet vila. Går vakten inte startar panelen Tornet vila själv. `RegisterAppearanceClient`
måste anropas före `InitMenus`, annars ritas Apple-menyn inte. Hörnens etiketter är egna textrutor, eftersom
Appearance kortade popupmenyernas titlar.

**Inställningarna** ligger i *Tornet vakt prefs* i Preferences, som resursen `'TvPr'` 128 (`VaktPrefs` i
`vaktprefs.h`). Strukturen börjar med ett versionsnummer, så att den kan växa. `tools/vaktprefs.py` skriver samma
format som MacBinary, för prov utan panelen.

**Utgåvan:** `tools/paketera.sh` gör `Tornet-skarmslackare-<version>.dsk` (Disk Copy 4.2, 1440 kB) med de tre
programmen under sina svenska namn och *Läs mig*. Den gör också en BinHex-fil per program. Skärmsläckaren får en egen
avbild, eftersom Tornet (1,45 MB) och Tornet vila (1,15 MB) inte får plats på samma.

## Provat i UTM (Mac OS 9.2.1, 800 × 600)

- **Tornet vila:** 29 bilder/s, ritningen 8,6 ms och simuleringen 0,1 ms per bild, skala 1 med svarta kanter. Den
  avslutades av musen, en tangent, `quit` och en annan process, och menyraden och markören kom tillbaka varje gång.
- **Installationen från skivavbilden, så som en användare gör den:** Disk Copy monterade den. Finder frågade "Put
  'Tornet vakt' into the Extensions folder?" och samma sak för panelen och Kontrollpaneler, så både `appe` och `APPC`
  hamnar rätt när de dras till Systemmappen. Efter omstart startade vakten från Tillägg. Den hittade Tornet vila i
  Program genom skrivbordsdatabasen, efter rättelsen för gamla poster.
- **Vakten:** väntetiden, båda sorters hörn och undantaget för QuickTime Player ("startar inte (väntetiden):
  QuickTime Player kör") fungerade. Power Manager svarar i UTM (`gestaltPowerMgrAttr` 0x1f, version 0x251) med tiden
  i ticks på samma skala som `TickCount`. Den märker däremot inte de musflyttningar som testbänken gör med
  `CursorDeviceMoveTo`, och därför läser vakten musen själv också.
- **Panelen:** sparade ändringar som vakten läste direkt, *Starta vakten* startade vakten som `appe`, och *Prova*
  fungerade.
- **Dimningen syns inte i UTM.** Vakten gjorde rätt enligt loggen (`DrawSprocket: 0`, `dimmar till 30 %`), men
  skärmen ändrades inte. Användaren tittade en hel minut. Troligen ignorerar UTM:s skärmdrivrutin gammatabellen.
  Att läsa gammatabellen direkt från drivrutinen (`Status` med `cscGetGamma`) fick UTM att hänga sig två gånger.
- **En omstart hängde sig** första gången vakten och Tornet vila låg i Tillägg. Vakten hann inte skriva något i
  loggen. De fyra omstarterna efter det gick bra, så orsaken är okänd.

Ett `appe` går inte att öppna från Finder ("place the file in the Extensions folder and then restart"), och inte med
testbänkens `open` heller. Vakten startar vid uppstart eller med *Starta vakten*. För prov utan omstart kan vakten
skickas med typen `APPL`.

## Kvar

- **Provat på en riktig Mac 2026-12-02** (`docs/steg7.md`): kontrollpanelen, vakten som APPL med *Prova*, Power Manager
  och Tornet vila i helskärm med skala 2 (11,2 bilder/s, en tangent avslutar).
- **Kvar på en riktig Mac:** dimningen, som någon måste se med egna ögon (fungerar den inte där heller får
  den göras med ett halvgenomskinligt svart fönster eller tas bort), vakten som tillägg efter en omstart, väntetiden och
  hörnen med riktig mus, och om Energy Saver släcker skärmen medan Tornet vila går.
- **Inte provat:** undantaget för dold menyrad, reservavslutet när Tornet vila inte avslutar sig själv, och
  BinHex-filerna.

## Vad som valdes bort, och varför

- **Apples egen skärmsläckare** finns inte. Av de 33 kontrollpanelerna i Mac OS 9.2.1 i UTM är Energy Saver den
  enda som rör skärmen, och den kan bara släcka den
  ([O'Reilly, *Mac OS 9*, Energy Saver](https://www.oreilly.com/library/view/mac-os-9/0201700042/0201700042_ch14lev1sec6.html)).
- **After Dark-modul.** En modul är en kodresurs `'ADgm'` som motorn anropar med Initialize, Blank, DrawFrame och
  Close. Den får tid bara vid tomgång, och motorn ger den 30 kB om den inte begär mer med `'sysz'`
  ([smfr.org, After Dark 3.0 SDK](https://smfr.org/computing/archaic/afterdark/adprog/)). Motorn kraschar på Mac OS
  9.1 och senare, och det som går är versioner som användare har lappat
  ([After Dark for OS 9](https://www.macintoshrepository.org/1859-after-dark-for-os-9),
  [4.94 Collection](https://www.macintoshrepository.org/84473-after-dark-4-94-collection)). Retro68 kan bygga en
  PowerPC-kodresurs som `Samples/WDEF`, men det är inte belagt att den lappade motorn laddar en sådan, med Tornets
  globala variabler och omkring 4 MB.
- **DarkSide of the Mac** ([gryphel.com](https://gryphel.com/c/sw/sysutils/darkside)) ska köra After Dark-moduler.
  Dess eget modulformat gick inte att hitta beskrivet.
- **MacDim** (Ibrium HB, 2.2.1 från 1999, freeware) är en kontrollpanel med INIT som startar vanliga program som
  moduler och avslutar dem med `aevt`/`quit`. Den provades i UTM men startade ingenting på tre och en halv minut,
  och panelen ritades med fel. Användaren valde bort den. Dess licens ("MacDim is FREEWARE! … Copyright © 1996-99
  Ibrium HB. All rights reserved.") tillåter att oförändrade kopior sprids, men den ska inte ligga i repot.
- **En kontrollpanel med INIT, som MacDim.** En `cdev` i PowerPC-kod fungerar som accelererad resurs. Det visade ett
  prov i UTM, med `type 'cdev' as 'rdes'` och ProcInfo `0x000FEAB0`. En INIT i PowerPC är däremot obeprövad
  (Retro68:s `Samples/SystemExtension`: "PowerPC is not currently supported here"), och en INIT som kraschar vid
  start går inte att rätta över ssh. De program som finns ger samma sak utan den risken.
- **Moduler** (flera skärmsläckare att välja mellan, i MacDims anda). De valdes bort: Tornet är den enda, och
  ingen väntas skriva fler. Vakten startar redan ett vanligt program, så det går att lägga till senare utan att
  något ändras. Om skärmsläckaren någon gång ska visa annat än Tornet hör den troligen hemma i ett eget repo.
