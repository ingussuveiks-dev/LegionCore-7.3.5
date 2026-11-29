# 4. 10×10 SmartAI pāreju audits

2026. gada 28. novembrī pārbaudītas 100 pārejas 28 tēliem 1.–20. līmeņa zonās. No atlases izslēgti 105 tēli, kas jau bija trijās iepriekšējās partijās. Visiem 454 atlikušajiem kandidātiem atrasts strukturāli derīgs turpinājums. [Pirmais audits](early-smartai-ten-by-ten-2026-11-28.md), [otrais audits](early-smartai-ten-by-ten-02-2026-11-28.md), [trešais audits](early-smartai-ten-by-ten-03-2026-11-28.md)

Seši kvesta gaitas atradumi un Mosshoof Courser kaujas dialogs ir salaboti, pārbaudīti serverī un uzlikti. Zemāk saglabāts sākotnējais audita stāvoklis. [Sešu labojumu pārbaude](early-quest-repairs-2026-11-29.md) · [Kaujas dialoga labojums](#mosshoof-courser-kaujas-dialogs)

## Mosshoof Courser kaujas dialogs

TrinityCore TDB `1210.26091` ierakstā NPC `8761` grupas `0` rindai `0` ir kaujas emocijas tips `16` un `BroadcastTextID 10677`. Vietējie Legion hotfix dati apstiprina tekstu abām variācijām. Vecais Cataclysm konversijas fails tai pašai rindai secīgi piešķir trīs dažādus ID ar vienu un to pašu angļu pamattekstu. Izvēle balstās uz jaunākās pilnās TDB izdrukas precīzo NPC rindu un vietējo Legion ierakstu. [Vēsturiskā konversija](https://github.com/TrinityCore/TrinityCore/blob/12d9b544ef90ae196e2d14e139e5dcae0322bb33/sql/old/4.3.4/TDB5_to_TDB6_updates/world/094_2014_04_13_00_world_broadcast_text_conversion.sql#L4025)

Migrācija pievieno repliku tikai tad, ja grupas `0` nav un saglabāta esošā `8599 → LINK 1 → TALK 0` ķēde. Paliek esošais `0–60` veselības slieksnis, vienreizējais notikums, Charge un Knockdown. MariaDB atkārtojuma tests apstiprināja tukšo sākuma grupu, vienu rindu pēc divām migrācijas izpildēm, esošas pielāgotas grupas aizsardzību un gadījumu ar atvienotu SmartAI saiti. [Migrācija](../../sql/updates/world/2026_11_29_18_mosshoof_courser_text.sql) · [Tests](../../tools/tests/Test-MosshoofCourserText.ps1)

Kanoniskais worldserver ielādēja migrāciju ar statusu `RELEASED` un SHA-1 `610BCA10A540B8745AACBF2473F4F65E265803F2`. Serveris sasniedza gatavību un pēc izslēgšanas komandas beidza darbu ar kodu 0. Dzīvajā DB apstiprināta atjaunotā replika un četras sākotnējās kaujas rindas. Nav jaunu avāriju, brīdinājumu vai `DBErrors.log` papildinājumu. Diagnostika saglabāta vietējā `build-extractors/bin/Release/fixed/2026-11-29-mosshoof-courser/` ar pārbaudītām SHA-256 kontrolsummām. Izmaiņa prasīja tikai SQL. Spēles klients vēl vajadzīgs, lai apstiprinātu replikas parādīšanos kaujā.

## Atradnes

- **Cleansing the Afflicted (13545).** Legion `62092` otrajam efektam ir native `SUMMON` ar tēlu `33000` un īpašībām `64`. Gan Maddened Blackwood `33043`, gan Corrupted Blackwood `33044` ir derīgi burvestības mērķi. Pie `33044` SpellHit skripts papildus izsauc to pašu Spirit of Corruption no sava SmartAI notikuma `1`. Tādējādi vienam derīgam lietojumam ir divi izsaukšanas ceļi. Gara abi nāves notikumi sūta `SET_DATA(0, 1)` pēc attāluma. Mērķa izvēlei trūkst sākotnējā furbolga GUID. Kodols šim mērķa tipam savāc visus atbilstošā ieraksta tēlus diapazonā. `33043` diapazons ir divi jardi un `33044` pieci. Vairākiem tuviem furbolgiem vienas nāves paziņojums var iedarbināt cita tēla attīrīšanas pāreju. Pārbaudītā iepriekšējā migrācija atdalīja priekšlaicīgu pabeigšanu pie `33044`, un atstāja papildu izsaukumu un tuvuma izvēli. [Iepriekšējā migrācija](../../sql/updates/world/2026_09_18_83_fix_corrupted_blackwood_cleanse_chain.sql)
- **Catch the Wild Wolpertinger! (11117 un 11431).** `23487` pāreja `0→1` uz `41621` izpilda `41622`, kura `CREATE_ITEM` efekts mēģina ievietot somā priekšmetu `32906`. Abos kvestos vajag piecus šādus priekšmetus. No somas glabāšanas iznākuma nav atkarīga pāreja uz tēla pazušanu. `Spell::DoCreateItem` var pabeigt efekta darbu, faktiski neievietojot nevienu priekšmetu. Tāpēc derīgs trāpījums ar pilnām somām var patērēt mērķi bez saņemta priekšmeta. Pārbaude spēlē vēl atvērta.
- **The Tome of Divinity (1783 un 1786).** Henze un Narm sākuma `0→1→2` pie `RESPAWN` uzliek `29266`, aizver sarunu un ieslēdz fāzi 1. Native `8593` apstiprināti noņem auru. Saraksti `617200` un `617700` pārslēdz fāzi uz 0, atver kvestu nodošanu un pēc 120 sekundēm izsauc `EVADE`. Šajā kodola ceļā `EVADE` atgriežas caur `RESET`. Abiem tēliem atgriešanās notikumam trūkst atkārtotas fāzes 1 un feign death sagatavošanas. Tāpēc viens pabeigts atdzīvināšanas cikls var atstāt tēlu neatbilstošā stāvoklī nākamajam spēlētājam. Novietojumu skriptu aizvietotāji netika atrasti.
- **The Baron's Demands (14046).** Baron Longshore izvēlne `10567/1` prasa nepabeigtu kvestu. Pēc `34769` mērķa ieskaites `3→4` izsauc veco `AreaExploredOrEventHappens`, kas aktīvam žurnāla ierakstam izvada novecojušās funkcijas kļūdas ziņu. Native `66176` efektam 1 ir `QUEST_COMPLETE` ar `14046`. Tas apstiprina notikuma karoga saistību ar īstu Legion burvestību. Jāsaglabā gan manakļu atbrīvošanas darbība, gan mērķa `34769` ieskaite, aizstājot mantoto pabeigšanas ceļu.
- **Astranaar Bound (13646), Sentinel Avana.** Izvēlnei `10339/0` nav aktīvā kvesta nosacījuma. Pāreja `0→1` noņem `65050` un pieslēdz `SPELLCLICK` vienam kopīgam Ashenvale Nightsaber `146731858`. Spēlētāja vai viņa pieņemtā mēģinājuma piesaistes šajās darbībās nav. `33451` klikšķis izmanto `63151`, kura efekts 0 ir `CONTROL_VEHICLE`. Šablona `VehicleId` ir 0, bet maršrutam `33451` ir 17 punkti. Vēl jāizseko transportlīdzekļa uzstādīšana, pirmā iekāpšana un ierašanās pie Luara. Kopīgā atsegšana un trūkstošais nosacījums apstiprināti datos.
- **The Darkscale Warlord (13899).** Warlord Wrathspine `34423` slieksnis `1→2` tikai maina frakciju un atskaņo repliku. Audita ierakstā pēc kaujas Wrathspine noguļas, paliek pieejams sarunai un dod `13900` pēc `13899` nodošanas. Dzīvajā SmartAI pārejā nav sakāves pozas darbības. Kvestam nav atsevišķas mērķa rindas vai notikuma karoga, un pārejā nav sasaistes ar spēlētāju, kurš piedalījās cīņā. Nodošana pēc cita spēlētāja uzvaras un stāvokļa atjaunošana pēc 60 sekundēm jāpārbauda atsevišķi. Pārskatīti visa 2:13 ieraksta kadri ik pēc četrām sekundēm un beigu posms ik pēc sekundes. [Kaujas un nodošanas ieraksts](https://www.youtube.com/watch?v=RJZ3M9FGKVQ)
- **Mosshoof Courser (8761).** Veselības sliekšņa `8599` ķēde `0→1` atsaucas uz neesošu `creature_text` grupu 0. Legion hotfix datos apstiprināts vispārīgais sadusmošanās teksts `10677`. Kaujas slieksnis, burvestība un esošā saite ir pieejami.

## Papildu pārbaudes

- **By Hook Or By Crook (13963).** Captured Razormane izvēlnes `10521` visām piecām atbildēm vajag aktīvu kvestu. Ieskaites mērķis ir `34529`. Dzīvajos datos izdošanās iespēja ir 25 procenti, lai gan vecajā komentārā minēti 15. Abām `34523` ID 4 rindām atšķiras turpinājuma lauks. `FindLinkedEvent` paņem ID 4 ar saiti 0 un izpilda `65628` kā paredzēts attiecīgajam turpinājumam.
- **Orphan Matron Nightingale (14450).** Atkārtotā svilpes opcija `5849/1` prasa aktīvu Children's Week, pabeigtu `1468` un svilpes neesību. `23124` ir priekšmeta izveides burvestība. Izvēlnes aizvēršana un priekšmeta saņemšana klientā paliek atsevišķa pārbaude.
- **Shade of the Horseman (23543).** `44255` drīkst izpildīt pēc paša tēla nāves. Saistītā `42242` satur `QUEST_COMPLETE` abu frakciju uzdevumiem `11131` un `11219` un izsauc `47775`, kas satur `12135` un `12139`. Pārbaudīta šī burvestību secība. Faktiska grupas ieskaite un svētku ainas iziešana paliek klienta pārbaude.

## Tvērums un diagnostika

- Atlase veikta no dzīvas MariaDB 11.4.9 lasīšanas transakcijām. Iekļauti pozitīvi `source_type=0` SmartAI šabloni ar minimālo līmeni līdz 20 un vismaz vienu novietojumu kartēs 0, 1, 654, 648, 860 vai 1116. Tabulas kvesta mērķu kolonna attiecas uz tiešām šablona atsaucēm, kuru kvesta minimālais un norādītais līmenis nepārsniedz 20. Audita atradnēs ir arī netiešas ieskaites, priekšmeti un kvesta ainas.
- Pārbaudīta `WORLD_SEL_SMART_SCRIPTS` secība, `FindLinkedEvent` un atklātās pasaules grūtības 0 filtri. 34 pārejas sākas ķēdes vidū. Visām 49 fāzēs ierobežotajām pārejām atrasta vismaz viena saderīga sākuma fāze. Padziļinātajā pārbaudē bija 164 atšķirīgi rindas un izpildītāja pāri, 16 burvestību atsauces, sešas tēlu atsauces, trīs tiešās kredīta darbības un deviņas dialoga grupas. Astoņas dialoga grupas atrastas. Paladina darbību saraksti un Avana maršruts pārbaudīti papildus.
- 26972 DB2 katalogs un mērķētie hotfix papildinātie nolasījumi pabeidzās bez jaunām avārijām, servera kļūdām, brīdinājumiem vai `DBErrors.log` papildinājumiem. Servera procesi audita vajadzībām netika palaisti. Atradņu labojumi un klienta pārbaudes pēc šī audita paliek atvērti.
- Izdzēsti četri pagaidu kataloga būvējuma faili, kopā 1 271 732 baiti. Kanonisko servera bināro un konfigurācijas failu SHA-256 pirms un pēc tīrīšanas sakrita. Vietējie nolasījumi, pārbaudes un dzēšanas uzskaite saglabāti ignorētajā `.codex/ten-ten-04-20261128` mapē.

## 100 pāreju saraksts

### Partija 1

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 3282 Venture Co. Mercenary | 1:17 | — | 0 → 2 → 3 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 2 → 3 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 4 → 5 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 6 → 7 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 8 → 9 → 10 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 9 → 10 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 11 → 12 → 13 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 12 → 13 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 14 → 15 | Saite derīga |
| 3282 Venture Co. Mercenary | 1:17 | — | 18 → 19 | Saite derīga |

### Partija 2

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 3382 Southsea Cannoneer | 1:17 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 1 → 2 → 3 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 2 → 3 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 4 → 5 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 6 → 7 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 8 → 9 → 10 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 9 → 10 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 11 → 12 → 13 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 12 → 13 | Saite derīga |
| 3382 Southsea Cannoneer | 1:17 | — | 14 → 15 | Saite derīga |

### Partija 3

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 3382 Southsea Cannoneer | 1:17 | — | 18 → 19 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 1 → 2 → 3 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 2 → 3 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 4 → 5 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 6 → 7 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 8 → 9 → 10 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 9 → 10 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 11 → 12 → 13 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 12 → 13 | Saite derīga |

### Partija 4

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 3384 Southsea Privateer | 1:17 | — | 14 → 15 | Saite derīga |
| 3384 Southsea Privateer | 1:17 | — | 18 → 19 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 1 → 2 → 3 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 2 → 3 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 4 → 5 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 6 → 7 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 8 → 9 → 10 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 9 → 10 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 11 → 12 → 13 | Saite derīga |

### Partija 5

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 3394 Barak Kodobane | 1:17 | — | 12 → 13 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 14 → 15 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 18 → 19 | Saite derīga |
| 3394 Barak Kodobane | 1:17 | — | 21 → 5 | Saite derīga |
| 3467 Baron Longshore | 1:17 | — | 1 → 2 → 3 → 4 | Ieskaitei seko mantotais notikuma izsaukums |
| 3467 Baron Longshore | 1:17 | — | 2 → 3 → 4 | Mērķa ieskaite un mantotā pabeigšana |
| 3467 Baron Longshore | 1:17 | — | 3 → 4 | Mantotais pabeigšanas izsaukums |
| 6172 Henze Faulk | 0:12 | — | 0 → 1 → 2 | Noilgumam trūkst atkārtotas sagatavošanas |
| 6172 Henze Faulk | 0:12 | — | 1 → 2 | Noilgumam trūkst atkārtotas sagatavošanas |
| 6177 Narm Faulk | 0:1 | — | 0 → 1 → 2 | Noilgumam trūkst atkārtotas sagatavošanas |

### Partija 6

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 6177 Narm Faulk | 0:1 | — | 1 → 2 | Noilgumam trūkst atkārtotas sagatavošanas |
| 6200 Legashi Satyr | 1:16 | — | 0 → 1 | Saite derīga |
| 6201 Legashi Rogue | 1:16 | — | 0 → 1 | Saite derīga |
| 6202 Legashi Hellcaller | 1:16 | — | 0 → 1 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 1 → 2 → 3 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 2 → 3 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 4 → 5 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 6 → 7 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 8 → 9 → 10 | Saite derīga |

### Partija 7

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 6649 Lady Sesspira | 1:16 | — | 9 → 10 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 11 → 12 → 13 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 12 → 13 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 14 → 15 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 18 → 19 | Saite derīga |
| 6649 Lady Sesspira | 1:16 | — | 21 → 5 | Saite derīga |
| 6846 Dockmaster | 0:12 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 6846 Dockmaster | 0:12 | — | 1 → 2 → 3 | Saite derīga |
| 6846 Dockmaster | 0:12 | — | 2 → 3 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 0 → 1 → 2 → 3 | Saite derīga |

### Partija 8

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 7016 Lady Vespira | 1:148 | — | 1 → 2 → 3 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 2 → 3 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 4 → 5 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 6 → 7 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 8 → 9 → 10 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 9 → 10 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 11 → 12 → 13 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 12 → 13 | Saite derīga |
| 7016 Lady Vespira | 1:148 | — | 14 → 15 | Saite derīga |
| 8761 Mosshoof Courser | 1:16 | — | 0 → 1 | Trūkst teksta grupas 0 |

### Partija 9

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 10356 Bayne | 0:85 | — | 1 → 2 | Saite derīga |
| 14450 Orphan Matron Nightingale | 0:1519 | — | 1 → 2 | Saite derīga |
| 23487 Wild Wolpertinger | 0:1,1:14 | — | 0 → 1 | Pazušana bez priekšmeta saņemšanas pārbaudes |
| 23543 Shade of the Horseman | 0:12,1:14 | — | 0 → 1 | Saite derīga |
| 33023 Uncorrupted Duskrat | 1:148 | — | 0 → 1 | Saite derīga |
| 33041 Aetherion | 1:148 | — | 0 → 1 | Saite derīga |
| 33043 Maddened Blackwood | 1:148 | — | 2 → 3 → 4 | Gara nāves nosūtīšana pēc attāluma |
| 33043 Maddened Blackwood | 1:148 | — | 3 → 4 | Gara nāves nosūtīšana pēc attāluma |
| 33044 Corrupted Blackwood | 1:148 | — | 2 → 3 → 4 | Divi izsaukšanas ceļi un tuvuma mērķis |
| 33044 Corrupted Blackwood | 1:148 | — | 3 → 4 | Divi izsaukšanas ceļi un tuvuma mērķis |

### Partija 10

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 33445 Sentinel Avana | 1:331 | — | 0 → 1 | Kopīgs jājamais tēls bez kvesta nosacījuma |
| 33914 Ashenvale Bowman | 1:331 | — | 0 → 1 | Saite derīga |
| 34318 Whitetail Stag | 1:148 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 34318 Whitetail Stag | 1:148 | — | 1 → 2 → 3 | Saite derīga |
| 34318 Whitetail Stag | 1:148 | — | 2 → 3 | Saite derīga |
| 34423 Warlord Wrathspine | 1:148 | — | 1 → 2 | Trūkst sakāves pozas un dalībnieka piesaistes |
| 34487 Razormane Raider | 1:17 | — | 0 → 1 | Saite derīga |
| 34523 Captured Razormane | 1:17 | — | 0 → 1 | Saite derīga |
| 34523 Captured Razormane | 1:17 | — | 2 → 3 → 4 | Saite derīga |
| 34523 Captured Razormane | 1:17 | — | 3 → 4 | Saite derīga |
