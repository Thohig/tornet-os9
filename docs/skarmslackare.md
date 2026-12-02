# Tornet som skärmsläckare i Mac OS 9

Utredning 2026-12-02. Frågan är om Tornet kan bli en skärmsläckare som visar spelet i biografläge med regissören:
bara bilden, ingen panel, och `src/regi.c` klipper mellan det sevärda. Ingen kod är skriven och inget är provat i
UTM eller på G4:an. Det som är belagt har en källa. Det som inte är belagt står som obekräftat.

## Kort svar

Ja, men inte i första hand som en After Dark-modul. Den säkraste vägen är ett eget litet program, **Tornet vila**.
Det byggs av samma källfiler som Tornet med ett tunnare skal i stället för `src/mac/main.c`. Det som startar
Tornet vila när ingen rört datorn är en egen liten vakt, **Tornet vakt**, ett bakgrundsprogram i Startobjekt.
Båda är byggda och fungerar i UTM (avsnitt 5). MacDim provades först men startade inget i UTM och valdes bort.
Proven på G4:an återstår.

## 1. Vilka vägar finns i Mac OS 9.2?

### Apples egen skärmsläckare

Mac OS 9 har ingen egen skärmsläckare från Apple. Testbänkens `ext list` i UTM (Mac OS 9.2.1, 2026-12-02) visar
33 kontrollpaneler, bland annat Appearance, Energy Saver och Monitors, men ingen skärmsläckare. Inget tillägg
heller är en skärmsläckare.

- Energy Saver i Mac OS 9 styr bara när dator, bildskärm och hårddisk ska vila
  ([O'Reilly, *Mac OS 9: Visual QuickStart*, Energy Saver](https://www.oreilly.com/library/view/mac-os-9/0201700042/0201700042_ch14lev1sec6.html)).
  Den släcker skärmen men visar ingen bild.
- Skärmsläckare var tredjepartsprogram, till exempel After Dark, Sleeper, Basic Black, MacDim och DarkSide
  ([MacDim](https://www.macintoshrepository.org/6522-macdim-with-modules),
  [DarkSide](https://www.macintoshrepository.org/801-darkside-of-the-mac)).
- Apples egen skärmsläckarpanel kom med Mac OS X Public Beta, enligt en sökträff som jag inte har kunnat läsa i sin
  helhet (apple.fandom.com svarar 402).

Det som finns i UTM är vad installationen där innehåller. En fullständig installation från skivan har inte gåtts
igenom, men ingen av källorna nämner någon skärmsläckare från Apple före Mac OS X.

### After Dark-moduler

Formatet kommer från dokumentationen till After Dark 3.0 SDK
([smfr.org: Programming After Dark modules](https://smfr.org/computing/archaic/afterdark/adprog/)):

- En modul är en kodresurs av typen `'ADgm'` i en fil med typen `'ADgm'` och skaparen `'ADrk'`
  ([adstart](https://smfr.org/computing/archaic/afterdark/adprog/adstart.html),
  [admain](https://smfr.org/computing/archaic/afterdark/adprog/admain.html)).
- Ingången är `main(Handle *storage, RgnHandle blankRgn, short message, GMParamBlockPtr params)`. Meddelandena
  är Initialize, Close, Blank, DrawFrame, ModuleSelected och About, och från 8 och uppåt knappmeddelanden
  ([GMTypes.h](https://smfr.org/computing/archaic/afterdark/adprog/GMTypes_h.html),
  [adadvanced](https://smfr.org/computing/archaic/afterdark/adprog/adadvanced.html)).
  Numren ändrades i After Dark 4, så konstanterna från 3.0 stämmer inte där
  ([sökträff om AD4](https://github.com/starrlord/longafterdark)).
- Modulen får tid bara när den får DrawFrame, och det sker "only at idle times". Hur ofta beror på hur mycket
  systemet har att göra. Själva motorn sköter väckningen, och modulen ska avsluta snabbt
  ([adadvanced](https://smfr.org/computing/archaic/afterdark/adprog/adadvanced.html)).
- Motorn reserverar 30 kB åt modulerna. En modul som behöver mer ber om det med en `'sysz'`-resurs
  ([adresources](https://smfr.org/computing/archaic/afterdark/adprog/adresources.html)).
  Modulen ritar direkt på skärmen och inte i något fönster, och Window Manager avråds från
  ([admain](https://smfr.org/computing/archaic/afterdark/adprog/admain.html)). Allt tillstånd ska ligga i
  `storage`-handtaget, eftersom en kodresurs ofta inte kan ha globala variabler.
- Dokumentationen säger inget om PowerPC.

After Dark på Mac OS 9 fungerar inte som det kom från Berkeley Systems. Motorn kraschar redan vid starten på 9.1
och senare, eftersom dess dekomprimerare skriver sönder minnet. Det finns lappade versioner från användare: en
lappad 4.0 och *After Dark 4.94 Collection* (FAT, för 9.2.2) av Matthew Pierce
([After Dark for OS 9](https://www.macintoshrepository.org/1859-after-dark-for-os-9),
[After Dark 4.94](https://www.macintoshrepository.org/84473-after-dark-4-94-collection),
[callapple.org, mars 2025](https://www.callapple.org/modern-apple-computing/macintosh/afterdark-fans-rejoice-afterdark-on-macos-9-2-2/)).

**Kan Retro68 bygga en sådan modul för PowerPC?** Delvis. Retro68 bygger PowerPC-kodresurser som "accelererade
resurser": en `RoutineDescriptor` följd av ett PEF-fragment, med typen `'rdes'` i Rez. Exemplet `Samples/WDEF`
(`wdefppc.r`) gör just det. Mixed Mode Manager gör att en sådan resurs kan anropas från 68k-kod som om den vore
68k ([Inside Macintosh: PowerPC System Software, Mixed Mode Manager](https://developer.apple.com/library/archive/documentation/mac/pdf/PPC_System_Software/Mixed_Mode_Mgr.pdf)).
Då borde After Dark-motorn kunna anropa en `'ADgm'` byggd på det sättet. **Obekräftat:**

- att den lappade motorn faktiskt anropar `'ADgm'` på ett sätt som Mixed Mode klarar,
- att en accelererad resurs med hela simuleringens globala variabler (`S`, regissören, ritningen) går att ladda och
  får sitt dataavsnitt uppsatt,
- att motorn ger modulen de ungefär 4 MB som två GWorlds och simuleringen kräver. Det blir i så fall genom
  `'sysz'` i systemhögen eller motorns hög, inte i en egen programpartition.

Tornet kör simuleringen med fast tidssteg och vill ha en bildruta 30 gånger i sekunden. Det passar illa med
DrawFrame som kommer "vid tomgång" så ofta motorn hinner. Ljudet passar inte heller, eftersom modulen bara får
motorns `sndChannel` med sampledSynth
([adparams](https://smfr.org/computing/archaic/afterdark/adprog/adparams.html)).

### Darkside of the Mac

DarkSide av Tom Dowdy är en skärmsläckare som är byggd som ett program. 4.2 från 1994 är gratis för
icke-kommersiellt bruk, och 5.0.6 från 1999 (FAT, för System 6 till Mac OS 9.2) är shareware
([gryphel.com](https://gryphel.com/c/sw/sysutils/darkside),
[Macintosh Repository](https://www.macintoshrepository.org/801-darkside-of-the-mac)).
Den ska kunna köra After Dark-moduler. Formatet för DarkSides egna moduler har jag inte kunnat läsa: skärmsläckar-FAQ:n
med avsnittet "Writing DarkSide modules" svarar 403. DarkSide ger alltså samma begränsningar som After Dark, plus
ett okänt format, och är inte värt att gå vidare med.

### MacDim

MacDim från Ibrium HB (1996–2000, senast 2.2.1) är en kontrollpanel som är freeware och kräver System 7 eller
senare med Color QuickDraw ([Internet Archive, Tucows-kopian](https://archive.org/details/tucows_204460_MacDim),
[Applefritter, 2.2.1Fr](https://www.applefritter.com/node/11339)).

- Den tar nästan inget minne, eftersom den startar modulerna som egna program i stället för att hålla dem i minnet
  ([Macintosh Repository](https://www.macintoshrepository.org/6522-macdim-with-modules)). Modulerna beskrivs som
  fristående PPC-program som kan tala med kontrollpanelen, enligt sökträffar om Molecules och ChaosZoom
  (info-mac.org svarar 403, så sidorna har jag inte kunnat läsa).
- Den kan också starta **andra program** när datorn står orörd: MacDim "supports … launching of MacDim modules and
  other programs" ([Internet Archive](https://archive.org/details/tucows_204460_MacDim)). Från 2.2.1 slås det på av
  sig självt när en modul läggs till ([Applefritter](https://www.applefritter.com/node/11339)).
- Ingen beskrivning av modulgränssnittet finns på nätet, och inget utvecklarpaket heller. Arkiven pekar på
  dokumentationen i MacDim-arkivet och på ibrium.se, som bara finns kvar i Wayback Machine. Därifrån har jag inte
  kunnat hämta något.
- Att MacDim kör After Dark-moduler säger både MacDim och en läsare 2002. Två läsare 2004 fick det inte att
  fungera ([ATPM 7.10, läsarkommentarer](http://www.atpm.com/7.10/roundup.shtml)).

Arkivet `MacDim_2.2.1_and_Modules.sit` (1,2 MB, StuffIt 5, hämtat 2026-12-02) visar hur det ser ut: MacDim själv
är en kontrollpanel (typ `cdev`, skapare `MDim`), och alla elva modulerna (Blackout, ChaosZoom, Coral, Fireballs,
Flame, Henon, LangtonAnts, Molecules, PixelGallery, ShadeCluster och Tunnelvision) är vanliga program med typen
`APPL` i mappen MacDim Modules. Arkivet är uppackat med `unar`, och det här står i dokumentationen och resurserna:

- `Read Me!` (MacDim 2.2.1, 23 december 1999): "MacDim is FREEWARE!" Den kan starta "A MacDim module or almost any
  other program or file". Från 2.2: "Now quits programs better". Från 1.0 stöder den After Darks Gestalt-väljare
  `SAVR` och `SAVC`. Om programmering står bara: "Get the MacDim-module developer kit from the web."
- `About the modules`: "A MacDim module is a program that can interact with MacDim … MacDim is capable of quitting
  the modules". Och: "The modules are launched with an Apple Event by the Finder. The modules contain a MDim
  resource with some info for MacDim." Mer finns på `www.ibrium.se/macdim/modules/developer_info.html`, som bara
  finns kvar i Wayback Machine och inte är läst.
- Resurserna i MacDim (kod och kontrollpanel): den ber Finder starta modulen (`MACS`/`FNDR`), och den skickar
  `aevt`/`quit` till modulen när man väcker skärmen. Inställningarna har "Quit module when leaving screensaver",
  "Wake the screen by moving the mouse" och "… by pressing the mouse button". Den registrerar Gestalt-väljarna
  `MDim` och `SAVR`.
- Modulerna: alla utom Blackout är PowerPC-program (`cfrg` med `pwpc`). Var och en har en egen skapare (`MDt0`,
  `MDm1` …), en `'MDim' 400` på fyra byte och en `'MDim' 999` på 1 138 byte.
- **`'MDim' 400`** beskrivs av ResEdit-mallen `TMPL` 128 "MDim" i ChaosZoom och flera andra moduler. Den består av
  tre reservbyte och sedan en byte med flaggor, från högsta biten: tre reserverade, *Inhibit Drawing*, *Only PowerPC*,
  *Runtime Prefs*, *Forbid Dimming combined with program* och *Have Prefs*. Modulerna har 0x15 (Blackout,
  PixelGallery), 0x17 (Coral, Fireballs m.fl.) eller 0x1F (ChaosZoom, Molecules, Tunnelvision). Alla har alltså
  *Inhibit Drawing* och *Runtime Prefs*. För Tornet vila vore det rimliga *Inhibit Drawing* och *Only PowerPC*
  (0x18), och *Forbid Dimming* om MacDim inte ska dimma samtidigt. Vad varje flagga gör i MacDim är inte beskrivet
  någonstans, så det här är tolkat utifrån namnen.
- **`'MDim' 999`** är en 68k-kodresurs, byte för byte likadan i alla elva modulerna. Avkodad för hand (det finns
  ingen 68k-disassemblerare här): huvudet är det vanliga för en kodresurs från THINK C eller CodeWarrior (`BRA`,
  plats för typ och id med `XXXX`, sedan uppsättning av A4 för globala variabler med `StripAddress`). `main` tar ett
  meddelande (short) och en parameter (long) och väljer gren på meddelandet (bland annat 2 och 10). Den använder
  `HLock`, `HUnlock`, `BlockMove`, `DisposeHandle`, `Control` och `Status`. Det är troligen MacDim som laddar den ur
  modulfilen och anropar den, till exempel för inställningarna, och den kommer troligen från utvecklarpaketet. Det
  är Ibriums kod, så den kan inte kopieras in i Tornet utan vidare.

Utvecklarpaketet finns inte i Info-Mac-arkivet (`app/ss`, `dev`, `dev/src` och `dev/lib` är genomsökta). Där finns
däremot **iDim 1.0** (Vincent Jalby, 2000, freeware, `app/ss/idim-10.hqx`, 600 kB), "an application which can be
used as a ScreenSaver Module, with MacDim or such utilities". Den är hämtad och uppackad (2026-12-02):

- iDim är ett vanligt PowerPC-program (typ `APPL`, skapare `iDim`) byggt med REALbasic 2. Resurserna är `ALRT`,
  `BNDL`, `DITL`, `FREF`, `ICN#`, `LDEF`, `PICT`, `PLPC`, `SIZE`, `STR#`, `cfrg`, `crsr`, `iDim`, ikonerna,
  `scpt` och `vers`, men **ingen `'MDim'`-resurs**.
- Enligt dess Read-Me visar den bilder på svart skärm, söver datorn efter en timme och är "tested on an iMac DV with
  MacOS 9". Om hur den startas: "iDim requires a screensaver (like MacDim) to launch it!" och "It should be launched
  by a ScreenSaver (like MacDim) which can use application modules." Inställningarna öppnas om programmet startas
  med kommandotangenten nedtryckt.

Ett vanligt program utan `'MDim'`-resurser har alltså fungerat som modul i MacDim, enligt den som gjorde det.
Resurserna behövs bara för MacDims extra funktioner (flaggorna ovan).

Det betyder att **MacDim kan ersätta vakten** i väg A: Tornet vila läggs in i MacDims programlista, och MacDim
startar den efter vald tid och avslutar den med `aevt`/`quit` när någon rör musen. Tornet hanterar redan den
händelsen (`ae_avsluta` i `main.c`) och avslutar sig dessutom själv vid mus eller tangent. För att räknas som en
riktig MacDim-modul räcker ett vanligt program, som iDim visar (nedan). Det är inte provat med Tornet i UTM än.

### Andra skärmsläckare för OS 9

Från sidorna på Macintosh Repository (ingen av dem anger licens):

- **Dog's Life** (The Disney Channel, 1996, FAT, Mac OS 7–9.2.2): en kontrollpanel som spelar upp hundscener. Den
  har inga moduler och startar inga andra program
  ([Macintosh Repository](https://www.macintoshrepository.org/2528-dog-s-life-screen-saver)).
- **Setting Sun** (Dair Grant, Purple Shark Software, 2000–2001, PowerPC, Mac OS 8.1 eller senare): "a modern
  application based screen saver, which uses plug-ins", med 3D-plugin, och andra har gjort plugin till den
  (Trinfinity, Terrain Project, QTFloat)
  ([Macintosh Repository](https://www.macintoshrepository.org/2172-setting-sun)). Den är den enda av de tre som
  tar moduler, men pluginformatet har jag inte hittat beskrivet. Upphovsmannens sida, `www.webthing.net/settingsun/`,
  svarade inte när jag försökte (tidsgräns tre gånger).
- **MaxScreenSaver** (Jesse Boley, 2000, version 1.0 och 1.1): sidan saknar beskrivning, så det går inte att säga vad
  den gör ([Macintosh Repository](https://www.macintoshrepository.org/631-maxscreensaver)).

### Ett vanligt program som startas vid inaktivitet

Det här är vägen som går att belägga och bygga med det vi redan har:

- **Märka inaktivitet:** `GetLastActivity` med `UsrActivity` ger tiden i ticks för användarens senaste aktivitet. Den
  finns i PowerMgrLib (`Power.h` i Retro68:s Universal Interfaces), och Retro68 har `libPowerMgrLib.a`.
  **Obekräftat:** att den ger rätt svar på en stationär G4 och i UTM. Om den inte gör det kan vakten själv läsa
  musens läge och `GetKeys` någon gång i sekunden och räkna tiden sedan något ändrades.
- **Vakten:** ett litet program som bara kör i bakgrunden (`SIZE` med `onlyBackground`, filtyp `'appe'`). Det läggs
  i Systemtillägg eller Startobjekt, anropar `WaitNextEvent` med lång sömn, och när ingen rört något på N minuter
  startar det Tornet vila med `LaunchApplication` (`Processes.h`). Retro68 bygger det med `add_application` och en
  egen `SIZE`. Kontrollpanel och inställningar behövs inte i första versionen: N kan ligga i en resurs eller en
  preferensfil.
- **Hela skärmen:** `HideMenuBar` finns från MenusLib 8.5, så den finns i 9.2. Ett fönster utan ram som täcker
  `GetMainDevice()`'s gränser räcker sedan.

Energy Saver räknar fortfarande användaraktivitet. Skärmen släcks därför som vanligt efter sin tid, även om Tornet
vila går. Det är troligen vad man vill, men Tornet vila kan också ta paus när skärmen sover. Det är inte utrett.

## 2. Vad krävs i koden?

Simuleringen (`src/karna`), ritningen (`src/rita*.c`), regissören (`src/regi.c`) och ljudet (`src/ljud.c`) är fria
från Toolbox och kan användas som de är. Det som byts ut är `src/mac/main.c`, där fönstret, menyerna, panelen,
rullningslisten, klicken och tangenterna finns.

**Skalet `src/mac/vila.c`** (uppskattat 250–350 rader, mest kopierat ur `main.c`):

1. Starta som `main.c`: `InitGraf` och de andra, Apple-händelserna (`kAEQuitApplication`), sedan
   `newSimLage(slump, LAGE_NORMAL)`. Kör inte rundvisningen, och låt inte Berit erbjuda någon (`erbjud = 0`).
   För att inte alltid börja i gryningen kan dygnet spolas fram till ett slumpat klockslag, som provbygget gör med
   `PROV_TIMME`. Det tar tid, så mät det först (`test/karnprov` gav 32 000 steg/s i UTM).
2. `HideMenuBar()`, `HideCursor()`, och ett svart fönster utan ram (`plainDBox`) över hela huvudskärmen.
   Inget `panel_init`, ingen rullningslist och ingen meny. `PANEL_B` och `kLista` blir 0 i bildytan.
3. Skala och beskärning: bilden är 552 × 1164 punkter. På 1024 × 768 i skala 2 syns 512 av 552 punkter i bredd och
   384 rader. Det ger nästan hela bredden, och `rita_synlig` håller redan bubblor och banderoller inom det synliga.
   Bilden behöver då en vågrät förskjutning (centrera, eller följ tagningens x). På skärmar under 1104 punkter i
   bredd är alternativet skala 1 med svarta kanter. Skalor som inte är heltal gör `CopyBits` långsammare.
4. Kameran: `regi_pa = 1` och `regi_aktiv = 1` hela tiden. `kameran()` blir den första grenen, utan `folj_*` och
   `regi_tillbaka`. Den lodräta följningen (30–70 %-bandet) behålls som den är.
5. Huvudslingan som i `main.c`: `WaitNextEvent` varje varv, en bildruta högst 30 gånger i sekunden, `framat`,
   `regi_slowmo`, `rita_bakgrunden` när ljuset ändras och `visa()`.
6. Avsluta vid `mouseDown`, `keyDown`, `autoKey` eller `suspendResumeMessage` (en annan process tar över). Avsluta
   också om musen flyttat mer än några punkter sedan starten. Kontrollera det med `GetMouse` varje varv, eftersom
   klassiska Mac OS inte har någon händelse för musrörelse. Vid avslut: `ShowMenuBar`, `ShowCursor`,
   `DisposeGWorld` och tyst ljud.
7. Ljud: av som förval. Om det ska gå att slå på behövs en inställning (resurs eller preferensfil). Talet
   (`tal_mac.c`) behövs inte alls.
8. Textskylten med "LIVE", bildproducenten och vad hen visar (`#lower` i JS-versionens biografläge) finns inte i
   C-versionen. Bilden fungerar utan den. Om den ska med blir det en ny ritfunktion i `rita_text.c` som ritar i
   `ram` före `CopyBits`.

`CMakeLists.txt` får ett andra mål, `add_application(TornetVila ...)`, med samma källfiler utom `main.c`, `panel.c`,
`kort.c` och `tal_mac.c` (om `regi.c` eller ritningen inte behöver `kort.c`; kontrollera det vid länkningen), och
ett eget `SIZE` och en egen skapare. Vakten blir ett tredje mål, `TornetVakt`, med en enda källfil.

**Minne:** två GWorlds i 16 bitar à 552 × 1164 tar 2,6 MB och simuleringen drygt 1 MB (kommentaren vid `SIZE` i
`tornet.r`). Utan panelen räcker samma `SIZE` (6–8 MB). Vakten behöver omkring 100 kB.

**Fart:** i UTM gör spelet 29–30 bilder/s, och ritningen tar 4,5 ms per bild (`docs/steg5.md`). I helskärm kopieras
några fler rader än i fönstret, men ingen panel ritas, så belastningen bör bli ungefär densamma (inte mätt). På G4:an är farten inte mätt än (steg 7 i README). Det som behöver mätas där är `CopyBits` med
skala 2 i helskärm och mixern om ljudet är på. Om det blir för tungt: skala 1 med svarta kanter, eller 20 bilder/s.
Regissören klarar lägre takt eftersom den räknar i verkliga sekunder.

## 3. Rekommendation

| Väg | Insats | Risk |
|---|---|---|
| **A. Tornet vila, startad av MacDim** | skalet 1–2 dagar, prov i UTM ½ dag; G4:an därtill | låg: allt är vanlig Toolbox som spelet redan använder, och iDim visar att MacDim startar vanliga program |
| A2. Tornet vila och en egen vakt | som A, plus vakten ½–1 dag | låg: `GetLastActivity` har en reservplan |
| B. After Dark-modul (`'ADgm'` som accelererad PPC-resurs) | 1–2 veckor, utan garanti | hög: kräver lappad motor från tredje part, globala variabler i en kodresurs, 4 MB via `'sysz'` och DrawFrame i stället för egen klocka; obelagt om det går |
| C. DarkSide | – | modulformatet är inte dokumenterat på nätet |

Rekommendationen är **A**, i den här ordningen:

1. Tornet vila startad för hand: helskärm, regissören, avsluta vid mus eller tangent. När den fungerar i UTM är
   den redan användbar: dubbelklicka och gå därifrån.
2. MacDim i UTM: lägg in Tornet vila under programstart och kontrollera att den startar efter vald tid och avslutas
   när musen rör sig. Ge Tornet vila en egen `'MDim' 400` med *Inhibit Drawing* och *Only PowerPC* (0x18), så att
   MacDim inte dimmar ovanpå bilden. Det är fyra byte vi skriver själva, ingen kod från Ibrium.
3. Mät farten på G4:an tillsammans med steg 7.
4. Textskylten och ljudet om det finns lust. En egen vakt (A2) bara om MacDim inte räcker.

## 4. Licens: MacDim följer inte med i repot

MacDims `Read Me!` (2.2.1, 1999) säger: "MacDim is FREEWARE! This means you may copy it freely, give it to your
friends, put it on any CD-ROMs etc." och "You do not have to pay anything to use MacDim." Samtidigt står
"Copyright © 1996-99 Ibrium HB. All rights reserved." Ibriums moduler är shareware ($5 styck).

Alla får alltså använda MacDim och sprida oförändrade kopior. Men det är inte öppen källkod, och den får inte
ändras. Texten säger inget om publika git-repon. Det här är en läsning av texten, ingen juridisk bedömning.

Beslut (2026-12-02): MacDim och dess moduler läggs **inte** i tornet-os9-repot.

- Repot ska bli publikt. Ett binärprogram från ett annat företag med "All rights reserved" gör det oklarare vad
  som gäller för repot, och en binärfil i git blir kvar i historiken.
- Det behövs inte. Tornet vila fungerar utan MacDim, och MacDim finns fritt att hämta:
  [Info-Mac](https://mirrors.kalleboo.com/info-mac-browser.php?dir=app/ss) (`mac-dim-221.hqx`) och
  [Macintosh Repository](https://www.macintoshrepository.org/6522-macdim-with-modules).
- README får ett kort avsnitt *Som skärmsläckare*: hämta MacDim 2.2.1 där, lägg in Tornet vila under programstart
  och välj tid.
- Ska MacDim ändå med i en färdig utgåva (till exempel en diskavbild med allt i) frågar användaren Ibrium HB
  (ibrium.se) om tillstånd att lägga med MacDim 2.2.1 oförändrad.

Repot saknar en licensfil. Den behöver bestämmas innan repot blir publikt, oavsett MacDim.

Väg B är bara värd att prova om skärmsläckaren absolut ska synas i After Darks lista. Då bör man börja med en
pytteliten `'ADgm'` byggd som `Samples/WDEF` som fyller skärmen med en färg, för att se om den lappade motorn alls
laddar en PowerPC-resurs, innan något av Tornet flyttas dit.

## 5. Tornet vila: provad i UTM 2026-12-02

Skalet är byggt: `src/mac/vila.c`, `src/mac/vila.r` och målet `TornetVila` (skapare `TrnV`) i `CMakeLists.txt`.
`HideMenuBar` kräver att MenusLib länkas. I UTM (Mac OS 9.2.1, 800 × 600 i 32 bitar), startad för hand:

- Helskärm utan menyrad och markör. På 800 × 600 blir det skala 1 med svarta kanter (bilden börjar vid x = 124).
- Dygnet spolades fram till kl 17.54 på 581 ms. Regissören klipper som i spelet.
- 29,0 bilder/s, ritningen 8,6 ms per bild (inklusive `CopyBits` till en skärm i 32 bitar), simuleringen 0,1 ms.
- Programmet avslutades när musen flyttades (`mouse 400 300`), vid `quit` (Apple-händelsen) och vid en tangent
  (`key a`). Menyraden och markören kom tillbaka.

### MacDim i UTM: fungerade inte, valt bort

MacDim 2.2.1 lades i Kontrollpaneler och UTM startades om. Panelen gick att öppna (med ritfel), och Tornet vila
lades till under programstart med väntetiden 3 minuter. På 3½ minut hände ingenting, varken dimning eller start,
och testknappen startade inte heller något. Orsaken är okänd. Användaren valde därefter bort MacDim, och den är
avstängd i UTM igen (`ext off MacDim`, ligger i Control Panels (Disabled)).

### Tornet vakt: en egen vakt, provad i UTM

`src/mac/vakt.c` och `src/mac/vakt.r`, målet `TornetVakt` (skapare `TrnW`, 61 kB, 322 kB minne). Ett
bakgrundsprogram (`onlyBackground`) som läggs i Startobjekt. Var tionde tick läser det musens läge
(`LMGetMouseLocation`), tangentbordet (`GetKeys`) och musknappen, och frågar `GetLastActivity(UsrActivity)` om
Power Manager svarar. När ingenting hänt på väntetiden (sekunder i textfilen Preferences:"Tornet vakt", förval
300) startar det `TornetVila` i samma mapp med `LaunchApplication`. Medan Tornet vila kör räknar det inte.

I UTM med väntetiden 30 s: Power Manager svarade (`gestaltPowerMgrAttr` 0x1f). Vakten startade Tornet vila efter
30 s, Tornet vila avslutade sig när musen flyttades, och vakten startade den igen 30 s senare. Power Manager
märkte inte musflyttningarna från sshd (`CursorDeviceMoveTo`), men vaktens egen kontroll av musen gjorde det. Om
Power Manager märker riktig mus och riktiga tangenter är inte provat, och därför räknar vakten med båda.

Inte provat än: skala 2 på en bredare skärm, och G4:an.
