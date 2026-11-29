# 5. 10×10 SmartAI pāreju audits

2026. gada 28. novembrī padziļināti pārbaudītas 100 pārejas 28 tēliem 1.–20. līmeņa zonās. No atlases izslēgti 133 tēli no pirmajām četrām partijām. Visām 342 atlikušajām kandidātpārejām bija strukturāli derīgs turpinājums. Atlasītajās ķēdēs atrastas sešas problēmas. [Pirmais audits](early-smartai-ten-by-ten-2026-11-28.md), [otrais audits](early-smartai-ten-by-ten-02-2026-11-28.md), [trešais audits](early-smartai-ten-by-ten-03-2026-11-28.md), [ceturtais audits](early-smartai-ten-by-ten-04-2026-11-28.md)

## Atradnes

- **King of Centaur Mountain (13995).** Gorgal `34634` pēc piektā maršruta punkta ar `65804` uzstāda Horde karogu `195148`. Saraksts `3463401` izsauc trīs Kolkar viļņus un Kurak `34635`. Kurak `JUST_SUMMONED` pāreja `2→3` sāk uzbrukumu izsaucējam un tūlīt nosūta tam `SET_DATA(1, 1)`. Native `SmartAI::IsSummonedBy` šim notikumam padod pašu izsaucēju Gorgal. Viņa `DATA_SET` rinda `5` ieslēdz tūlītēju pazušanu. Tā var noņemt aizsargājamo tēlu, kamēr Kurak vēl ir dzīvs. Kvesta mērķis ir Kurak nāve, uzdevuma teksts prasa aizsargāt Gorgal. Pārskatīti visa 1:45 spēles ieraksta kadri ik pēc četrām sekundēm. Redzama pieņemšana, gājiens, Kolkar viļņi, Kurak cīņa ar Gorgal klāt un iznākums. [Spēles ieraksts](https://www.youtube.com/watch?v=4n2vISi1nX8), [Labojuma pārbaude](king-of-centaur-mountain-2026-11-28.md)
- **Club Foote (14034).** Izvēlnes `10556/0` ceļš `34754:0→1→2` pēc sitiena animācijas mēģina iedot Ship Schematics `46827` un pēc tam izsauc Foote nāvi. `SMART_ACTION_ADD_ITEM` neizmanto `Player::AddItem` atgriezto vērtību. Ar pilnām somām spēlētājs var palikt bez priekšmeta, kamēr Foote iet bojā. Foote šablonam `lootid` ir 0, un `46827` nav atrasts tiešajās tēlu laupījuma rindās. Tas pats izvēles notikums atsevišķi sūta `DATA(1,1)` Sashya, kas izsauc divus `34707`. Arī šī darbība nav piesaistīta priekšmeta saņemšanai. [Labojuma pārbaude](club-foote-2026-11-29.md)
- **Stone Cold (14165).** Horzak `35091` atjauninājums sāk sūtīt pēc sekundes un turpina reizi trijās sekundēs `DATA(0,1)` tuvumā esošam Mountainfoot Miner `35257`. Miner pāreja `6→7→8` izsauc kvesta pabeigšanu un noņem `67032` visiem spēlētājiem piecu jardu diapazonā, pēc tam noņem pašu miner. Pabeigšanai vajag aktīvu žurnāla ierakstu, bet skripts nepārbauda, kurš nesa šo konkrēto miner. Native `67032` uzstāda transportlīdzekļa ID `464`, ko pāreja varētu izmantot nesēja pārbaudei. `67362` atsevišķā Refleshification `14194` ieskaite prasa astoņus `35375` mērķus. Abi kvesti izmanto to pašu tēlu. [Labojuma pārbaude](stone-cold-2026-11-29.md)
- **Azsharite Experiment Number Two (14388).** Gormungan `36297` izvēlnei `10780/2` vajag aktīvu kvestu un `68710` samazināšanas auru. Žurkas `36437` iekāpšanas klikšķim ir savs aktīvā kvesta nosacījums. Tomēr sarunas ķēde uzreiz izpilda `KILL_UNIT` žurkām piecu jardu diapazonā, pārbauda tikai tuvumu un tad izsauc `36438` ieskaiti. `KILL_UNIT` bez atrasta mērķa ļauj ķēdei turpināties. Tāpēc ieskaites ceļam nepietiek informācijas, lai pierādītu sarunas dalībnieka iekāpšanu, un tuvumā esoša cita spēlētāja žurka var nonākt darbības mērķos. `68749` pirmā efekta native mērķis ir sēdvietas 0 pasažieris. [Labojuma pārbaude](azsharite-rat-2026-11-29.md)
- **Hacking the Construct (14430).** Arcane Construct `36599` izvēlnei `36599/0` dzīvajos datos trūkst aktīvā kvesta nosacījuma. No kopīgā tēla četru punktu maršruta pēdējās pauzes `7→8→9` izpilda abus `68998` uzbrukumus un izsauc veco `AreaExploredOrEventHappens` visiem spēlētājiem 100 jardos. Ieskaiti var saņemt tuvumā esošs spēlētājs ar aktīvu kvestu neatkarīgi no tā, kurš uzsāka ainu. Vecā pabeigšanas funkcija arī raksta novecojušā izsaukuma diagnostiku. Pārbaudīta `68998` native burvestība un abu izmeklētāju atsevišķie SpellHit nāves notikumi. Vairāku dalībnieku un atkārtotas sarunas rezultāts klientā paliek atvērts.
- **Orgrimmar Gatekeeper (35190).** `8599` sadusmošanās pāreja `1→2` veselības slieksnī atsaucas uz trūkstošu `creature_text` grupu 1. Saglabājusies uzbrukuma sākuma grupa 0. Atsauce un burvestība ir ielādējamas. Trūkums skar sadusmošanās tekstu.

## Papildu pārbaudes

- **The Trial of Fire (14300).** Fire Pillar `34774` laika saraksts `3477400` pēc sešām sekundēm izpilda `43541`, uzliek `66212` un dod `34773` kredītu viena jarda attālumā. Kvesta teksts un vietējais Legion burvestības apraksts prasa desmit secīgus veiksmīgus mēģinājumus. Šajā skripta sarakstā nav atiestatīšanas pēc liesmas trāpījuma. Atsevišķi jāpārbauda visu liesmu efektu ceļi un īstais skaitītājs klientā.
- **Mutiny, Mon! (14063).** Tony `34749` laika sarakstam ir deviņi maršruta punkti. Alicia `34782` īstā nāves ķēde iedarbina Tony `DATA(1,1)`, kura turpinājums lieto `66226`. Native efekts `134` norāda uz `34782`, un kvestam papildus vajag priekšmetu `46838`. Pilnīgai pārbaudei vēl vajadzīga sākotnējā izsaucēja un grupas saņēmēju pārbaude spēlē.
- **Kezan Partygoer (35186).** Visas piecas `66909–66913` reakcijas pārbauda kopīgās auras `66916` neesību. Tās dod `35175` kredītu, uzliek auru un izmanto atsevišķu 40 sekunžu noņemšanas taimeri. Pārbaudīti arī otrās partijas atbilstošie `35175` ieraksti. [Otrais audits](early-smartai-ten-by-ten-02-2026-11-28.md)
- **Paint it Black un Balboa Basalt.** Atlasītās `34699` un `35759` pārejas izmanto iepriekš laboto burvestību izpildes kodu. Šajā partijā salīdzinātas saites, burvestību atsauces un izraisītāji. [Paint it Black pārbaude](paint-it-black-2026-11-22.md), [Balboa Basalt pārbaude](balboa-basalt-2026-11-22.md)

## Tvērums un diagnostika

- Atlase veikta dzīvas MariaDB 11.4.9 lasīšanas transakcijās. Iekļauti pozitīvi `source_type=0` SmartAI šabloni ar minimālo līmeni līdz 20 un vismaz vienu novietojumu kartēs 0, 1, 654, 648, 860 vai 1116. Tabulā tiešie kvestu mērķi attiecas uz atlasīto tēlu. Audita apraksts ietver arī netiešo izsaucēju, priekšmetu un ieskaites mērķu pārbaudes.
- Saites pārbaudītas `WORLD_SEL_SMART_SCRIPTS` secībā, ievērojot `FindLinkedEvent` pirmo atbilstošo ID un atklātās pasaules grūtību 0. No atlasītajām pārejām 38 sākas ķēdes vidū. Visām 23 fāzēs ierobežotajām pārejām atrasta saderīga sākuma fāze. Salīdzināti 173 rindas un izpildītāja pāri, 40 burvestības pret 26972 katalogu, 21 tēla atsauce, 10 kredīta mērķi, pieci laika saraksti, divi tiešie maršruti un desmit dialogu grupas. Vienīgā trūkstošā atsauce šajā salīdzinājumā ir `35190` grupa 1. Ar Arcane Construct ainu saistītais četru punktu maršruts pārbaudīts papildus.
- Pirmais atlases atkārtojums apstājās, jo pārbaudes skripts sagaidīja sešas atsauču grupas bez iztrūkumiem. Piecās grupās trūkumu nebija, un sestajā bija paredzētā trūkstošā dialoga grupa. Pēc skaitīšanas nosacījuma labošanas atkārtojums apstiprināja visus 10×10 ierakstus un secību. Native katalogu nolasījumos un atkārtojumā nebija jaunu avāriju failu, servera brīdinājumu, kļūdu vai `DBErrors.log` papildinājumu.
- Sākotnējā auditā palaisti datu nolasītāji un lokālās pārbaudes. Gorgal, Club Foote, Stone Cold un Azsharite Experiment Number Two labojumu servera pārbaude ir pabeigta. Pārējo atradņu labojumi un spēles klienta pārbaude vēl ir atvērti. Izdzēsti četri pagaidu kataloga būvējuma faili, kopā 1 271 666 baiti. Kanonisko bināro un konfigurācijas failu SHA-256 pirms un pēc tīrīšanas sakrita. Vietējā diagnostika un dzēšanas uzskaite saglabāta ignorētajā `.codex/ten-ten-05-20261128` mapē.

## 100 pāreju saraksts

### Partija 1

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 34527 Dave's Industrial Light and Magic Bunny (Small) | 1116:6662,1116:6719,1116:6722,1116:6755 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 34527 Dave's Industrial Light and Magic Bunny (Small) | 1116:6662,1116:6719,1116:6722,1116:6755 | — | 1 → 2 → 3 | Saite derīga |
| 34527 Dave's Industrial Light and Magic Bunny (Small) | 1116:6662,1116:6719,1116:6722,1116:6755 | — | 2 → 3 | Saite derīga |
| 34594 Burning Blade Raider | 1:17 | — | 1 → 2 | Saite derīga |
| 34634 Gorgal Angerscar | 1:17 | — | 0 → 1 | Saistītajā cīņā Gorgal pazūd pie Kurak izsaukšanas |
| 34634 Gorgal Angerscar | 1:17 | — | 2 → 3 → 4 | Kurak izsaukšana aktivizē Gorgal pazušanu |
| 34634 Gorgal Angerscar | 1:17 | — | 3 → 4 | Kurak izsaukšana aktivizē Gorgal pazušanu |
| 34651 Sashya | 1:17 | — | 0 → 1 | Saite derīga |
| 34699 Bomb-Throwing Monkey | 648:4720 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 34699 Bomb-Throwing Monkey | 648:4720 | — | 1 → 2 → 3 | Saite derīga |

### Partija 2

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 34699 Bomb-Throwing Monkey | 648:4720 | — | 2 → 3 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 0 → 2 → 3 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 2 → 3 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 4 → 5 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 6 → 7 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 8 → 9 → 10 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 9 → 10 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 11 → 12 → 13 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 12 → 13 | Saite derīga |
| 34706 Theramore Sharpshooter | 1:17 | — | 14 → 15 | Saite derīga |

### Partija 3

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 34706 Theramore Sharpshooter | 1:17 | — | 18 → 19 | Saite derīga |
| 34749 Tony Two-Tusk | 1:17 | — | 0 → 1 → 8 | Saite derīga |
| 34749 Tony Two-Tusk | 1:17 | — | 1 → 8 | Saite derīga |
| 34749 Tony Two-Tusk | 1:17 | — | 5 → 6 → 7 | Saite derīga |
| 34749 Tony Two-Tusk | 1:17 | — | 6 → 7 | Saite derīga |
| 34754 Chief Engineer Foote | 1:17 | — | 0 → 1 → 2 | Foote nāvei trūkst priekšmeta saņemšanas pārbaudes |
| 34754 Chief Engineer Foote | 1:17 | — | 1 → 2 | Foote nāvei trūkst priekšmeta saņemšanas pārbaudes |
| 34774 Fire Pillar Controller Bunny | 1:16 | — | 0 → 1 | Saite derīga |
| 34874 Megs Dreadshredder | 648:4737 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 34874 Megs Dreadshredder | 648:4737 | — | 1 → 2 → 3 | Saite derīga |

### Partija 4

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 34874 Megs Dreadshredder | 648:4737 | — | 2 → 3 | Saite derīga |
| 35086 Labor Captain Grabbit | 1:16 | — | 0 → 1 | Saite derīga |
| 35086 Labor Captain Grabbit | 1:16 | — | 2 → 3 | Saite derīga |
| 35086 Labor Captain Grabbit | 1:16 | — | 4 → 5 | Saite derīga |
| 35162 Azshara Sapling | 1:16 | — | 1 → 2 → 3 | Saite derīga |
| 35162 Azshara Sapling | 1:16 | — | 2 → 3 | Saite derīga |
| 35186 Kezan Partygoer | 648:4737 | — | 0 → 6 | Saite derīga |
| 35186 Kezan Partygoer | 648:4737 | — | 1 → 6 | Saite derīga |
| 35186 Kezan Partygoer | 648:4737 | — | 2 → 6 | Saite derīga |
| 35186 Kezan Partygoer | 648:4737 | — | 3 → 6 | Saite derīga |

### Partija 5

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 35186 Kezan Partygoer | 648:4737 | — | 4 → 6 | Saite derīga |
| 35190 Orgrimmar Gatekeeper | 1:16 | — | 1 → 2 | Trūkst teksta grupas 1 |
| 35257 Mountainfoot Miner | 1:16 | — | 1 → 2 → 3 → 4 → 5 | Saite derīga |
| 35257 Mountainfoot Miner | 1:16 | — | 2 → 3 → 4 → 5 | Saite derīga |
| 35257 Mountainfoot Miner | 1:16 | — | 3 → 4 → 5 | Saite derīga |
| 35257 Mountainfoot Miner | 1:16 | — | 4 → 5 | Saite derīga |
| 35257 Mountainfoot Miner | 1:16 | — | 6 → 7 → 8 | Ieskaite pēc tuvuma bez nesēja pārbaudes |
| 35257 Mountainfoot Miner | 1:16 | — | 7 → 8 | Nešanas auras noņemšana pēc tuvuma |
| 35312 Talrendis Saboteur | 1:16 | — | 0 → 2 → 3 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 2 → 3 | Saite derīga |

### Partija 6

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 35312 Talrendis Saboteur | 1:16 | — | 4 → 5 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 6 → 7 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 8 → 9 → 10 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 9 → 10 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 11 → 12 → 13 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 12 → 13 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 14 → 15 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 18 → 19 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 21 → 5 | Saite derīga |
| 35312 Talrendis Saboteur | 1:16 | — | 22 → 5 | Saite derīga |

### Partija 7

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 35566 Lord Darius Crowley | 654:4755 | — | 0 → 1 | Saite derīga |
| 35566 Lord Darius Crowley | 654:4755 | — | 2 → 3 → 4 → 5 | Saite derīga |
| 35566 Lord Darius Crowley | 654:4755 | — | 3 → 4 → 5 | Saite derīga |
| 35566 Lord Darius Crowley | 654:4755 | — | 4 → 5 | Saite derīga |
| 35567 Spirit of Kalytha | 1:16 | — | 0 → 1 → 2 | Saite derīga |
| 35567 Spirit of Kalytha | 1:16 | — | 1 → 2 | Saite derīga |
| 35759 Balboa | 1:16 | — | 0 → 1 → 2 → 3 → 4 → 5 | Saite derīga |
| 35759 Balboa | 1:16 | — | 1 → 2 → 3 → 4 → 5 | Saite derīga |
| 35759 Balboa | 1:16 | — | 2 → 3 → 4 → 5 | Saite derīga |
| 35759 Balboa | 1:16 | — | 3 → 4 → 5 | Saite derīga |

### Partija 8

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 35759 Balboa | 1:16 | — | 4 → 5 | Saite derīga |
| 36077 Assistant Greely | 1:16 | — | 0 → 1 → 2 | Saite derīga |
| 36077 Assistant Greely | 1:16 | — | 1 → 2 | Saite derīga |
| 36113 Pacified Kodo | 1:405 | — | 0 → 1 | Saite derīga |
| 36231 Horrid Abomination | 654:4714 | — | 0 → 1 | Saite derīga |
| 36297 Gormungan | 1:16 | — | 0 → 1 | Saite derīga |
| 36297 Gormungan | 1:16 | — | 2 → 3 | Saite derīga |
| 36297 Gormungan | 1:16 | — | 4 → 5 → 6 → 7 → 8 → 9 | Žurkas izvēle pēc tuvuma un ieskaite arī bez tās |
| 36297 Gormungan | 1:16 | — | 5 → 6 → 7 → 8 → 9 | Ieskaites darbība neprasa faktiskās žurkas apstiprinājumu |
| 36297 Gormungan | 1:16 | — | 6 → 7 → 8 → 9 | Ieskaites darbība neprasa faktiskās žurkas apstiprinājumu |

### Partija 9

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36297 Gormungan | 1:16 | — | 7 → 8 → 9 | Ieskaites darbība neprasa faktiskās žurkas apstiprinājumu |
| 36297 Gormungan | 1:16 | — | 8 → 9 | Ieskaites darbība neprasa faktiskās žurkas apstiprinājumu |
| 36472 Door Buzzer | 1:16 | — | 0 → 1 → 2 | Saite derīga |
| 36472 Door Buzzer | 1:16 | — | 1 → 2 | Saite derīga |
| 36596 Andorel Sunsworn | 1:16 | — | 0 → 1 | Saite derīga |
| 36599 Arcane Construct | 1:16 | — | 0 → 1 | Sarunas opcijai trūkst aktīvā kvesta nosacījuma |
| 36599 Arcane Construct | 1:16 | — | 4 → 5 | Saite derīga |
| 36599 Arcane Construct | 1:16 | — | 7 → 8 → 9 | Mantotā ieskaite pēc tuvuma |
| 36599 Arcane Construct | 1:16 | — | 8 → 9 | Mantotā ieskaite pēc tuvuma |
| 36618 Ungarl | 1:16 | — | 0 → 1 | Saite derīga |

### Partija 10

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36618 Ungarl | 1:16 | — | 2 → 3 | Saite derīga |
| 36618 Ungarl | 1:16 | — | 4 → 5 → 6 | Saite derīga |
| 36618 Ungarl | 1:16 | — | 5 → 6 | Saite derīga |
| 36636 Twilight Dragon Hunter | 1:16 | — | 0 → 2 → 3 | Saite derīga |
| 36636 Twilight Dragon Hunter | 1:16 | — | 2 → 3 | Saite derīga |
| 36636 Twilight Dragon Hunter | 1:16 | — | 4 → 5 | Saite derīga |
| 36636 Twilight Dragon Hunter | 1:16 | — | 6 → 7 | Saite derīga |
| 36636 Twilight Dragon Hunter | 1:16 | — | 8 → 9 → 10 | Saite derīga |
| 36636 Twilight Dragon Hunter | 1:16 | — | 9 → 10 | Saite derīga |
| 36636 Twilight Dragon Hunter | 1:16 | — | 11 → 12 → 13 | Saite derīga |
