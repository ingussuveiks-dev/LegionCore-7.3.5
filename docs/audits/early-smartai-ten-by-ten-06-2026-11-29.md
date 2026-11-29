# 6. 10×10 SmartAI pāreju audits

2026. gada 29. novembrī pārbaudītas 100 pārejas 27 tēliem 1.–20. līmeņa zonās. No atlases izslēgts 161 tēls no pirmajiem pieciem auditiem. Visām 239 atlikušajām kandidātpārejām atrasta derīga saite. Atlasītajās ķēdēs atrastas septiņas uzvedības problēmas. [Pirmais audits](early-smartai-ten-by-ten-2026-11-28.md), [otrais audits](early-smartai-ten-by-ten-02-2026-11-28.md), [trešais audits](early-smartai-ten-by-ten-03-2026-11-28.md), [ceturtais audits](early-smartai-ten-by-ten-04-2026-11-28.md), [piektais audits](early-smartai-ten-by-ten-05-2026-11-28.md)

## Atradnes

- **Hand-me-downs (14469).** Dead Soldier `36756` klikšķis `69262` ir sākuma darbība. Paku izveido atsevišķā `69261` burvestība, kuras Legion efekts 24 izveido `49599`. `INVOKER_CAST` ieliek spēlētāja burvestību 200 ms rindā un tūlīt turpina uz `FORCE_DESPAWN`. Klikšķa notikumam un SpellClick ierakstam trūkst aktīvā kvesta nosacījuma. `CheckItems` var vēlāk atteikt pakas izveidi, kad tā somā neietilpst. Avota pazušana no priekšmeta saņemšanas rezultāta nav atkarīga.
- **Segmentation Fault: Core Dumped (14310).** Azsharite Core `393410` pēc izsaukšanas iedarbina tuvumā esošo Hulking Labgoblin `36958`. Pirmajā maršruta punktā Core atkal izvēlas pēc tuvuma. Labgoblin 17. punktā piešķir `36096` ieskaiti atlasītajiem spēlētājiem 30 jardos. Core savā maršruta 16. punktā pazūd bez piegādes signāla. Noslēgumā pietiek ar Labgoblin pienākšanu un spēlētāja blakusesamību, tostarp, ja attiecīgais Core jau pazudis. Kvesta priekšmeta mērķis `49132` paliek atsevišķs.
- **Wings of Steel (37139).** 17. maršruta punktā `12438` Slow Fall mērķis ir `OWNER_OR_SUMMONER`, un nākamā rinda izsauc `68576`, kas izsēdina pasažierus. Desmit pārbaudītie objekti ir statiski novietojumi. Legion transportlīdzeklim `490` ir tikai sēdvieta `5466` bez `CAN_CONTROL` karoga. Iesēšanās pati nepiešķir īpašnieka vai vadītāja identitāti, ko izmanto `GetAnyOwner`. Slow Fall darbībai trūkst pasažiera mērķa, un izsēdināšana turpinās. Nosēšanās un tās augstums jāpārbauda klientā.
- **Just Trying to Kill Some Bugs (24953).** Romo's Standard Bunny `37522` native izsaukšana ir sasaistīta ar `87739`. Ķēde `0→1→2→3` spēlētājiem 30 jardos piešķir `38996` un noņem `72976`. Pēc vienas sekundes `3752200` no jauna atlasa spēlētājus 30 jardos un teleportē uz karti `1`, koordinātēm **−8666, −4052, 44**, nepārbaudot kvesta statusu vai saikni ar Mind-Controlled Swarmer. Teleporta atlase var skart blakusstāvētāju bez kvesta. Paša kvesta minimālais līmenis ir 45, un tā ceļš iekļauts atlasītā kopīgā tēla dēļ.
- **Carried on the Waves (24686).** Bloodpetal Seed `38202` pēc `71349` trāpījuma izsauc `71353`, kas ar efektu 24 izveido `50253`. Burvestību uz spēlētāju izsauc NPC, tādēļ spēlētāja somu pārbaude nenotiek `CheckItems` posmā. Ja `DoCreateItem` atsaka priekšmeta ievietošanu, `CAST` saite joprojām var noņemt avotu. Pārbaudīts, ka kvesta mērķis prasa četras šīs sēklas. Kvests saistīts ar atlasīto tēlu un sākas no 49. līmeņa.
- **Alliance Paratrooper (39069).** Notikums `1` pārbauda attālumu 30–50 jardi līdz faktiskajam kaujas upurim. Saistītā `FOLLOW` darbība atlasa pirmo vienību no atsevišķā saraksta `PLAYER_RANGE(30,50)`. Sarakstu neierobežo kaujas upuris vai frakcija, tādēļ vairāku spēlētāju klātbūtnē paratrooper var sekot citam spēlētājam.
- **The Grasp Weakens (25006).** Shadow Priestess Malia `39117` sarunas izvēlei ir aktīva kvesta nosacījums. No maršruta pēdējā punkta dialogs izsauc kopīgo Spirit of Devlin Agamand `38980`, kas pēc sava dialoga izsauc `38981`. Fināla ēna uzbrukumam izvēlas spēlētāju piecu jardu attālumā bez sasaistes ar sarunas dalībnieku. `38981` ir faktiskais kvesta mērķis, tāpēc kopīgā noslēguma pretinieka piesaiste un ieskaite diviem spēlētājiem jāpārbauda atsevišķi.

## Papildu pārbaudes

- **Blacken the Skies (24430).** Native `69370` sprādziens iedarbina `36654`. Rinda `0` sūta `DATA(1,1)` citiem tā paša tipa objektiem 30 jardos. Tiem seko sprādziena attēlojums, bet `36906` ieskaiti izsauc tieši trāpītā tēla ķēde ar `ACTION_INVOKER`. Sēdoša spēlētāja un transportlīdzekļa izsauktu trāpījumu ieskaites varianti vēl jāpārbauda spēlē.
- **The Restless Earth (14491)** un **Aid for the Wounded (24471).** Pirmajā ceļā `69453` atlase ir ierobežota uz `36845`, kura trāpījuma ķēde dod `36872` ieskaiti. Otrajā ceļā `69855` izmanto native efektu 134 ar mērķi `37079`, kamēr `37080` SmartAI izpilda runāšanu, kustību un pazušanu. Katras faktiskās lietošanas ieskaiti un grupas variantus vēl jāpārbauda klientā.
- **Lifting the Siege (24948)** un **Silithid Mound Bunny (38055).** `72940` atlase ir ierobežota uz katapultu `38818` un asmeņu metēju `38820`. Katapulta pēc degšanas efekta pazūd, kamēr metējam paliek degšanas aura. Mound Bunny pēc `71030` izsauc `3252` ar manuālas noņemšanas veidu un noņem sevi. Atkārtotas dedzināšanas ieskaite un izsauktā silitīda aiziešana pēc cīņas paliek atvērtas pārbaudes.
- Visām sešām **Kwee Q. Peddlefeet** izvēlēm saglabāta sezonas notikuma `8` un komplekta `49661` pārbaude, un `70648` mērķē uz izvēli izdarījušo spēlētāju. **Lord Hewell** izvēle `11079/0` un tās SmartAI notikums pārbauda pabeigtu `24677`, transportlīdzekļa un lidojuma stāvokli. Šīs saites atbilst iepriekšējiem labojumiem.

## Tvērums un diagnostika

- Atlase veikta dzīvajā MariaDB 11.4.9 lasīšanas transakcijās. Iekļauti pozitīvu `source_type=0` SmartAI tēlu šabloni ar minimālo līmeni līdz 20 un vismaz vienu novietojumu kartēs `0, 1, 654, 648, 860` vai `1116`. Saistītie kvesti var būt augstāka līmeņa. Tabulas kvestu kolonna rāda tiešos atlasītā tēla nogalināšanas mērķus. Netiešo ieskaišu, priekšmetu un izsaukto tēlu saites aprakstītas atradnēs.
- Salīdzinātas **172** skripta rindu un izpildītāju kombinācijas. **33** atlases rindas sākas ķēdes vidū, un visām **47** fāzēs ierobežotajām pārejām atrasta saderīga paredzētā sākuma fāze. Pārbaudītas **29** burvestību atsauces, **11** tēlu atsauces, **6** kredīta mērķi, **2** laika saraksti, **4** dialoga grupas, **3** izvēlnes un **3** `DATA` saņēmēji. Pārbaudīts arī tiešais maršruts un **4** atlasīto ierašanās punktu atsauces. Atsevišķi nolasīti 32 burvestību efekti ar Legion 26972 DB2 un hotfix datiem, kā arī abu lidojuma transportlīdzekļu sēdvietas.
- Diviem sākotnējiem SQL nolasījumiem bija neatbilstošs kolonnas nosaukums, un pirmā salīdzinājuma skripta pārbaude lasīja nepareizo AI lauku. Pēc labošanas pilnajos atkārtojumos nolasītājiem bija kods 0 un tukšs `stderr`. Netika konstatēti jauni servera brīdinājumi, kļūdas, avārijas faili vai `DBErrors.log` ieraksti. Atradnes gaida uzvedības pārbaudi un labojumus. Pamatojums iegūts no servera datiem un koda, un WoW klienta pārbaude paliek atvērta.
- Izdzēsti pieci pagaidu kataloga būvējuma faili, kopā **1 388 232** baiti. Kanonisko bināro un konfigurācijas failu SHA-256 pirms un pēc tīrīšanas sakrita. Vietējā diagnostika, datu nolasījumi un dzēšanas uzskaite saglabāta ignorētajā `.codex/ten-ten-06-20261129` mapē.

## 100 pāreju saraksts

### Partija 1

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36654 Dave's Big Giant Industrial Light and Magic Bunny | 1:16 | — | 0 → 1 → 4 → 3 | Saite derīga |
| 36654 Dave's Big Giant Industrial Light and Magic Bunny | 1:16 | — | 1 → 4 → 3 | Saite derīga |
| 36654 Dave's Big Giant Industrial Light and Magic Bunny | 1:16 | — | 2 → 3 | Saite derīga |
| 36654 Dave's Big Giant Industrial Light and Magic Bunny | 1:16 | — | 4 → 3 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 1 → 2 → 3 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 2 → 3 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 4 → 5 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 6 → 7 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 8 → 9 → 10 | Saite derīga |

### Partija 2

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36660 Talrendis Marksman | 1:16 | — | 9 → 10 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 11 → 12 → 13 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 12 → 13 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 14 → 15 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 18 → 19 | Saite derīga |
| 36660 Talrendis Marksman | 1:16 | — | 21 → 5 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 0 → 2 → 3 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 2 → 3 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 4 → 5 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 6 → 7 | Saite derīga |

### Partija 3

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36708 Bristleback Gun Thief | 1:6452 | — | 8 → 9 → 10 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 9 → 10 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 11 → 12 → 13 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 12 → 13 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 14 → 15 | Saite derīga |
| 36708 Bristleback Gun Thief | 1:6452 | — | 16 → 5 | Saite derīga |
| 36756 Dead Soldier | 1:16 | — | 0 → 1 | Pazūd pirms priekšmeta saņemšanas |
| 36845 Agitated Earth Spirit | 1:215 | — | 0 → 1 → 2 | Saite derīga |
| 36845 Agitated Earth Spirit | 1:215 | — | 1 → 2 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 0 → 1 → 2 → 3 | Saite derīga |

### Partija 4

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36925 Bilgewater Soldier | 1:16 | — | 1 → 2 → 3 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 2 → 3 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 4 → 5 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 6 → 7 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 8 → 9 → 10 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 9 → 10 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 11 → 12 → 13 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 12 → 13 | Saite derīga |
| 36925 Bilgewater Soldier | 1:16 | — | 14 → 15 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 0 → 1 → 2 → 3 | Saite derīga |

### Partija 5

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36942 Fledgling Brave | 1:6452 | — | 1 → 2 → 3 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 2 → 3 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 4 → 5 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 6 → 7 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 8 → 9 → 10 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 9 → 10 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 11 → 12 → 13 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 12 → 13 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 14 → 15 | Saite derīga |
| 36942 Fledgling Brave | 1:6452 | — | 16 → 5 | Saite derīga |

### Partija 6

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36942 Fledgling Brave | 1:6452 | — | 17 → 5 | Saite derīga |
| 36958 Hulking Labgoblin | 1:16 | — | 3 → 4 | Tuvākā Core atlase bez konkrētā mēģinājuma pārbaudes |
| 36958 Hulking Labgoblin | 1:16 | — | 5 → 6 | Saite derīga |
| 36958 Hulking Labgoblin | 1:16 | — | 8 → 9 | Ieskaite pēc tuvuma bez Core pienākšanas pārbaudes |
| 36975 Volt | 1:16 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 36975 Volt | 1:16 | — | 1 → 2 → 3 | Saite derīga |
| 36975 Volt | 1:16 | — | 2 → 3 | Saite derīga |
| 36975 Volt | 1:16 | — | 4 → 5 | Saite derīga |
| 36975 Volt | 1:16 | — | 6 → 7 | Saite derīga |
| 36975 Volt | 1:16 | — | 8 → 9 → 10 | Saite derīga |

### Partija 7

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36975 Volt | 1:16 | — | 9 → 10 | Saite derīga |
| 36975 Volt | 1:16 | — | 11 → 12 → 13 | Saite derīga |
| 36975 Volt | 1:16 | — | 12 → 13 | Saite derīga |
| 36975 Volt | 1:16 | — | 14 → 15 | Saite derīga |
| 36976 Ticker | 1:16 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 36976 Ticker | 1:16 | — | 1 → 2 → 3 | Saite derīga |
| 36976 Ticker | 1:16 | — | 2 → 3 | Saite derīga |
| 36976 Ticker | 1:16 | — | 4 → 5 | Saite derīga |
| 36976 Ticker | 1:16 | — | 6 → 7 | Saite derīga |
| 36976 Ticker | 1:16 | — | 8 → 9 → 10 | Saite derīga |

### Partija 8

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 36976 Ticker | 1:16 | — | 9 → 10 | Saite derīga |
| 36976 Ticker | 1:16 | — | 11 → 12 → 13 | Saite derīga |
| 36976 Ticker | 1:16 | — | 12 → 13 | Saite derīga |
| 36976 Ticker | 1:16 | — | 14 → 15 | Saite derīga |
| 36976 Ticker | 1:16 | — | 18 → 19 | Saite derīga |
| 37080 Wounded Coldridge Mountaineer | 0:6176 | — | 1 → 3 | Saite derīga |
| 37139 Wings of Steel | 1:16 | — | 1 → 2 → 3 | Slow Fall atlasa īpašnieku, bet sēdvietai nav vadības |
| 37139 Wings of Steel | 1:16 | — | 2 → 3 | Saite derīga |
| 37145 Military Gyrocopter | 1:16 | — | 1 → 2 | Saite derīga |
| 37522 Romo's Standard Bunny | 0:10,0:11,0:47,1:357,1:361,1:440,1:4709,1:6452 | — | 0 → 1 → 2 → 3 | Ieskaite, auras noņemšana un teleports pēc tuvuma |

### Partija 9

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 37522 Romo's Standard Bunny | 0:10,0:11,0:47,1:357,1:361,1:440,1:4709,1:6452 | — | 1 → 2 → 3 | Ieskaite un sekojošais teleports pēc tuvuma |
| 37522 Romo's Standard Bunny | 0:10,0:11,0:47,1:357,1:361,1:440,1:4709,1:6452 | — | 2 → 3 | Auras noņemšana un teleports pēc tuvuma |
| 37887 Kwee Q. Peddlefeet | 0:1519 | — | 0 → 1 | Saite derīga |
| 38039 Kwee Q. Peddlefeet | 1:1657 | — | 0 → 1 | Saite derīga |
| 38041 Kwee Q. Peddlefeet | 0:1537 | — | 0 → 1 | Saite derīga |
| 38042 Kwee Q. Peddlefeet | 1:1637 | — | 0 → 1 | Saite derīga |
| 38044 Kwee Q. Peddlefeet | 1:1638 | — | 0 → 1 | Saite derīga |
| 38045 Kwee Q. Peddlefeet | 0:1497 | — | 0 → 1 | Saite derīga |
| 38055 Silithid Mound Bunny | 1:4709 | — | 0 → 1 | Saite derīga |
| 38202 Bloodpetal Seed | 1:490 | — | 0 → 1 | Pazūd bez apstiprinātas sēklas saņemšanas |

### Partija 10

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- |
| 38764 Lord Hewell | 654:4714 | — | 0 → 1 | Saite derīga |
| 38818 Rageroar Catapult | 1:4709 | — | 0 → 1 → 2 | Saite derīga |
| 38818 Rageroar Catapult | 1:4709 | — | 1 → 2 | Saite derīga |
| 38820 Rageroar Blade Thrower | 1:4709 | — | 0 → 1 | Saite derīga |
| 39069 Alliance Paratrooper | 648:4720 | — | 1 → 2 | Seko pēc spēlētāju saraksta, kaujas attālumu pārbauda pret upuri |
| 39117 Shadow Priestess Malia | 0:85 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 39117 Shadow Priestess Malia | 0:85 | — | 1 → 2 → 3 | Saite derīga |
| 39117 Shadow Priestess Malia | 0:85 | — | 2 → 3 | Saite derīga |
| 39117 Shadow Priestess Malia | 0:85 | — | 7 → 8 → 9 | Iesāk kopīgu fināla ainu bez dalībnieka piesaistes |
| 39117 Shadow Priestess Malia | 0:85 | — | 8 → 9 | Fināla ēna uzbrūk pēc tuvuma |
