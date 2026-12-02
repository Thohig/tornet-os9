# Plan: ett eget skärmsläckarsystem för Mac OS 9

Plan 2026-12-02 för förslag 3: en skärmsläckare i MacDims anda, men byggd av program i stället för en kontrollpanel
med INIT. Bakgrunden står i `docs/skarmslackare.md` (vägarna, MacDim, Tornet vila och Tornet vakt) och i
`docs/egen-skarmslackare.md` på grenen `claude/nice-raman-7674af` (formerna, modulformatet, funktionerna och proven
i UTM). Den grenen behöver slås ihop hit innan arbetet börjar, eller läsas där.

## Målet

En användare drar två filer till Systemmappen och lägger modulerna i en mapp. Sedan:

- startar skärmsläckaren efter vald tid, eller genast när musen ligger i ett valt hörn,
- visar en modul i taget (Tornet vila är den första), vald i tur och ordning eller slumpvis,
- slutar vid mus eller tangent, och modulen avslutas även om den inte lyssnar själv,
- startar inte under helskärmsspel och film,
- kan dimma skärmen i stället för, eller före, modulen,
- ställs in i en kontrollpanel som ser ut som Mac OS 9:s egna.

Kärnan, ritningen och regissören rörs inte. Allt är skalet runt dem.

## Delarna

| Del | Fil | Typ / skapare | Var den ligger | Finns |
|---|---|---|---|---|
| **Vakten** | `src/mac/vakt.c`, `vakt.r` | `appe` / `TrnW` | Systemmappen:Tillägg | som `APPL` (provad i UTM) |
| **Inställningarna** | `src/mac/vaktpanel.c`, `vaktpanel.r` (nya) | `APPC` / `TrnP` | Systemmappen:Kontrollpaneler | nej |
| **Modulerna** | t.ex. `src/mac/vila.c` | `APPL` | mappen *Tornet moduler* | Tornet vila (provad i UTM) |
| **Gemensamt** | `src/mac/vaktprefs.c`, `vaktprefs.h` (nya) | – | länkas in i vakten och panelen | nej |

Preferensfilen *Tornet vakt prefs* i Preferences delas av vakten och panelen. Modulmappen *Tornet moduler* ligger i
Preferences, eftersom vakten ligger i Tillägg och inte har någon egen mapp att leta i. Panelen kan öppna den i
Finder.

## Stegen

Varje steg slutar med ett prov i UTM (efter att ha stämt av att UTM är ledig) och en lokal commit. G4:an provas sist,
och först efter att användaren sagt ja.

### 1. Vakten som riktigt bakgrundsprogram (½ dag)

- `add_application(TornetVakt ... TYPE "appe")` i `CMakeLists.txt`.
- `vaktprefs.c`: läs och skriv *Tornet vakt prefs* (en resurs `'TvPr'` 128 med en struct med versionsnummer).
  Inställningarna är väntetid, heta hörn, modulläge (tur och ordning eller slump), valda moduler, dimning och
  undantag. Ersätter textfilen *Tornet vakt*.
- Modulen hittas i *Tornet moduler* i stället för i vaktens egen mapp. Finns mappen inte skapas den.
- **Klart när:** vakten dras till Systemmappen i UTM, hamnar i Tillägg, startar vid omstart (syns i `ps`) och startar
  Tornet vila ur modulmappen efter väntetiden.

### 2. Moduler (½–1 dag)

- Läs modulmappen vid start och när dess ändringsdatum ändras: filer av typen `APPL` och alias till sådana
  (`ResolveAliasFile`).
- Välj i tur och ordning eller slumpvis bland de valda (alla om inget är valt). Kom ihåg den senaste i prefs.
- Frivillig resurs i modulen, `'TvMd'` 128: fyra byte med flaggor (*dimma inte samtidigt*, *bara PowerPC*, *har
  inställningar*). Formatet är vårt eget och beskrivs i `docs/skarmslackare-moduler.md` (ny), så att andra kan
  skriva moduler. Tornet vila får en `'TvMd'` i stället för `'MDim'`.
- Reservavslut: märker vakten aktivitet medan modulen kör skickar den `aevt`/`quit` till modulen. Svarar den inte
  på 5 sekunder loggas det.
- **Klart när:** två moduler i mappen (Tornet vila och en liten provmodul som fyller skärmen med en färg) växlar i
  tur och ordning. Provmodulen avslutas av vaktens `quit` fast den inte själv lyssnar på musen.

### 3. Heta hörn och undantag (½ dag)

- Heta hörn: ligger musen i det valda "start nu"-hörnet i 1 sekund startar modulen genast. I "aldrig"-hörnet
  startar den inte alls. Hörnen gäller huvudskärmen.
- Undantag: starta inte när menyraden är dold (`IsMenuBarVisible`), eller när ett program från en lista med skapare
  kör (förval: QuickTime Player `TVOD`). Program som anropar `UpdateSystemActivity` stoppar den redan av sig själva
  genom `GetLastActivity`.
- **Klart när:** i UTM startar `mouse 0 0` modulen inom ett par sekunder, `mouse 799 599` (aldrig-hörnet) hindrar
  den, och ett program som döljer menyraden hindrar den.

### 4. Inställningspanelen (1–2 dagar)

- Ett vanligt program av typen `APPC` med ett fönster utan meny utöver Arkiv, som Mac OS 9:s egna kontrollpaneler.
  Fönstret innehåller:
  - väntetiden (popupmeny: 1, 2, 5, 10, 15, 30 minuter, aldrig),
  - de fyra hörnen (popup per hörn: inget, starta nu, aldrig),
  - en lista över modulerna med kryssrutor, tur och ordning eller slump, och knapparna *Prova*, *Inställningar…*
    (för moduler med flaggan) och *Öppna modulmappen*,
  - dimning (av, före modulen, i stället för modulen) och hur mörkt,
  - status: kör vakten? Annars knappen *Starta vakten*.
- Sparar i *Tornet vakt prefs* och skickar en egen Apple-händelse (`TrnW`/`prfs`) till vakten, som läser om filen.
- Texterna på svenska i Mac Roman, med engelska via `sprak_en` om det är enkelt att ta med.
- **Klart när:** inställningar som görs i panelen i UTM gäller direkt i vakten utan omstart (syns i vaktens logg), och
  *Prova* startar den markerade modulen.

### 5. Dimning (½ dag, plus G4-provet)

- Dimningen görs av ett litet program, eller av vakten själv om DrawSprocket går att anropa från ett
  bakgrundsprogram (oprovat). Det används `DSpContext_FadeGamma(NULL, procent, NULL)` och sedan tillbaka till 100
  vid aktivitet. **Inte** `Control`/`Status` med `cscGetGamma`, som hängde UTM två gånger.
- **Klart när:** någon har sett med egna ögon att skärmen mörknar, i UTM-fönstret och på G4:an.
  `screenshot -` kan inte visa det, eftersom den läser bildminnet före gammatabellen.

### 6. Installation och README (½ dag)

- En mapp i utgåvan: *Tornet vakt* (appe), *Tornet vakt* (APPC, panelen), *Tornet moduler* med Tornet vila, och
  *Läs mig*. Den byggs med `tools/` till en `.dsk`/`.bin` som resten av utgåvan (se huvudsessionens arbete med
  installationen).
- README får avsnittet *Som skärmsläckare*: dra de två till Systemmappen, lägg modulmappen i Preferences, eller låt
  panelen göra det.
- Avinstallation: ta bort de två och *Tornet vakt prefs*.
- **Klart när:** en ren UTM-installation går från utgåvan till en fungerande skärmsläckare enbart med stegen i
  README.

### 7. Prov på G4:an (½ dag, efter användarens ja)

- Vakten: svarar Power Manager (`attr` i loggen) och räknas riktig mus och riktiga tangenter?
- Tornet vila i helskärm: skala och fart (`CopyBits` i skala 2), ihop med steg 7 i README.
- Dimningen.
- Energy Saver: släcker den skärmen medan Tornet vila går?

## Prov och risker

- **UTM delas:** stäm av med huvudsessionen före varje provomgång, en ssh-inloggning åt gången.
- **Inget i Systemmappen utan att städa:** efter varje prov tas vakten ur Tillägg igen (eller `ext off`), så att
  skärmsläckaren inte startar mitt i andras prov.
- **Ingen INIT och ingen `cdev`:** inget som laddas vid start och kan låsa Macen.
- **Obekräftat:** att Finder lägger en `APPC` i Kontrollpaneler när den dras till Systemmappen (TN1070 säger det
  bara om `appe`), att DrawSprocket-tonningen syns, och hur Power Manager beter sig på G4:an.
- **Ett beslut som behövs:** om skärmsläckaren ska ligga kvar i tornet-os9, eller flyttas till ett eget repo när
  den är allmän nog för andras moduler. Planen förutsätter tornet-os9 tills vidare.

## Insats

| Steg | Insats |
|---|---|
| 1. Vakten som `appe`, prefs, modulmapp | ½ dag |
| 2. Moduler, `'TvMd'`, reservavslut | ½–1 dag |
| 3. Heta hörn och undantag | ½ dag |
| 4. Inställningspanelen | 1–2 dagar |
| 5. Dimning | ½ dag och G4-provet |
| 6. Installation och README | ½ dag |
| 7. G4:an | ½ dag |
| **Summa** | **4–5½ dagar** |

Steg 1 och 3 ensamma ger endagsvarianten (förslag 2). Planen kan stanna där och fortsätta senare.
