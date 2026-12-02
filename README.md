# Tornet för Mac OS 9

[Tornet](https://github.com/Thohig/tornet), skyskrapan med åtta hissar i 16-bitars pixelgrafik, som ett
eget program för Mac OS 9.2.2 på PowerPC. JS-versionen är facit: den ändras inte, och porten ska bete sig som den.

Huset lever ett dygn i taget med hissarna, passagerarna, personalen, stamgästerna och besökarna, från gatan och
perrongen nere till taket med gondolen och helikoptern. Incidenterna (brand, vattenläcka, linbrott, storm och fler)
kommer som kort med val, och driftchefen och regissören tar hand om huset om du låter dem. Ett klick följer en hiss,
en person eller en våning, och panelen visar registret, loggen, inställningarna och dagens resultat. Spelet har ljud,
musik och tal, och finns på svenska och engelska.

## Installera

**Krav:** Mac OS 9.2.2 på en PowerPC-Mac.
Programmet vill ha 8 MB minne (minst 6 MB) och en skärm på 800×600 eller mer, helst i tusentals färger.

Den senaste utgåvan finns under [Releases](https://github.com/Thohig/tornet-os9/releases/latest). Fram till 1.0 får
utgåvorna en bokstav efter versionen (0.9a, 0.9b …); ta den senaste. Spelet finns i två former:

| Fil | Vad | Passar |
|---|---|---|
| `Tornet-<version>.hqx` | BinHex, ren text | Alla sätt att föra över filen |
| `Tornet-<version>.bin` | MacBinary | När filen förs över oförändrad |
| `Tornet-<version>.sha256` | Kontrollsummor | |

### 1. Ladda ner på en modern dator

Webbläsarna i Mac OS 9 klarar inte GitHubs https, så hämta filen på en vanlig dator och för över den
därifrån. Packa inte upp `.hqx` eller `.bin` på den moderna datorn: då försvinner resursgrenen och ikonen.

### 2. För över till Macen

För över `.hqx` (eller `.bin`) som den är, till exempel med en USB-sticka eller CD, en FTP- eller AFP-server på
nätet, eller en enkel webbserver på den moderna datorn (`python3 -m http.server` i mappen, och sedan
`http://<datorns adress>:8000/` i Internet Explorer eller Netscape på Macen). Dra filen till StuffIt
Expander (följer med Mac OS 9 under *Internet Utilities*) eller dubbelklicka på den. Ut kommer programmet
**Tornet** med tornets ikon; dubbelklicka för att starta.

Någon skivavbild finns inte för spelet: det formatet som Disk Copy i Mac OS 9 monterar rymmer högst 1440 kB,
och Tornet är större.

Det går också i en emulator som kör Mac OS 9.2.2: för över `.hqx` på det sätt emulatorn erbjuder, till exempel
en delad mapp eller en CD-avbild, och dra den till StuffIt Expander.

Ikonen syns inte? Findern bygger då om skrivbordsdatabasen om du håller ned Kommando och Alternativ
när Macen startar.

## Som skärmsläckare

Tornet kan visa skyskrapan på hela skärmen när datorn har stått orörd en stund, med regissören som klipper mellan
det som händer i huset. Flytta musen eller tryck på en tangent, så försvinner den. Mac OS 9 har ingen egen
skärmsläckare, så den består av tre små program:

| Program | Vad | Var det ska ligga |
|---|---|---|
| **Tornet vakt** | märker när datorn står orörd och startar Tornet vila (några hundra kB) | Systemmappen: Tillägg |
| **Tornet skärmsläckare** | inställningarna: väntetid, heta hörn och dimning | Systemmappen: Kontrollpaneler |
| **Tornet vila** | Tornet på hela skärmen, utan panel (8 MB när den visas) | var som helst |

Under Releases finns de på en egen diskett, `Tornet-skarmslackare-<version>.dsk`, och som BinHex-filer
(`Tornet-vakt-`, `Tornet-skarmslackare-panel-` och `Tornet-vila-<version>.hqx`). Disketten har en *Läs mig*.
Dubbelklicka på `.dsk`, så monterar Disk Copy (*Utilities*) den; första gången frågar Disk Copy om licensen.
Behåll ändelsen `.dsk`: Mac OS 9 ger då filen typen `dImg`, som Disk Copy kräver. Säger Disk Copy att filen är
skadad (fel -39) har den fått fel typ, till exempel som `.img`. Byt namn till `.dsk` innan den förs över, eller ta
BinHex-filerna i stället.

1. Dra **Tornet vakt** och **Tornet skärmsläckare** till Systemmappen (den stängda mappikonen) och svara OK när
   Mac OS frågar om de ska läggas där de hör hemma. Hamnar *Tornet skärmsläckare* inte i Kontrollpaneler, dra
   den dit.
2. Lägg **Tornet vila** var som helst på hårddisken.
3. Starta om. Eller öppna *Kontrollpaneler > Tornet skärmsläckare* och klicka på *Starta vakten*: vakten går
   inte att starta med dubbelklick, eftersom den är ett tillägg.
4. Ställ in tiden och hörnen i kontrollpanelen. Ändringar gäller direkt.

Skärmsläckaren startar inte när ett spel eller en film visas i helskärm, eller när QuickTime Player är öppen.
Dimningen fungerar inte i alla emulatorer. Ta bort den genom att ta bort de tre programmen och *Tornet vakt prefs* i
Preferences, och starta om. Hur den är byggd står i `docs/skarmslackare.md`.

## Bygga och prova

Det behövs [Retro68](https://github.com/autc04/Retro68) byggt för PowerPC:

```bash
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=<Retro68-build>/toolchain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake
cmake --build .
```

Programmet skriver sin logg till `Tornet log` i Preferences. Hur det provas under utvecklingen står i
`docs/utveckla.md`.

En utgåva släpps med ett kommando, från `main` när allt är committat och pushat:

```bash
tools/slapp.sh --prova     # bygg och paketera i dist/<version>/, utan tagg och release
tools/slapp.sh             # dessutom tagg och release på GitHub, efter en fråga
```

Versionen står bara i `project()` i `CMakeLists.txt`. Mellan två versioner får utgåvorna en bokstav, 0.9a, 0.9b och
så vidare: skriptet tar nästa bokstav efter den högsta taggen, och när `project()` höjs till 1.0 blir nästa utgåva
1.0. Versionen hamnar i filnamnen och i programmets `vers`-resurs (Visa info i Findern). Skriptet kontrollerar
kärnans kontrollsummor, bygger i `build-release/` och skriver releasetexten med ändringarna sedan förra taggen
(`dist/<version>/release.md`, som går att redigera före svaret). Paketeringen sköts av `tools/paketera.sh`, som också
går att köra för sig efter `cmake --build build`.

Ritkoden (`src/rita.c`, `src/rita_liv.c`) och kärnan (`src/karna`) är ren C utan Toolbox och går att prova på
macOS. `tools/stillbild.c` skriver huset till en bild och `tools/ogonblick.c` ett ögonblick ur dygnet med korgar och
folk (`build-host/ogonblick 101 8.5 > build-host/ogonblick.ppm`, frö och klockslag):

```bash
mkdir -p build-host
cc -std=gnu89 -Wall -Isrc -o build-host/stillbild tools/stillbild.c src/rita.c -lm
build-host/stillbild 12 > build-host/huset.ppm && sips -s format png build-host/huset.ppm --out build-host/huset.png
```

## Generera ur JS-versionen

Data som finns i JS-versionen skrivs inte om för hand, utan genereras till headers i `src/` som checkas in.
Bygget behöver därför varken Node eller JS-versionen.

JS-versionen ligger i `tornet/`, som git ignorerar. Repot är arkiverat, så `main` ändras inte; vilken commit
headers genererades ur står överst i dem.

```bash
gh repo clone Thohig/tornet tornet      # en gång
node tools/palett.mjs                   # src/palett.h: paletten och de andra färgerna
node tools/huset.mjs                    # src/huset.h: mått, våningar, hissar, himlen och typsnittet
```

JS-versionen körs i webbläsaren med `python3 serve.py` i `tornet/` (<http://localhost:8123>), till exempel
`?seed=1&h=12&follow=E` för att jämföra med samma klockslag.

## Planen

| Steg | Mål |
|---|---|
| 0 | Repot, bygget och ett fönster med paletten ✓ |
| 1 | Huset står: stillbild av alla 19 våningar från `BUILDING`, rullning ✓ |
| 2 | Kärnan: ett lugnt dygn i C, exakt som JS för samma frö (plan och läge i `docs/steg2.md`) ✓ |
| 3 | Kärnan och skalet tillsammans: huset lever, följa, paus och hastighet ✓ |
| 4 | Incidenterna: 100 normala och 30 kaosdygn exakt som JS, och i bilden (plan och läge i `docs/steg4.md`) ✓ |
| 5 | Driftchefen, regissören, HUD:en, svenska och engelska (plan och läge i `docs/steg5.md`) ✓ |
| 6 | Ljud, musik och tal (läge i `docs/steg6.md`) ✓ |
| – | Genomgången mot JS-versionen efter steg 6: panelen, starten, loggen, utgåvan (`docs/efter-steg6.md`) ✓ |
| – | Utgåvorna 0.9a, 0.9b … med `tools/slapp.sh`, fram till 1.0 ✓ |
| 7 | Prov på en riktig Mac, fart, en färdig version |

Allt utom mobilläget ska med. Fönstret är byggt för 800×600 eller mer.
