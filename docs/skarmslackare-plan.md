# Plan: Tornet som skärmsläckare i Mac OS 9

Plan 2026-12-02. Bakgrunden står i `docs/skarmslackare.md` (vägarna, MacDim, Tornet vila och Tornet vakt) och i
`docs/egen-skarmslackare.md` (formerna, funktionerna och proven i UTM, med provprogrammen i `prov/skarmslackare/`).

Beslut 2026-12-02: **inga moduler.** Skärmsläckaren visar Tornet och inget annat. Den enda modul som finns är
Tornet vila, och ingen väntas skriva fler. Det kan läggas till senare utan att något som byggs nu ändras (se
*Senare* sist). Ingen kontrollpanel med INIT, som i MacDim.

## Målet

En användare drar två filer till Systemmappen. Sedan:

- startar Tornet efter vald tid, eller genast när musen ligger i ett valt hörn,
- slutar det vid mus eller tangent,
- startar det inte under helskärmsspel och film,
- kan skärmen dimmas före Tornet, eller i stället för det,
- ställs allt in i en kontrollpanel som ser ut som Mac OS 9:s egna.

Kärnan, ritningen och regissören rörs inte. Allt är skalet runt dem.

## Delarna

| Del | Filer | Typ / skapare | Var den ligger | Finns |
|---|---|---|---|---|
| **Vakten** | `src/mac/vakt.c`, `vakt.r` | `appe` / `TrnW` | Systemmappen:Tillägg | som `APPL` (provad i UTM) |
| **Tornet vila** | `src/mac/vila.c`, `vila.r` | `APPL` / `TrnV` | Systemmappen:Tillägg, bredvid vakten | ja (provad i UTM) |
| **Inställningarna** | `src/mac/vaktpanel.c`, `vaktpanel.r` (nya) | `APPC` / `TrnP` | Systemmappen:Kontrollpaneler | nej |
| **Gemensamt** | `src/mac/vaktprefs.c`, `vaktprefs.h` (nya) | – | länkas in i vakten och panelen | nej |

Vakten och Tornet vila hålls isär. Vakten är liten (322 kB) och går hela tiden, och Tornet vila tar 8 MB och körs bara
när skärmsläckaren är igång. Vakten startar Tornet vila med `LaunchApplication`, som nu.

Inställningarna sparas i *Tornet vakt prefs* i Preferences, en resurs `'TvPr'` 128 med en struct som börjar med ett
versionsnummer, så att den kan växa.

## Stegen

Varje steg slutar med ett prov i UTM (efter att ha stämt av att UTM är ledig) och en lokal commit. G4:an provas sist,
och först efter att användaren sagt ja.

### 1. Vakten som riktigt bakgrundsprogram (½ dag)

- `add_application(TornetVakt ... TYPE "appe")` i `CMakeLists.txt`.
- `vaktprefs.c`: läser och skriver *Tornet vakt prefs* (väntetid, hörn, dimning, undantag). Ersätter textfilen
  *Tornet vakt*.
- Tornet vila hittas bredvid vakten, som nu. Finns den inte där letar vakten efter skaparen `TrnV` i skrivbordsdatabasen
  (`PBDTGetAPPL`), så att den också hittas om den ligger någon annanstans.
- Reservavslut: märker vakten aktivitet medan Tornet vila kör och den inte har slutat på 2 sekunder, skickar vakten
  `aevt`/`quit`.
- **Klart när:** vakten och Tornet vila dras till Systemmappen i UTM och hamnar i Tillägg, vakten startar vid
  omstart (syns i `ps`), och Tornet vila startar efter väntetiden.

### 2. Heta hörn och undantag (½ dag)

- Heta hörn: ligger musen i hörnet *starta nu* i 1 sekund startar Tornet vila genast. I hörnet *aldrig* startar den
  inte alls. Hörnen gäller huvudskärmen. Vakten läser redan musens läge var tionde tick.
- Undantag: ingen start när menyraden är dold (`IsMenuBarVisible`), eller när ett program från en lista med
  skapare kör (förval QuickTime Player, `TVOD`). Program som anropar `UpdateSystemActivity` stoppar den redan av
  sig själva genom `GetLastActivity`.
- **Klart när:** i UTM startar `mouse 0 0` Tornet vila inom ett par sekunder, aldrig-hörnet hindrar den, och ett
  program som döljer menyraden hindrar den.

Steg 1 och 2 ensamma är endagsvarianten. Planen kan stanna där och fortsätta senare.

**Läge 2026-12-02: steg 1 och 2 är byggda och provade i UTM** (`src/mac/vakt.c`, `src/mac/vaktprefs.c`,
`tools/vaktprefs.py` för inställningsfilen tills panelen finns). Vakten (`appe`, 322 kB) och Tornet vila låg i
Tillägg, med väntetiden 30 s, uppe vänster *starta nu* och nere höger *aldrig*:

- Vakten startade av sig själv vid uppstarten och läste inställningsfilen.
- Väntetiden: Tornet vila startade efter 30 s. Musen avslutade den.
- Hörnet uppe vänster (`mouse 0 0`): Tornet vila startade efter ungefär en sekund. Musen avslutade den.
- Aldrig-hörnet (`mouse 799 599`): ingen start på 45 s.
- QuickTime Player igång: "startar inte (väntetiden): QuickTime Player kör".

Inte provat: undantaget för dold menyrad, reservavslutet (Tornet vila avslutade sig själv varje gång) och
läsningen genom skrivbordsdatabasen (Tornet vila låg bredvid vakten). En omstart av UTM hängde sig den första
gången vakten och Tornet vila låg i Tillägg och fick startas om för hand. Vakten hann inte skriva något i sin logg
då, och nästa start gick bra, så orsaken är okänd. Det behöver provas några gånger till innan utgåvan.

### 3. Inställningspanelen (1 dag)

- Ett vanligt program av typen `APPC` med ett enda fönster, som Mac OS 9:s egna kontrollpaneler:
  - väntetiden (popupmeny: 1, 2, 5, 10, 15, 30 minuter, aldrig),
  - de fyra hörnen (popupmeny per hörn: inget, starta nu, aldrig),
  - dimning (av, före Tornet, i stället för Tornet) och hur mörkt,
  - knappen *Prova*, som startar Tornet vila genast,
  - status: går vakten? Annars knappen *Starta vakten*.
- Sparar i *Tornet vakt prefs* och skickar en egen Apple-händelse (`TrnW`/`prfs`) till vakten, som läser om filen.
- Texterna på svenska i Mac Roman, med engelska via `sprak_en` om det är enkelt att ta med.
- **Klart när:** inställningar som görs i panelen i UTM gäller direkt i vakten utan omstart (syns i vaktens logg), och
  *Prova* startar Tornet vila.

**Läge 2026-12-02: steg 3 är byggt och provat i UTM** (`src/mac/vaktpanel.c`, `vaktpanel.r`, målet
`TornetVaktPanel`, `APPC`/`TrnP`, 22 kB). Panelen öppnades via Finder (`osa`; `open` hittar den inte via skaparen
förrän skrivbordsdatabasen känner den). Det fungerade:

- Fönstret med Appearance-tema, popupmenyerna och Apple-menyn. `RegisterAppearanceClient` måste anropas före
  `InitMenus`, annars ritades Apple-menyn inte.
- *Starta vakten* startade vakten, statusraden blev "Vakten går." och knappen gråades ut.
- Väntetiden och hörnen i popupmenyerna sparades, och vakten läste om filen direkt (`TrnW`/`prfs`).
- *Prova* startade Tornet vila genom vakten (`TrnW`/`prov`). Hörnet uppe vänster, satt i panelen, startade den.
- Reservavslutet slog först till för tidigt, eftersom klicket på *Prova* räknades som aktivitet. Nu räknas
  aktivitet först när Tornet vila har kört i två sekunder.

Inte sett än: hörnens etiketter som egna textrutor. Appearance kortade popuptitlarna ("Uppe"), så de är nu vanliga
textrutor bredvid popupmenyerna. Det kontrolleras vid nästa provomgång. Inte heller provat: panelen i Kontrollpaneler
efter att ha dragits till Systemmappen.

### 4. Dimning (½ dag, plus att någon ser det)

- `DSpContext_FadeGamma(NULL, procent, NULL)` från DrawSprocket, och tillbaka till 100 vid aktivitet. Det görs av
  vakten om DrawSprocket går att anropa från ett bakgrundsprogram (oprovat), annars av ett litet program som vakten
  startar. **Inte** `Control`/`Status` med `cscGetGamma`, som hängde UTM två gånger.
- **Klart när:** någon har sett med egna ögon att skärmen mörknar, i UTM-fönstret och på G4:an.
  `screenshot -` kan inte visa det, eftersom den läser bildminnet före gammatabellen.

**Läge 2026-12-02: steg 4 är byggt, men dimningen syns inte i UTM** (`DSpContext_FadeGamma(NULL, …)` i vakten,
DrawSprocketLib). Med väntetiden 20 s och 70 % mörker:

- Vakten gjorde rätt enligt loggen: `DrawSprocket: 0`, `dimmar till 30 %` efter 20 s, och med *Före Tornet* startade
  Tornet vila tolv sekunder senare. Med *I stället för Tornet* startade ingen Tornet.
- Men skärmen mörknade inte. I det andra provet tittade användaren hela minuten och såg ingen skillnad. I det första
  provet tolkades ett mörkt ögonblick som dimningen, men det var troligen Tornet vila, som målar skärmen svart när
  den startar.
- Troligen ignorerar UTM:s skärmdrivrutin gammatabellen. DrawSprocket svarar `noErr`, men inget händer.
  Utredningens prov med `cscGetGamma` direkt mot drivrutinen fick UTM att hänga sig, vilket pekar åt samma håll.
  **Dimningen måste provas på G4:an** (steg 6), efter användarens ja. Fungerar den inte där heller får dimningen
  göras på ett annat sätt, till exempel med ett svart halvgenomskinligt fönster, eller tas bort.

Ett `appe` går inte att öppna från Finder ("place the file in the Extensions folder and then restart"), och
testbänkens `open` vägrar också. Det startar bara vid uppstart. Därför provades vakten här som en kopia med typen
`APPL`. Panelens *Starta vakten* (`LaunchApplication`) startade däremot vakten som `appe` i steg 3. Hörnens etiketter
i panelen får nu plats. Inte provat: dimningen på G4:an (steg 6).

### 5. Installation och README (½ dag)

- En mapp i utgåvan: *Tornet vakt* (vakten), *Tornet vila*, *Tornet vakt* (panelen) och *Läs mig*. Den byggs med
  `tools/` till samma format som resten av utgåvan (se huvudsessionens arbete med installationen).
- README får avsnittet *Som skärmsläckare*: dra de tre till Systemmappen och starta om, eller dubbelklicka på vakten.
- Avinstallation: ta bort de tre och *Tornet vakt prefs*.
- **Klart när:** en ren UTM-installation går från utgåvan till en fungerande skärmsläckare enbart med stegen i README.

**Läge 2026-12-02: steg 5 är byggt och provat i UTM.** `tools/paketera.sh` gör `Tornet-skarmslackare-<v>.dsk`
(Disk Copy 4.2, 1440 kB) med *Tornet vakt*, *Tornet skärmsläckare*, *Tornet vila* och *Läs mig*
(`src/mac/las-mig-skarmslackare.txt`), och en BinHex-fil per program. README har avsnittet *Som skärmsläckare*.
En ren installation i UTM, som en användare gör den:

- Disk Copy monterade skivan. Vakten och panelen drogs med musen till Systemmappen. Finder frågade för vakten
  "Put 'Tornet vakt' into the Extensions folder?" och för panelen "…into the Control Panels folder?". Det betyder att
  en `APPC` också hamnar rätt, vilket tidigare var obekräftat. *Tornet vila* drogs till Program.
- Två omstarter gick bra (40 s). Vakten startade från Tillägg vid uppstarten.
- Första gången hittade vakten inte Tornet vila (fel −43). Skrivbordsdatabasen hade kvar poster för `TrnV` från
  kopior som hade tagits bort, och den första pekade på en fil som inte fanns. Nu går vakten och panelen igenom
  posterna tills de hittar en fil som finns. Efter det startade vakten Tornet vila ur Program efter väntetiden, och
  *Prova* i panelen i Kontrollpaneler gjorde det också.

Inte provat: BinHex-filerna (samma program som på skivan) och skärmsläckaren på G4:an.

### 6. Prov på G4:an (½ dag, efter användarens ja)

- Vakten: svarar Power Manager (`attr` i loggen), och räknas riktig mus och riktiga tangenter?
- Tornet vila i helskärm: skala och fart (`CopyBits` i skala 2), tillsammans med steg 7 i README.
- Dimningen.
- Energy Saver: släcker den skärmen medan Tornet vila går?

## Prov och risker

- **UTM delas:** stäm av med huvudsessionen före varje provomgång, en ssh-inloggning åt gången.
- **Städa efter varje prov:** ta vakten ur Tillägg igen (eller `ext off`), så att skärmsläckaren inte startar mitt i
  andras prov.
- **Ingen INIT och ingen `cdev`:** inget som laddas vid start och kan låsa Macen.
- **Obekräftat:** att Finder lägger en `APPC` i Kontrollpaneler när den dras till Systemmappen (TN1070 säger det
  bara om `appe`), att DrawSprocket-tonningen syns, och hur Power Manager beter sig på G4:an.

## Insats

| Steg | Insats |
|---|---|
| 1. Vakten som `appe`, prefs, reservavslut | ½ dag |
| 2. Heta hörn och undantag | ½ dag |
| 3. Inställningspanelen | 1 dag |
| 4. Dimning | ½ dag och att någon ser den |
| 5. Installation och README | ½ dag |
| 6. G4:an | ½ dag |
| **Summa** | **3–3½ dagar** |

## Städning efter steg 6

Beslut 2026-12-02: skärmsläckaren ligger kvar i tornet-os9, och städningen görs i en omgång när steg 3–6 är klara:

- `prov/skarmslackare/` (`provcdev`, `skarmprov`) tas bort. Resultaten står i `docs/egen-skarmslackare.md` och koden
  finns kvar i historiken.
- De tre dokumenten (`skarmslackare.md`, `egen-skarmslackare.md` och den här planen) slås ihop till ett: vad
  skärmsläckaren är, hur den installeras och hur den är byggd, och ett kort avsnitt om vad som valdes bort och varför.
- Filerna samlas eventuellt i `src/mac/skarmslackare/` (`vila`, `vakt`, `vaktpanel`, `vaktprefs`).

## Senare

Om skärmsläckaren någon gång ska visa annat än Tornet kan vakten låta användaren välja programmet i panelen, eller
välja bland flera program i en mapp. Inget som byggs nu behöver ändras för det, eftersom vakten redan startar ett
vanligt program och prefs har ett versionsnummer. Blir skärmsläckaren ett projekt för sig, för Mac OS 9 med Tornet
som en av flera, hör den troligen hemma i ett eget repo.
