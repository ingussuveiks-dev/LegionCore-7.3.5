# Trīs 10 × 10 kvesta pārbaudes kārtas

Pēc turpmākajām servera pārbaudēm no sākotnējiem 115 ierakstiem palikuši **0 atvērti**. Šīs lapas tabula rāda stāvokli pēc sākotnējām trim kārtām. [Pēdējo 92 ierakstu audits](quest-open-92-follow-up-2026-12-17.md)

Atlasīti 300 atšķirīgi ieslēgti kvesti no 1.–100. līmeņa uzdevumu kataloga. Katra kārta aptver desmit grupas ar desmit kvestiem. Atlasītie ID nepārklājas ar iepriekšējām Markdown audita tabulām. Šajā izlasē izmantota darba bāze, Legion 26972 klienta dati, TDB 735.00 un attiecīgajiem gadījumiem vietējais SkyFire vai jaunākas TrinityCore bāzes arhīvs.

| Kārta | Kvesti | Pārbaudīti ar šīs kārtas labojumu | Pārbaudīti ar esošajiem datiem | Iepriekšējās servera pārbaudes | Atrasta pamata saite vai priekšmeta avots | Atvērti |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [1. kārta](quest-ten-by-ten-2026-12-17-1.md) | 100 | 0 | 0 | 26 | 2 | 72 |
| [2. kārta](quest-ten-by-ten-2026-12-17-2.md) | 100 | 7 | 2 | 17 | 33 | 41 |
| [3. kārta](quest-ten-by-ten-2026-12-17-3.md) | 100 | 0 | 0 | 0 | 98 | 2 |

### Šajā kārtā pārbaudītie labojumi

- Pandaria atjaunoti Ang Thunderfoot un Boss-Lady Trixel. Pārbaudīta **29909** un **32137** pieņemšana un nodošana. [Pandaria saņēmēji](pandaria-quest-receivers-2026-12-17.md)
- Twilight Highlands atjaunoti Calen un Countess Verrall. Pārbaudīti **27485**, **27486**, **27564** un **27660**. [Twilight Highlands saņēmēji](twilight-highlands-receivers-2026-12-17.md)
- Azshara atjaunots Friz un izlidošanas fāze. Pārbaudīta **28849** nodošana un **26388** piedāvājums. [Twilight Skies](twilight-skies-friz-2026-12-17.md)

Vēl divi ceļi izgāja izolēto pārbaudi ar esošajiem datiem. **14478** sākas pie oriģinālā Wrenchmen plakāta un tiek nodots Commander Molotov. Pārbaudīts arī Alianses liegums. **41395** pieņem pēc 41394, ieskaita Wilson 206028/104099 un izmanto attālināto nodošanu. Šajā testā 41394 atlīdzības stāvoklis bija sagatavots un tika pārbaudīta nodošanas pakete, savukārt pasta saņemšana paliek atsevišķa pārbaude. [Pārbaudes kods](../../tools/tests/NativeQuestAuditTravel.cpp)

Pēc sākotnējām kārtām bija atvērti **115** audita ieraksti. Detalizētais saraksts ir katras kārtas beigās. 72 ierakstiem trūka galvenokārt mērķa ieskaites, 41 ierakstā vēl bija jāizseko saņēmēja parādīšanās, fāze vai pārējais kvesta ceļš, un **37644/37645** vēl bija jāizseko 116378 iegūšanas ceļš caur garnizona petu kaujām. Pilna klienta izspēle paliek atsevišķa pārbaude.

Visas trīs migrācijas RELEASED. Katra darba servera pārbaude sasniedza gatavību un pabeidza darbu ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Vecais jauktais DBErrors.log saglabāts. Darba izpildfails palika ar SHA-256 701200F744AD75E0C4B515A73A650E405083AF00FFA9F9102108DC77A8AD9F53.

Pārbaudes arhīvā build-extractors/bin/Release/fixed/2026-12-17-three-ten-by-ten saglabāti 238 faili ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir 9B858BC9BB383B77C82A7A57EA200148CB5FB8D99B9366EAE39EED70A49E716D. Izolētais MariaDB beidza darbu ar kodu 0, un kanoniskā Crashes mape bija tukša. Esošais jauktais DBErrors.log ir 15 659 baitus garš.

Automātiskā izpildes politika noraidīja pārbaudes būvju dzēšanu. Atsevišķajā tīrīšanas manifestā uzskaitīti 16 precīzi pārbaudīti kompilēšanas un sasaistes faili ar kopējo apjomu 605 625 165 baiti. Pagaidu faili pagaidām saglabāti.
