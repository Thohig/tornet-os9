# Ett eget skärmsläckarsystem för Mac OS 9

Utredning 2026-12-02. Den fortsätter `docs/skarmslackare.md` (på grenen `claude/sad-hypatia-f85dbe`), där After Dark
valdes bort. Där provades också MacDim i UTM. Det startade inget, och användaren valde bort det. Det som finns och
fungerar i UTM är **Tornet vila** (`src/mac/vila.c`) och **Tornet vakt** (`src/mac/vakt.c`). Frågan här är om ett
eget system med moduler i MacDims anda lönar sig, och i så fall hur det ska byggas.

Det som är belagt har en källa eller ett prov. Det som inte är belagt står som obekräftat. Proven finns i
`prov/skarmslackare/`, och vad de visade står under *Proven* sist. Inget är provat på G4:an.

## Kort svar

Ja, det går, och det behövs ingen kontrollpanel med INIT som i MacDim. Den bästa formen är den vi redan har, med
några tillägg:

- **Vakten** blir ett bakgrundsprogram av filtypen `'appe'`. Användaren drar det till Systemmappen, och det hamnar
  i Tillägg och startas vid varje start. Så gör Mac OS 9:s egna bakgrundsprogram.
- **Inställningarna** blir ett vanligt program av filtypen `'APPC'` i Kontrollpaneler. Så är 24 av de 33
  kontrollpanelerna i Mac OS 9.2.1 byggda, Energy Saver och Monitors inräknade.
- **Modulerna** är vanliga program (`APPL`) i en egen mapp. Vakten startar dem med `LaunchApplication` och avslutar
  dem med `aevt`/`quit`. Tornet vila är den första modulen.

Allt det går att bygga med Retro68 för PowerPC som det är. Arbetet är 3–5 dagar utöver det som redan finns, och
provet på G4:an tillkommer. En kontrollpanel av MacDims typ (`cdev` plus INIT) går också att bygga för PowerPC,
eftersom `cdev`-delen fungerade som accelererad resurs i UTM. Men INIT-delen är obeprövad, och den ger inget som
programmen ovan inte redan ger.

## 1. Formen: bakgrundsprogram, kontrollpanel eller båda?

### MacDim: kontrollpanel med INIT, bara 68k

MacDim 2.2.1 är en kontrollpanel (typ `cdev`, skapare `MDim`) med bara resursgren. Det betyder att den inte har
någon PEF-kod i datagrenen. Arkivet från den förra utredningen är genomläst med ett eget skript för resurskartan.
De resurser som innehåller kod är:

| Resurs | Storlek | Vad det är |
|---|---|---|
| `INIT` 5000 | 1 780 byte | laddas vid start, kontrollerar Gestalt och ser om musknappen eller en tangent hålls nere |
| `CODE` 128 | 17 666 byte | det som ligger kvar i minnet (se nedan) |
| `cdev` -4064 | 44 302 byte | själva kontrollpanelen |
| `CDEF` 100, 101 | 4–6 kB | egna knappar och ikoner ("Ibrium Buttons", "Ibrium Icons") |

Alla börjar med 68k-kod (`600a`, `BRA` med det vanliga huvudet, eller `4e56`, `LINK`). Ingen börjar med `AAFE`, som
är Mixed Modes magiska tal för en accelererad resurs. MacDim är alltså 68k-kod som går i emulatorn på PowerPC.

I `CODE` 128 finns trapord för `GetTrapAddress`/`SetTrapAddress` (Tool och OS), `VInstall`, `Control` och `Status`,
`GetMainDevice`, `TickCount` (27 gånger), `GetKeys`, `Button` och Process Manager. Jämför med strängarna "Dim level",
"Gamma toggle hotkey", "Corner delay", "Sleep time" och "In some systems the gamma features are not properly
initialized." Det tyder på att MacDim lappar fällor och har en VBL-uppgift som läser mus och tangentbord, och att
den dimmar med gammatabeller direkt via skärmdrivrutinen. Detta är en tolkning av trapord som räknats i
binärkoden. Ingen kod är disassemblerad, så det är inte belagt.

### Vad Apple säger om de tre formerna

- **Kontrollpanel (`cdev`):** filen har typen `'cdev'` och resurserna `'nrct'`, `'DITL'`, `'mach'`, ikoner,
  `'BNDL'`, `'FREF'`, en signaturresurs och `'cdev'` med koden
  ([MoreToolbox-455](https://developer.apple.com/library/archive/documentation/mac/MoreToolbox/MoreToolbox-455.html)).
  Om panelen behöver en INIT ska den ligga i samma fil, och filen ska ligga i Kontrollpaneler: "At startup time, the
  system software opens files of type 'cdev' that reside in the Control Panels folder and executes any system
  extensions that it finds there" (samma sida). Koden får meddelanden bara medan panelen är öppen, från `initDev`
  till `closeDev` ([MoreToolbox-471](https://developer.apple.com/library/archive/documentation/mac/MoreToolbox/MoreToolbox-471.html)).
  Apple själva skriver: "If the feature … is complex … you should create a small application instead of a control
  panel" ([MoreToolbox-453](https://developer.apple.com/library/archive/documentation/mac/MoreToolbox/MoreToolbox-453.html)).
- **Kontrollpanel som program (`'APPC'`):** "Because Mac OS 8 control panels are applications" har de egna menyer
  ([Mac OS 8 Human Interface Guidelines, kap. 6](https://discmaster.textfiles.com/file/31888/Apple%20Developer%20CD%20Series%20Reference%20Library%20(Apple,%20Inc.)%20(September%201999)(Disk%202).iso/Technical%20Publications/mac/HIGOS8Guide/thig-70.html?html=true);
  sidan skriver typen `'appc'` med små bokstäver). I UTM har 24 av 33 kontrollpaneler typen `APPC` med versaler,
  Energy Saver (`wnkl`), Monitors (`alav`), Appearance och Memory inräknade. Åtta är `cdev` (AppleTalk, TCP/IP,
  QuickTime Settings med flera), och Keychain Access är `APPL`. Se *Proven*.
- **Bakgrundsprogram:** Technote 1070 kallar dem *background-only applications* och föredrar dem framför INIT,
  drivrutiner och fristående kod för tjänster som ska gå i bakgrunden. Ett program av typen `'appe'` som dras till
  Systemmappen hamnar i Tillägg och startas vid start, efter alla INIT. Ett med typen `APPL` kan läggas i Startobjekt.
  `SIZE` -1 ska ha `canBackground` och `onlyBackground`. Programmet får inte rita på skärmen och inte anropa
  `InitWindows` eller `InitMenus`. Det ska hantera `quit`. Fällor som det lappar gäller bara det självt, inte
  systemet ([TN1070](https://discmaster.textfiles.com/file/32743/Dev.CD%20Mar%2097%20RL.toast/mac/Technical%20Documentation/Macintosh%20Technical%20Notes/technotes/tn/tn1070.html?html=true),
  och [SmallDaemon README](https://discmaster.textfiles.com/view/32747/Dev.CD%20May%2097%20TC.toast/Sample%20Code/Snippets/Interapplication%20Communication/SmallDaemon/Faceless%20Background%20Apps%20README)).
  I UTM körde fyra sådana från Tillägg när provet gjordes: Control Strip Extension, DVD AutoLauncher, FBC Indexing
  Scheduler och Folder Actions. Tillägg innehöll 13 filer av typen `appe`.

### Vad Retro68 klarar

| Form | Retro68 för PowerPC | Provat |
|---|---|---|
| Bakgrundsprogram (`appe` eller `APPL`) | `add_application(... TYPE "appe")`. `TYPE` finns i `cmake/add_application.cmake` | Tornet vakt som `APPL` i UTM |
| Kontrollpanel som program (`APPC`) | `add_application(... TYPE "APPC")`. Det är ett vanligt program | nej, men det är bara en annan filtyp |
| Kontrollpanel `cdev` som accelererad resurs | som `Samples/WDEF`: ELF med ingång, `MakePEF`, Rez `type 'cdev' as 'rdes'` med ProcInfo `0x000FEAB0` (`uppControlPanelDefProcInfo` i `Processes.h`) | **ja, fungerar i UTM** (ProvCdev, se *Proven*) |
| INIT som accelererad resurs | `Samples/SystemExtension` säger "PowerPC is not currently supported here" | nej |
| INIT i 68k | kräver Retro68:s 68k-del. Den är inte byggd här (`~/git/Retro68-build` har bara `powerpc-apple-macos`) | nej |

En accelererad resurs "models the traditional behavior of a classic 68K stand-alone code resource" och kan ersätta
en 68k-resurs utan att den som anropar märker något. Den får inte ha någon avslutningsrutin. Den måste ha en
huvudsymbol, och den får inte ha globala pekare som sätts vid körning och pekar in i resursen själv
([RTArch-88](https://developer.apple.com/library/archive/documentation/mac/runtimehtml/RTArch-88.html)). Apple nämner
MDEF, CDEF, WDEF, LDEF och XCMD som exempel. `cdev` nämns inte, men provet visar att Kontrollpanelen i Mac OS 9.2.1
anropar en sådan. För INIT är frågan öppen: om Mixed Mode tar emot anropet när INIT-filerna laddas vid start står
inte i de sidor som är lästa. En INIT som kraschar vid start går dessutom inte att rätta över ssh, eftersom
skifttangenten inte kan hållas nere därifrån.

### Det enklaste att installera

| Form | Vad användaren gör |
|---|---|
| Vakten som `appe`, inställningarna som `APPC` | drar båda till Systemmappen. Vakten startar direkt efter en omstart, eller med dubbelklick |
| Vakten som `APPL` i Startobjekt (som nu) | lägger vakten eller ett alias i Startobjekt |
| `cdev` med INIT (MacDim) | drar panelen till Systemmappen och startar om |

Om Finder skickar en fil av typen `APPC` till Kontrollpaneler när den dras till Systemmappen är inte belagt. TN1070
säger det bara om `appe`. I värsta fall får användaren dra den till Kontrollpaneler själv.

## 2. Modulformatet

**Modulerna är vanliga program.** Det är så MacDim gör ("The modules are launched with an Apple Event by the
Finder", *About the modules* i MacDim-arkivet). iDim visar att ett program utan någon MacDim-resurs fungerar som modul
(`docs/skarmslackare.md`). Tornet vila är redan byggd så: den tar över skärmen, döljer menyraden och markören, och
avslutar sig själv vid mus, tangent, `quit` eller när en annan process tar över.

- **Start:** vakten startar modulen med `LaunchApplication` (redan provat med Tornet vila). MacDim går omvägen genom
  Finder (`MACS`/`FNDR` i resurserna). Det behövs inte, men Finder-vägen öppnar även alias och dokument.
- **Avslut:** modulen avslutar sig själv vid aktivitet, som Tornet vila. Vakten skickar dessutom `aevt`/`quit` när
  den själv märker aktivitet och modulen fortfarande kör, som reserv för moduler som inte lyssnar på musen.
  MacDim gör likadant och har valet "Quit module when leaving screensaver".
- **Hitta modulerna:** en mapp *Tornet moduler* bredvid vakten, eller i Preferences om vakten ligger i Tillägg.
  Vakten läser mappen när den startas och när mappens ändringsdatum ändras. Den tar filer av typen `APPL` och
  alias till sådana. Skapare och en egen filtyp behövs inte, och de skulle göra det svårare att använda program
  som inte är gjorda för systemet, som iDim.
- **Egen resurs, frivillig:** `'TvMd'` 128, några byte med flaggor i stil med MacDims `'MDim'` 400. Exempel:
  *dimma inte samtidigt*, *bara PowerPC*, *har inställningar*. Det sista betyder att inställningsprogrammet kan
  starta modulen med en Apple-händelse eller en nertryckt tangent för att visa dess inställningar (iDim visar sina
  om kommandotangenten hålls nere vid start). Utan resursen gäller förvalen. Vi definierar formatet själva. Det är
  ingen kod från Ibrium, och MacDims egen flaggbyte är bara tolkad utifrån namnen i dess ResEdit-mall.
- **Flera moduler:** i inställningarna kryssar man i vilka som får väljas. Vakten slumpar bland dem vid varje
  start eller tar dem i tur och ordning. Valet sparas i preferensfilen.
- **MacDims egna moduler:** de är vanliga PowerPC-program och borde gå att starta, men de kan vänta sig MacDims
  Gestalt-väljare `MDim`. Det är inte provat, och de är shareware från Ibrium som inte får ligga i repot.

## 3. Funktionerna

| Funktion | Hur | Belagt |
|---|---|---|
| Väntetid | finns i vakten (`Preferences:Tornet vakt`, förval 300 s) | ja, i UTM |
| Väckning | modulen avslutar sig vid mus och tangent (Tornet vila), vakten skickar `quit` som reserv | Tornet vila ja, reserven nej |
| Heta hörn | vakten läser redan musens läge (`LMGetMouseLocation`) var tionde tick. Ligger musen i ett valt hörn av huvudskärmen en stund startar modulen genast, och i ett annat hörn aldrig. MacDim har samma sak ("Corner delay") | nej, men det är några rader i vakten |
| Dimning | `DSpContext_FadeGamma(NULL, procent, NULL)` från DrawSprocket. `NULL` gäller alla skärmar ([GameSprockets-120](https://developer.apple.com/library/archive/documentation/mac/Sprockets/GameSprockets-120.html), [-121](https://developer.apple.com/library/archive/documentation/mac/Sprockets/GameSprockets-121.html)). Den används av ett vanligt program, eftersom ett bakgrundsprogram inte får rita | anropet ger `noErr` i UTM. Att skärmen faktiskt mörknar är inte sett (se *Proven*). G4:an är inte provad |
| Dimning direkt mot drivrutinen | `Status(cscGetGamma)` och `Control(cscSetGamma)` på huvudskärmens `gdRefNum`, som Apples MacGamma ([MacGamma.cpp](https://developer.apple.com/library/archive/samplecode/MacGamma/Listings/MacGamma_cpp.html)) | **fick UTM att hänga sig**, två gånger. Ska inte användas |
| Inte under film eller spel | (1) starta inte när menyraden är dold (`IsMenuBarVisible`): helskärmsspel och filmer i helskärm döljer den. (2) En lista med skapare där vakten väntar, till exempel QuickTime Player. (3) Program som anropar `UpdateSystemActivity(UsrActivity)` flyttar fram `GetLastActivity`, så vakten väntar av sig själv | (3) är provat i UTM. Om QuickTime Player gör det under uppspelning är inte belagt |
| Inte över en modal dialog | ett bakgrundsprogram ser inte andra processers fönster. Det finns ingen dokumenterad väg. Skärmsläckaren lägger sig över dialogen och avslutas vid aktivitet, så ingenting går förlorat | – |
| Energy Saver | vakten och modulerna anropar inte `UpdateSystemActivity`. Då räknar Energy Saver som vanligt och släcker skärmen efter sin tid, även när Tornet vila går. En inställning "låt skärmen sova efter N minuter av skärmsläckaren" kan sedan avsluta modulen. Om Energy Saver släcker skärmen på samma sätt i UTM och på G4:an är inte provat | nej |
| Lösenord | MacDim har det ("MacDim password protection"). Det tas inte med: det kräver att modulen inte går att avsluta, och det är lätt att låsa ute sig själv | – |

**Inställningarna:** idag en textfil i Preferences med ett tal. Nästa steg är ett eget program av typen `APPC`, alltså
en kontrollpanel som Mac OS 9:s egna. Den visar väntetiden, heta hörn, modulerna och dimningen, och sparar allt i
en preferensfil, *Tornet vakt prefs*, med en resurs eller en enkel textrad per inställning. Sedan skickar den en egen
Apple-händelse till vakten, som läser om filen. Ett `cdev` vore möjligt (provet visar det), men då får dialogen
bara de meddelanden Kontrollpanelen ger, inga egna menyer, och resursen har inga globala variabler att lagra något i.
Ett vanligt program är enklare att bygga och felsöka.

## 4. Hur märks inaktivitet bäst?

| Källa | Fördelar | Nackdelar | Belagt |
|---|---|---|---|
| `GetLastActivity(UsrActivity)` (PowerMgrLib) | En siffra, inga egna mätningar. Inmatningsdrivrutinerna uppdaterar den ([TN1046](https://developer.apple.com/library/archive/technotes/tn/tn1046.html)). Program som spelar film kan hålla den aktuell med `UpdateSystemActivity` | Kräver Power Manager. Ett program som anropar `UpdateSystemActivity` hela tiden stoppar skärmsläckaren för gott | UTM: Power Manager attr `0x1f`, version `0x251`. Tiden är i ticks på samma skala som `TickCount` (`tid 26260`, `TickCount 36360`). Den hoppar till `TickCount` direkt efter `UpdateSystemActivity(UsrActivity)`. TN1046 säger i strukturens kommentar att det är sekunder sedan 1904, vilket provet motsäger |
| Egen avläsning: `LMGetMouseLocation`, `GetKeys`, `Button` | Fungerar på alla Macar. Behöver inget bibliotek | Vakten måste vakna ofta (nu var tionde tick). Märker inte annan inmatning än mus och tangentbord | ja, i vakten |
| Lappade fällor och en VBL-uppgift (troligen MacDims sätt) | Märker allt som går genom händelsekön | Kräver INIT (TN1070: fällor som ett bakgrundsprogram lappar gäller bara det självt), 68k eller en obeprövad accelererad INIT | – |
| `IdleUpdate` | – | Den nollställer bara timern. Den läser den inte ([Devices-242](https://developer.apple.com/library/archive/documentation/mac/Devices/Devices-242.html)) | – |

Vakten använder redan båda de första, och det är rätt: Power Manager i första hand, och egen avläsning när den inte
svarar. Om G4:ans Power Manager svarar likadant är inte provat. Den raden finns i vaktens logg första gången den körs
där (`Power Manager svarar` och `attr`).

## 5. Rekommendation

Bygg vidare på Tornet vakt och Tornet vila i små steg. Gör ingen kontrollpanel med INIT.

| Steg | Insats |
|---|---|
| 1. Vakten som `'appe'` (`TYPE "appe"` i `CMakeLists.txt`). Den läser Tornet vila ur modulmappen i stället för ur samma mapp. Preferenser i Preferences | ½ dag |
| 2. Modulmappen: lista `APPL` och alias, slump eller tur och ordning, `quit` från vakten som reserv, valfri `'TvMd'` 128 | ½–1 dag |
| 3. Heta hörn, ingen start när menyraden är dold, en lista med skapare där vakten väntar | ½ dag |
| 4. Inställningsprogrammet (`'APPC'`): dialog, preferensfil, Apple-händelse till vakten | 1–2 dagar |
| 5. Dimning med DrawSprocket före modulen, eller i stället för den. Måste ses med egna ögon i UTM och på G4:an | ½ dag och G4-provet |
| 6. Prov på G4:an: vakten, Power Manager, dimningen, Tornet vila i helskärm (hör ihop med steg 7 i README) | ½ dag, efter att användaren sagt ja till G4:an |

Det blir 3–5 dagar. MacDims form, med `cdev` och INIT, vore 1–2 veckor och mer riskabel. INIT-delen kräver antingen
Retro68:s 68k-del eller en accelererad INIT som ingen har provat. En krasch vid start låser UTM tills någon startar
utan tillägg på plats. Det enda den formen ger är global upptäckt av aktivitet via lappade fällor, och det behövs inte
när Power Manager svarar.

**Vad skiljer från att bara behålla TornetVakt och TornetVila?** Det som finns räcker för en skärmsläckare som går att
använda: den startar efter vald tid och slutar vid aktivitet. Det som saknas är:

- installationen: idag ska vakten ligga i Startobjekt och Tornet vila i samma mapp, och tiden skrivas i en textfil,
- inställningar i ett fönster i stället för en textfil,
- flera moduler, heta hörn och dimning,
- att inte starta under helskärmsspel och film.

Inget av det rör kärnan, ritningen eller regissören. Om det bara är Tornet som ska visas räcker steg 1 och 3, ungefär en
dag. Det är det billigaste som ger märkbart mer.

## Proven

Byggda med Retro68 (PowerPC) i `prov/skarmslackare/` och körda i UTM (Mac OS 9.2.1, 800 × 600) 2026-12-02. UTM var
lånad av sessionen *Tornet GitHub OS 9.2 conversion*. Provfilerna och loggarna är borttagna från UTM efteråt.

**Skarmprov** (`skarmprov.c`, ett vanligt program som skriver till en logg):

- `system 0x921, Power Manager attr 0x1f vers 0x251, Display Manager attr 0x6f`.
- `GetLastActivity(UsrActivity) = 0, tid 26260, TickCount 36360`, och efter `UpdateSystemActivity(UsrActivity)`:
  `tid 36360, TickCount 36360`. `OverallAct` gav samma tid.
- `Status(cscGetGamma)` på huvudskärmens drivrutin fick Macen att hänga sig: ssh svarade inte och `run -t 60`
  kom aldrig tillbaka. Andra gången hängde den också. Båda gångarna startades UTM om med
  `utmctl stop --force`/`start`. Koden ligger kvar bakom `#ifdef RA_GAMMA`.
- `DSpStartup = 0`, `DSpContext_FadeGamma(NULL, 30) = 0` och `DSpContext_FadeGamma(NULL, 100) = 0`. Ingen
  hängning. Testbänkens `screenshot -` under tonningen visar full ljusstyrka. Den läser bildminnet, och gammatabellen
  verkar först efter bildminnet, så den kan inte visa om tonningen syns. En skärmbild av UTM-fönstret från macOS
  gick inte att ta (macOS gav en svart bild, troligen för att behörigheten för skärminspelning saknas). **Obekräftat
  alltså om UTM:s skärmdrivrutin visar gamma.** Det avgörs med en blick på UTM-fönstret under ett prov.
- Kontrollpaneler, Tillägg, Startobjekt och processer listades med typ och skapare (siffrorna i avsnitt 1).

**ProvCdev** (`provcdev.c`, `provcdev.r`): en kontrollpanel vars `'cdev'` -4064 är PowerPC-kod som accelererad
resurs. Den öppnades med Finder (`osa`), och loggen visade `initDev numItems 0`, sedan `nulDev`, sedan
`hitDev item 2` för två klick på kryssrutan och sist `closeDev` när fönstret stängdes. Kontrollpanelen ger
`nulDev` mycket ofta: panelen själv visade 6 sekunder sedan `initDev` när loggen stod på drygt 5 000, alltså
flera hundra per sekund. En skärmsläckare kan därför inte gå i en `cdev`: den får bara tid medan panelen är öppen, och då
mycket. Fönstret blev mindre än
`'nrct'` angav, och kryssrutan hamnade delvis utanför. Det är layout och inget som rör frågan. `macDev` kom aldrig,
vilket stämmer med `'mach'` = `FFFF 0000`.

![ProvCdev öppen i UTM](../prov/skarmslackare/provcdev.png)

Inte provat: en accelererad INIT, ett program av typen `APPC` eller `appe` byggt av oss, MacDims moduler med en egen
vakt, och allt på G4:an.
