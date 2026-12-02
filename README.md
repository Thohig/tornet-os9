# Tornet för Mac OS 9

[Tornet](https://github.com/Thohig/tornet), skyskrapan med åtta hissar i 16-bitars pixelgrafik, som ett
eget program för Mac OS 9.2.1 och 9.2.2 på PowerPC. JS-versionen är facit: den ändras inte, och porten
ska bete sig som den.

**Läge:** steg 3. Huset lever: simuleringen (`src/karna`, exakt samma lugna dygn som JS-versionen) går i realtid,
och hisskorgarna med passagerarna, linorna och folket i hallarna ritas ovanpå stillbilden. Mellanslag = paus,
1 / - och 2 / + = fart (1/4x till 2x), ett klick följer en hiss, en person eller en våning, Esc slutar följa. Klockan
och farten står i fönstrets titel. Hallarna ritas varje bildruta som i JS: inredningen, entrén med karuselldörr och
reception, rulltrappan, driftcentralen, personalrummet, perrongen med tåget, gallren när det har stängt,
kvällsljuset och våningsdisplayerna. Himlen (sol, måne, stjärnor och moln bakom huset), taket med skylten,
maskinrummet och masten, terrassen, gondolen, hissbalken, VIP-helikoptern, snön en kall dag, gatan med
fotgängare, bilarna på rampen och bilarna vid lastkajen finns också. Incidenterna, bubblorna, ljud och panelen
saknas än.

## Installera

**Krav:** Mac OS 9.2.1 eller 9.2.2 på en PowerPC-Mac (G3 eller G4), eller i en emulator som kör Mac OS 9.2.
Programmet vill ha 8 MB minne (minst 6 MB) och en skärm på 800×600 eller mer, helst i tusentals färger.

Under [Releases](https://github.com/Thohig/tornet-os9/releases) finns samma program i tre former:

| Fil | Vad | Passar |
|---|---|---|
| `Tornet-<version>.hqx` | BinHex, ren text | En riktig Mac: tål alla överföringar |
| `Tornet-<version>.bin` | MacBinary | En riktig Mac, om filen förs över oförändrad |
| `Tornet-<version>.dsk` | Diskett på 1440 kB i Disk Copy 4.2-format | Disk Copy på Macen |
| `Tornet-<version>.sha256` | Kontrollsummor | |

### 1. Ladda ner på en modern dator

Webbläsarna i Mac OS 9 klarar inte GitHubs https, så hämta filen på en vanlig dator och för över den
därifrån. Packa inte upp `.hqx` eller `.bin` på den moderna datorn: då försvinner resursgrenen och ikonen.

### 2. En riktig Mac

För över `.hqx` (eller `.bin`) som den är, till exempel med en USB-sticka eller CD, en FTP- eller AFP-server på
nätet, eller en enkel webbserver på den moderna datorn (`python3 -m http.server` i mappen, och sedan
`http://<datorns adress>:8000/` i Internet Explorer eller Netscape på Macen). Dra filen till StuffIt
Expander (följer med Mac OS 9 under *Internet Utilities*) eller dubbelklicka på den. Ut kommer programmet
**Tornet** med tornets ikon; dubbelklicka för att starta.

Har du hellre skivan: för över `.dsk` och dubbelklicka på den, så monterar Disk Copy (*Utilities*) den.
Första gången frågar Disk Copy om licensen. Skivan **Tornet** kommer upp på skrivbordet; programmet startar
därifrån, eller kopiera det till hårddisken. Behåll ändelsen `.dsk`: Mac OS 9 ger då filen typen `dImg`, som
Disk Copy kräver. Säger Disk Copy att filen är skadad (fel -39) har filen fått fel typ, till exempel som `.img`.
Byt namn till `.dsk` innan den förs över, eller ta `.hqx` i stället.

### 3. En emulator

- **SheepShaver:** för över `.hqx` via den delade mappen (*Unix Root*) och dra den till StuffIt Expander.
- **QEMU** (`-M mac99`): enklast är att lägga `.hqx` på en CD-skiva som Mac OS 9 kan läsa
  (`hdiutil makehybrid -hfs -o tornet.iso mapp/` på macOS) och starta med `-cdrom tornet.iso`, och sedan
  dra den till StuffIt Expander. `.dsk` fungerar inte som enhet i QEMU.
- **UTM:** som QEMU (UTM kör QEMU). Lägg till ISO-filen som CD-enhet under *Drives*, eller hämta `.hqx`
  från den moderna datorn med webbläsaren i Mac OS 9 (värddatorn nås på `http://10.0.2.2:8000/` med
  `python3 -m http.server`).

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

1. Dra **Tornet vakt** och **Tornet skärmsläckare** till Systemmappen (den stängda mappikonen) och svara OK när
   Mac OS frågar om de ska läggas där de hör hemma. Hamnar *Tornet skärmsläckare* inte i Kontrollpaneler, dra
   den dit.
2. Lägg **Tornet vila** var som helst på hårddisken.
3. Starta om. Eller öppna *Kontrollpaneler > Tornet skärmsläckare* och klicka på *Starta vakten*: vakten går
   inte att starta med dubbelklick, eftersom den är ett tillägg.
4. Ställ in tiden och hörnen i kontrollpanelen. Ändringar gäller direkt.

Skärmsläckaren startar inte när ett spel eller en film visas i helskärm, eller när QuickTime Player är öppen.
Dimningen fungerar inte i UTM. Ta bort den genom att ta bort de tre programmen och *Tornet vakt prefs* i
Preferences, och starta om. Hur den är byggd står i `docs/skarmslackare-plan.md`.

## Bygga och prova

Det behövs Retro68 för PPC i `~/git/Retro68-build` och testbänken i `~/code/system9ssh` (se dess README).

```bash
mac9 --utm                  # bygg, installera och kör i UTM (9.2.1), skärmbild och logg i out/
mac9 --utm --seconds 20     # kör längre före skärmbilden
```

`mac9` utan `--utm` kör på G4:an (9.2.2).

Programmet skriver sin logg till `Tornet log` i Preferences, och `mac9` hämtar den till `out/log.txt`.

Paketet för en release (`.bin`, `.hqx` och `.dsk` med versionen i namnet, i `dist/`) görs ur bygget.
Versionen står bara i `project()` i `CMakeLists.txt` och hamnar både i filnamnen och i programmets
`vers`-resurs (Visa info i Findern):

```bash
cmake --build build && tools/paketera.sh
```

Skriptet kontrollerar att skivan och BinHex-filen innehåller samma program som `build/Tornet.bin`, med
`hasBundle` satt så att ikonen syns. Är skärmsläckaren byggd (`TornetVakt`, `TornetVila`, `TornetVaktPanel`) gör
det också dess diskett och BinHex-filer, med de svenska namnen. `docs/release-flode.yml` är ett förslag till GitHub Actions som gör
samma sak när en tagg pushas.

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
| 7 | Prov på G4:an, fart, en färdig version |

Allt utom mobilläget ska med. Fönstret är byggt för 800×600 eller mer.
