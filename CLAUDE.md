# Tornet för Mac OS 9

Projektet avslutades 2026-12-04 med 0.9g, och repot är arkiverat. Filen är kvar som historik: den visar hur
arbetet med Claude gick till. Testbänken system9ssh, som filen hänvisar till, är inte publik.

Porten av Tornet (JS i `tornet/`, Thohig/tornet, ignoreras av git) till Mac OS 9.2.2 på PowerPC (provas i UTM med 9.2.1). README.md
beskriver bygget och planen. Upprepa inte README, hänvisa dit.

## Arbetssätt

- Skriv på svenska: i svar, i kommentarer och i allt som visas. Namn i koden får vara engelska som i
  JS-versionen, men utan å, ä och ö.
- JS-repot är facit och ändras aldrig. Data som finns där genereras med `tools/*.mjs` till `src/*.h`.
  Generera om i stället för att rätta en genererad fil för hand.
- Prova i UTM med `mac9 utm`, men kolla först att UTM är igång
  (`ssh -F ~/code/system9ssh/ssh_config -o ConnectTimeout=5 utm 'sshd status'`).
- Klicka och skriv i UTM över ssh: `mac9 utm --keep`, sedan `ssh -F ~/code/system9ssh/ssh_config utm 'click x y'`
  (skärmbildens koordinater; `key`, `drag`, `screenshot -` – se *Mus och tangentbord på distans* i system9ssh:s README).
- Macarna, vems de är och hur de nås står i `~/code/system9ssh/tools/macs.txt`. **Fråga alltid innan du
  ansluter till en Mac märkt `borrowed`**, också via dess `relay=`-värd. Ange alltid en Mac till `mac9`:
  utan namn går det till den som är märkt `default`, och den kan vara lånad. Det Claude ändrar på
  Macarna över ssh loggas (se *Ändringar på Macarna* i system9ssh:s README).
- Fråga innan du pushar: repot är publikt, och allt som pushas syns för alla.
- Utgåvor släpps med `tools/slapp.sh` (0.9a, 0.9b … tills användaren säger att 1.0 är redo). `--prova` går bra,
  men fråga innan skriptet körs utan det: det taggar, pushar och publicerar.
- Efter varje push till `main`: fråga om en ny utgåva ska släppas, med en rekommendation och skälet till den.
  Hämta först taggarna (`git fetch --tags origin`) och utgå från den senaste releasen på GitHub
  (`gh release list`), eftersom en annan session kan ha släppt en utan att den här kopian vet om det.
  Rekommendera en utgåva när spelet eller skärmsläckaren har ändrats sedan förra taggen (`src/`, `CMakeLists.txt`
  eller verktygen som bygger filerna), annars att vänta. Släpp som utkast, byt releasetexten mot en kort lista för spelare och
  publicera sedan.
- När en utgåva är publicerad: installera den i UTM i *Applications (Mac OS 9):Tornet* (ersätt den gamla;
  skrivbordets alias *Tornet* pekar dit), och fråga sedan om den ska installeras likadant på de andra Macarna (en lånad bara med
  ägarens ok). Alla Macar har samma ordning, och utvecklingsbyggen hör hemma i *Test Apps* (`mac9`), se `docs/utveckla.md`.
- Dokumentationen för spelare (README:s början, Läs mig, releasetexten) nämner bara Mac OS 9.2.2: inte UTM,
  emulatorer vid namn eller G4:an.
- Testbänkens kommandon och kodregler för Mac OS 9 står i `~/code/system9ssh/CLAUDE.md`: läs dem i stället
  för att gissa.

## Kodregler

- C89 (`-std=gnu89` för `snprintf`): inga `//`-kommentarer, deklarationer först i blocket.
- `WaitNextEvent` varje varv i huvudslingan, annars får sshd ingen tid.
- `src/rita.c` och annat som inte rör Mac OS hålls fritt från Toolbox, så att det går att bygga på macOS.
- Namn som krockar med Toolbox eller biblioteken får andra namn: `blend` (ett överföringsläge i QuickDraw) heter
  `blanda`, och `text` heter `rtext` – med namnet `text` länkades anropen från andra filer till något annat på
  PowerPC och ritade ingenting, utan varning. Korta globala namn är en risk; håll dem `static` när det går.
- Rita i offscreen-GWorlden `bild` och kopiera till fönstret med `CopyBits`. Före `CopyBits` ska förgrunden
  vara svart och bakgrunden vit.
- Färg med `RGBForeColor`. Text som visas på Macen är Mac Roman: skriv å, ä och ö som `\x8C`, `\x8A` och `\x9A`.
- Rita bara om det som ändrats, eftersom hela fönstret varje bild är för långsamt på G4:an.
