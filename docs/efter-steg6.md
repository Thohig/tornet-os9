# Efter steg 6: genomgången mot JS-versionen

Steg 0–6 i planen gjordes i en session 1–2 december 2026, och läget för dem står i `docs/steg2.md`,
`docs/steg4.md`, `docs/steg5.md` och `docs/steg6.md`. Efter steg 6 jämfördes appen bit för bit med
JS-versionen, först genom provspelning och sedan i tre genomgångar av `tornet/src` med 20, 18 och 19 punkter (de två
sista gjorda av en underagent). Här står vad som tillkom då. Skärmsläckaren gjordes i en egen
session och står i `docs/skarmslackare.md`.

## Provspelningen

- Informationsrutorna fälls ihop efter 12 s, eller direkt under en incident, och försvinner efter 90 s (240 s när
  dygnet börjar). Linbrott, flytt och ambulans fälls ihop till rubriken medan en incident pågår (`incIsOpen`).
- Skyltar, displayer, terminaler och korgarnas skyltar bokar sin plats, så att bubblorna flyttar sig i stället för
  att ritas över dem. Pratbubblor och banderoller håller sig inom den del av bilden som syns: på en skärm som är
  800×600 visar fönstret 530 av bildens 552 bildpunkter.
- Ambulansens blåljus, våningarnas korta namn (`short` i datan), värmekortets och återsamlingsskyltens text på
  engelska och flyttkortets val (vägen för möblerna, skyddsfiltarna, blåsten vid hissbalken).

## Panelen (panels.js, hud.js och incui.js)

- **Vyerna** Register, Logg, Inställningar och Resultat. Registret visar alla i huset med filter, och ett klick
  följer personen. Loggen har filtren Allt, Hissar, Personer, Knappar och Följd. Resultatet visar dagens siffror
  som `STATS` i summary.js.
- **Följ-panelerna:** för hissen läget, zonen, lasten, den planerade rutten, varför den gör som den gör, slitaget,
  motorn och energin, och knappar för att ta ur drift, beställa service, nödsänka och framkalla fel i just den hissen.
  För personen porträttet, rollen, SYFTE, LÄGE, LOGIK, IDAG, kostnadsraden (vilken hiss och varför) och dagboken.
  `src/beskriv.c` beskriver personer och hissar för både panelen och bilden.
- **Huvudet:** dygnets fas och väder, dagens rad, förvarningen som gul rad ("Något är på gång"), dygnets
  tidslinje med händelserna som färgade rutor, och våningens panel med Brand här, Vattenläcka här och
  Släpp in en besökare.
- **Incidentkorten** med statusrader för varje incident, förklaringsraden, visa-knappar och driftchefens rad
  ("… håller ögonen på skärmarna"). Varje val på korten har en förklaring (`varfor` i `src/kort.c`). Ett kort
  går att fälla ihop, och en incident som spelaren kan åtgärda blinkar.
- **Driftradion** med färgprickar, nyaste rad markerad och äldre rader som tonar ut.
- **Gårdagens sammanfattning** som `summaryHtml`: rubrikmeningen, händelserna med utfall, nyckeltalen med pilar
  mot dagen innan, stamgästerna och besluten. Två dygn sparas.
- **Verktygstips** på panelens knappar, våningsknapparna, tidslinjens markeringar och Framkalla: namnet, vad den gör
  och varför den är grå (`trig_varfor`). Muspekaren blir en hand över det som går att klicka på.
- **Rundvisningen:** guidens röst går lite snabbare och ljusare, som i JS, och det guiden redan sagt blir grått i
  panelen (`tal_sagt`).
- Menyerna byter språk med spelet.

## Starten och tangenterna (start.js, input.js)

- Spelarens val sparas i `Preferences:Tornet inställningar`: styrlogik, slumpen, driftchefen, felknappar,
  underhåll, regissören och språket (`src/mac/start_mac.c`).
- Första gången: uppstarten i DOS-svart, välkomstrutan med KÖR! och Berits erbjudande om en rundvisning. Hjälpen
  (`?` eller Om Tornet…) visar samma ruta och Mer om huset.
- Tangenterna: N spolar fram natten, F kopplar loss kameran, S byter styrlogik, T visar namnbrickor, H är
  biografläget (Esc tillbaka), 1 och 2 farten, − och + stegar, pilarna en våning.
- Klicken som i input.js: person före hiss, klick på korridoren följer nästa, dra i bilden för att rulla.

## Bilden

- Effekttexterna (`src/karna/fx.c`, `S.fx`): KLONK!, PANG!, PLASK!, VOFF! och de andra stiger och tonar bort.
  Listan påverkar aldrig simuleringen.
- Textskylten nertill (LIVE, bildproducenten och driftchefens beslut).
- Detaljer ur pixfolk.js och pixhall.js: chefens textremsa i driftcentralen, den blinkande bordsskärmen, pudlar,
  flyttlass, brandslangen, mobilen vid örat, walkie-talkien, småprat över huvudet, gondolen och kroken som svajar
  i storm (VINDSTOPP), guldtackorna, TRAPPA-skyltarna som lyser i strömavbrottet, hovring med etiketter.

## Kärnan

- **Loggen, dagböckerna och syftena** som i JS: loggrader för personer, hissval, omfördelning (`LOGG_ASSIGN`,
  `LOGG_REOPT`), parkering, knappar, tåg, leveransbil, helikopter, flytt, hissbalk, ambulans, fest, tur och
  rundvisning; dagboksrader (`pev`, "Tänker:", "Säger:") och resornas syften (`why`) för ankomster, trappor,
  hissbyten, personalen, räddarna, brandkåren och kuppen. Besökarnas ärenden genereras ur `visit` i config.js.
- **Driftchefens bevakning** (`watchTick` i chef.c) och kameran som tittar till en ny incident i 5 s när regissören
  är av (`sim_incident`).
- **Kuppens hjälte** (18 steg, med gästerna, Kicki och sammanfattningen), insatsledaren som fattar kuppens beslut
  och gänget som väntar runt kvarteret när lastkajen är upptagen.
- **Regissören:** tagningarna för Stadsturen, ambulansen, helikoptern, personalen, flytten och hissbalken, och
  bevakaren som går på rast.
- Rättat: supportsamtalets citattecken, dörrhållningens repliker och lastens namn (`last_namn`).

Inget av detta ändrar simuleringen: `./tools/provfron.sh` är lika JS för alla sex styrlogikerna, normala dygn och
kaosdygn.

## Utgåvan

- Version 0.9 i `project()` i `CMakeLists.txt`, som `vers`-resurs och i filnamnen.
- Programikonen: tornet i trekvart (`src/mac/ikon.r`, gjord med `tools/ikon.py`), med BNDL och FREF; `hasBundle`
  sätts efter bygget (`tools/bundleflagga.py`).
- `tools/paketera.sh` gör `Tornet-<version>.bin` (MacBinary) och `.hqx` (BinHex, `tools/binhex.py`) med
  kontrollsummor. Spelet får ingen skivavbild: Disk Copy 4.2-formatet (`tools/diskcopy42.py`), det enda som
  Disk Copy 6.3 monterar av det vi kan göra här, rymmer 1440 kB, och Tornet är 1,45 MB. Att bygga med `-Os` gav
  1,27 MB men prövades bort: farten på en riktig Mac går före en skiva som sällan används. Skärmsläckaren får plats
  och har en egen skiva.
- Utgåvorna efter 0.9 får en bokstav, 0.9a, 0.9b och så vidare, tills `project()` höjs till 1.0 (`TORNET_BOKSTAV`,
  som också blir `vers`-resursens nonRelRev). `tools/slapp.sh` släpper nästa utgåva: provar kärnans
  kontrollsummor, bygger i `build-release/`, paketerar i `dist/<version>/`, skriver releasetexten och taggar och
  lägger upp releasen med `gh` efter en fråga. GitHub Actions kan inte bygga spelet: Retro68:s Docker-avbild har
  Multiversal i stället för Apples Universal Interfaces, och där saknas bland annat `QDOffscreen.h`, `Folders.h`
  och `Controls.h`. Universal Interfaces får inte läggas i repot, så utgåvorna byggs lokalt.

## Kvar

- En riktig Mac (steg 7, `docs/steg7.md`): kärnan och installationen är provade, och spelet ritar 14–15 bilder/s i fönstret
  (förut 2,4). Ljudet, talet och dimningen är bara provade i UTM, och ljudet och rösten har ingen hört.
- `node tools/textprov.mjs` hittar ett tjugotal mallar som inte finns som hela nycklar i den engelska tabellen.
  De byggs av flera delar och översätts del för del.
- Loggraden när ett fel återställs vid dygnsskiftet (`restoreFault`) är inte med: i JS kommer den bara vid en
  hård återställning, som appen inte har.
