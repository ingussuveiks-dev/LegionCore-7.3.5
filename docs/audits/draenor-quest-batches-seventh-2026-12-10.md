# Draenor 90.–100. līmeņa kvesti, nākamās desmit grupas

Atlasīti 100 vēl nepārbaudīti Draenor kvesti desmit grupās ar minimālo līmeni 90–100. Līdz atlīdzībai serverī pārbaudīti 23 kvesti pa 36 frakciju ceļiem. Pārējiem 77 tabulā norādīti avoti un konkrētās atlikušās pārbaudes. Darba dati nolasīti lasāmā MySQL sesijā.

Katram ID salīdzinātas sākšanas un nodošanas saites ar abu vietējo TrinityCore arhīvu rindām. TDB 735.00 un 12.1.0.26091 atlasītajiem kvestiem satur vienādas 162 sākšanas un nodošanas saites 85 kvestiem. Skaitlis pie aktiera vai objekta norāda tā statisko izvietojumu skaitu 1116 kartē. Nulle atstāj atvērtu izsaukšanas, instances vai aizstājēja ceļu. Fāzētām, izsauktām un instancēs esošām lomām vajadzīgs atbilstošais stāsta solis. Mērķu saraksti un esošās pieņemšanas saites nolasītas no darba MySQL. Priekšmeti pārbaudīti pret tiešajiem laupījuma ierakstiem un zināmajiem kvestu izsniegšanas avotiem. Pārbaude līdz atlīdzībai norādīta tikai rindās, kur servera zonde izpildīja pieņemšanu, visus mērķus un nodošanu.

## 1. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35213 The Razorbloom | 81588 (1 v., fāzēts) → 81588 (1 v., fāzēts) | saruna 81676 × 1 (1 v.), saruna 81675 × 1 (1 v.), saruna 81659 × 1 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35212. 3 mijiedarbības ar atlīdzību pie aktiera ar GUID 343612. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35399 Mossy Fate | 74606 (2 v., fāzēts) → 74606 (2 v., fāzēts) | saruna 82215 × 1 (1 v.), saruna 82217 × 1 (1 v.), saruna 82193 × 1 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 36474. 3 mijiedarbības ar atlīdzību pie aktiera ar GUID 343569. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35265 The Ritual of Binding | 80597 (1 v., fāzēts) → 80597 (1 v., fāzēts) | NPC 82102 × 1 (0 v.) | Drek’Thar izvēlne 16507 darbina 8059700 dialogu, kas piešķir sava stāsta 80619 un 80616 ieskaites. Jāatrod atsevišķais Kalandrios 82102 ieskaites izraisītājs un jāpārbauda nodošana. |
| 35330 The Ritual of Binding | 82138 (1 v., fāzēts) → 82138 (1 v., fāzēts) | NPC 82102 × 1 (0 v.) | Nobundo izvēlne 16653 darbina 8213800 dialogu, kas piešķir 80619 un 80616 ieskaites. Jāpierāda saite uz Kalandrios 82102 un jāizpilda faktiskā nodošana. |
| 35619 Pinchwhistle Gearworks | 85550 (1 v.) → 81109 (1 v., fāzēts) | NPC 85577 × 1 (0 v.) | Legion dati sasaista taksometru uz Pinchwhistle Gearworks ar 85577, tostarp 170911 un 173227. Vēl jāpārbauda īstā izvēle, lidojums, ierašanās un nodošana pie Kimzee. |
| 35620 Pinchwhistle Gearworks | 85566 (1 v., fāzēts) → 81109 (1 v., fāzēts) | NPC 85577 × 1 (0 v.) | Legion dati sasaista taksometru uz Pinchwhistle Gearworks ar 85577, tostarp 170912 un 173251. Vēl jāpārbauda faktiskā Horde lidojuma izvēle, nosēšanās un nodošana. |
| 36028 Gardul Venomshiv | 83772 (1 v., fāzēts) → 83899 (0 v.), 83903 (1 v., fāzēts) | NPC 83834 × 1 (1 v.) | Gardul 83834 aizbēgšanas SmartAI atzarā 167803 dod viņa ieskaiti. Jāpārbauda īstās kaujas slieksnis, kustības beigas un atgriešanās pie Velonara. |
| 36029 Gardul Venomshiv | 83773 (1 v., fāzēts) → 83900 (0 v.), 83904 (1 v., fāzēts) | NPC 83834 × 1 (1 v.) | Tas pats 83834 un 167803 aizbēgšanas ceļš jāpārbauda Alliance dalībniekam līdz Hulda atlīdzībai. |
| 35659 Heart of the Fen | 82477 (1 v., fāzēts) → 75146 (3 v., fāzēts) | NPC 86282 × 1 (1 v., tikai fāzēti) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35656. 1 kaujas ieskaite ar atlīdzību pie aktiera ar GUID 343582. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35510 Iyu | 82334 (1 v., fāzēts) → 82337 (2 v.) | NPC 78819 × 1 (2 v.) | 7.3.5 burvestība 177758 piešķir Iyu 78819 ieskaiti. Abi Iyu izvietojumi izmanto mantotās maskas 2 un 4. Jāpārbauda sākotnējā pāreja uz pareizo fāzi, ieskaites izraisītājs un nodošana. |

## 2. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35235 Iyu | 81751 (1 v., fāzēts) → 75878 (1 v., fāzēts) | NPC 78819 × 1 (2 v.) | Jāpārbauda mērķu 78819 ieskaite un atlīdzība pie 75878 (1 v., fāzēts). Darba pieņemšanas nosacījumi 8/35229, 8/35233, 8/35234. |
| 35402 The Voice of Iyu | 74606 (2 v., fāzēts) → 74606 (2 v., fāzēts) | NPC 81634 × 1 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 36474. 1 kaujas ieskaite ar atlīdzību pie aktiera ar GUID 343569. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 36425 Egg Punt | 85425 (1 v.) → Jāizseko saite | NPC 85422 × 10 (18 v.) | Desmit Ravager Egg ieskaitēm vajadzīga 85422 izsaukšanas vai objekta saite. Atsevišķi jāapstiprina darba nodošanas ceļš. |
| 36460 Just Another Stick in the Wall | 85147 (1 v., fāzēts) → 74594 (4 v.) | objekts 234558 × 1 (1 v., tikai fāzēti) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 36434. 1 mijiedarbība ar atlīdzību pie aktiera ar GUID 343562. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35734 The Talon King | 82813 (1 v., fāzēts) → 81770 (4 v., fāzēts) | NPC 82946 × 30 (50 v., tikai fāzēti), NPC 82947 × 20 (13 v., tikai fāzēti) caur 82938 (18 v.), 82944 (11 v.), NPC 82950 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu 82946, 82947, 82950 ieskaite un atlīdzība pie 81770 (4 v., fāzēts). |
| 35881 Ruins of the First Bastion | Apgabala sākšana → automātiska atlīdzība | NPC 83450 × 20 (16 v.) caur 83449 (77 v.), NPC 83467 × 8 (0 v.), NPC 83452 × 1 (1 v.) | Apgabala zondē ieskaitījās pirmie 20 Frenzied Forager un Spitter. 7.3.5 burvestība 167219 piešķir 83467 Ancient Jar ieskaiti, taču vēl jāapstiprina astoņu oriģinālo burku lietošana, Malkor un atlīdzība. |
| 36473 Affliction Ridge | Apgabala sākšana → automātiska atlīdzība | NPC 81786 × 25 (0 v.) caur 80690 (71 v.), 80685 (25 v.), 80696 (14 v.), 80698 (11 v.), 80689 (7 v.), 80699 (7 v.), 85538 (6 v.), 80697 (5 v.), 80695 (3 v.), 80700 (2 v.), 80691 (2 v.), NPC 85524 × 5 (0 v.) | 7.3.5 klienta nosacījums 27805 prasa vienu no 35049 vai 34992. Kaujas mērķi 81786 pieejami, bet nav atrasts sākotnējais Ancient Seedbearer 85524 izvietojums ar klikšķi 170769. |
| 36476 South Gronn Canyon | Apgabala sākšana → automātiska atlīdzība | NPC 85528 × 15 (0 v.) caur 81206 (23 v.), 81207 (19 v.), 81518 (14 v.), NPC 75091 × 10 (41 v.), NPC 85540 × 8 (0 v.) | Klienta nosacījums 27805 prasa vienu no 35049 vai 34992. Atsevišķajam Grom’kar Peon 85540 klikšķim 170792 trūkst sākotnējā aktiera izvietojuma vai izsaukuma. |
| 36480 Valley of Destruction | Apgabala sākšana → automātiska atlīdzība | NPC 81246 × 5 (14 v.), NPC 81775 × 20 (20 v.), NPC 85567 × 15 (36 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 40 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. Horde. 40 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 36504 Evermorn Springs | Apgabala sākšana → automātiska atlīdzība | NPC 81575 × 10 (19 v.), NPC 82062 × 1 (1 v.), NPC 81553 × 3 (9 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 14 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. Horde. 14 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |

## 3. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 36520 Tailthrasher Basin | Apgabala sākšana → automātiska atlīdzība | NPC 85770 × 12 (0 v.) caur 85718 (26 v.), 85724 (11 v.), 85703 (9 v.), 85725 (6 v.), 85733 (1 v.), NPC 85733 × 1 (1 v.), NPC 85810 × 6 (0 v.) | Sākotnējie Tailthrasher un Skull Thrash izvietojumi ir datos. Burvestība 171403 izsauc Rope Spike 85810, un 171387 dod ieskaiti. Jāatrod sākotnējais sešu virvju izraisītājs. |
| 36571 Iyun Weald | Apgabala sākšana → automātiska atlīdzība | NPC 80744 × 12 (41 v.), NPC 85815 × 20 caur Thorny Leafling 85809, NPC 85807 × 6 (23 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 38 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. Horde. 38 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](iyun-weald-leafling-punt-2026-12-10.md) |
| 36590 The Howling Crag | Apgabala sākšana → automātiska atlīdzība | NPC 85877 × 5 (0 v.), NPC 85883 × 15 (0 v.) caur 85893 (16 v.), 85894 (5 v.), 86044 (5 v.), 85898 (2 v.), 85901 (1 v.), 85902 (1 v.), NPC 85884 × 1 (0 v.) caur 85898 (2 v.), NPC 85885 × 1 (0 v.) caur 85902 (1 v.), NPC 85886 × 1 (0 v.) caur 85901 (1 v.), NPC 85887 × 1 (1 v.) | 7.3.5 burvestība 171550 dod 85877 Rylak olu ieskaiti. Jāpārbauda olu ierosināšana, visu trīs atsevišķo rituālu ieskaites un atlīdzība. |
| 36603 Brimstone Springs | Apgabala sākšana → automātiska atlīdzība | NPC 85924 × 8 (33 v.), NPC 85960 × 15 (73 v.), NPC 85942 × 3 (7 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 26 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. Horde. 26 mērķu ieskaites un 61 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 36792 Bladefist Hold | Apgabala sākšana → automātiska atlīdzība | NPC 86399 × 25 (0 v.) caur 86285 (29 v.), 86416 (12 v.), 86296 (12 v.), 86286 (5 v.), 86295 (4 v.), 86482 (1 v.), 86461 (1 v.), NPC 86294 × 12 (28 v.), NPC 86455 × 1 (1 v.), NPC 86461 × 1 (1 v., tikai fāzēti), NPC 86482 × 1 (1 v.), NPC 86524 × 6 (19 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 44 mērķu ieskaites un 69 zelta atlīdzība pēc izpildes apgabalā. Horde. 44 mērķu ieskaites un 69 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 37280 Snarlpaw Ledge | Apgabala sākšana → automātiska atlīdzība | NPC 88511 × 15 (0 v.) caur 88365 (16 v.), 88358 (15 v.), 88363 (8 v.), NPC 88361 × 1 (1 v.), NPC 88819 × 6 (0 v.) caur 88811 (9 v.), 88813 (9 v.), 88812 (5 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 22 mērķu ieskaites un 73 zelta atlīdzība pēc izpildes apgabalā. Horde. 22 mērķu ieskaites un 73 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 37421 Kuuro's Claim | Apgabala sākšana → automātiska atlīdzība | NPC 80072 × 6 (17 v.), NPC 80013 × 8 (6 v.) caur 79190 (24 v.), 80345 (8 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 14 mērķu ieskaites un 65 zelta atlīdzība pēc izpildes apgabalā. Horde. 14 mērķu ieskaites un 65 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 37422 Zangarra | Apgabala sākšana → automātiska atlīdzība | NPC 79335 × 6 (25 v.), NPC 79333 × 1 (7 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 7 mērķu ieskaites un 65 zelta atlīdzība pēc izpildes apgabalā. Horde. 7 mērķu ieskaites un 65 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 36500 The Razorbloom | Apgabala sākšana → automātiska atlīdzība | NPC 81617 × 12 (25 v.) caur 82841 (7 v.), NPC 81634 × 1 (1 v.), NPC 85732 × 25 (70 v., tikai fāzēti) | Klienta nosacījums 27803 prasa vienu no 35064 vai 35149. Kaujas mērķi sasniedzami, bet zondē izvietotā Toxic Slimemold 85732 fāzes 3916 tuvošanās vēl nedeva gaidīto ieskaiti. Jāpārbauda faktiskā uzkāpšana uz 25 slimemold un atlīdzība. |
| 35379 Hemet's Happy Hunting Grounds | Apgabala sākšana → automātiska atlīdzība | NPC 81902 × 15 (63 v.), NPC 82202 × 1 (1 v.), NPC 82205 × 1 (1 v.), NPC 82209 × 1 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance. 18 mērķu ieskaites un 73 zelta atlīdzība pēc izpildes apgabalā. Horde. 18 mērķu ieskaites un 73 zelta atlīdzība pēc izpildes apgabalā. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |

## 4. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 36165 No Time to Waste | 83904 (1 v., fāzēts) → 84261 (1 v.) | NPC 84289 × 1 (0 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 36048. 1 mijiedarbība ar atlīdzību pie aktiera ar GUID 343404. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 36166 No Time to Waste | 83903 (1 v., fāzēts) → 84259 (1 v., fāzēts) | NPC 84289 × 1 (0 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 36047. 1 mijiedarbība ar atlīdzību pie aktiera ar GUID 343398. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35272 One of Our Own | 81890 (1 v., fāzēts) → 81890 (1 v., fāzēts) | NPC 80153 × 1 (3 v., tikai fāzēti) | Piedāvājums 81890 redzams fāzē 3368 pēc 35671. Shadow-Sage Iskar 80153 pusē ieskaite saistīta ar izvēlni 16640. Jāpārbauda īstā atbilde, NPC fāze un atgriešanās. |
| 35274 One of Our Own | 81891 (1 v., fāzēts) → 81891 (1 v., fāzēts) | NPC 80153 × 1 (3 v., tikai fāzēti) | Piedāvājums 81891 redzams fāzē 3368 pēc 35671. Shadow-Sage Iskar 80153 pusē ieskaite saistīta ar izvēlni 16640. Jāpārbauda Alliance saruna un atgriešanās. |
| 35215 The Voice of Iyu | 231903 (1 v., objekts) → 81588 (1 v., fāzēts) | NPC 81634 × 1 (1 v.) | Sākuma objekts 231903 atrodams ar GUID 117481, un 81634 ir izvietots. Jāpārbauda tiešā pieņemšana no objekta pēc 35213 un atgriešanās pie Thaelin. |
| 35298 Flame On | 81443 (1 v.) → 82468 (1 v., fāzēts) | NPC 82186 × 1 (0 v.), NPC 81567 × 1 (1 v., tikai fāzēti) | Pārbaudīti darba pieņemšanas nosacījumi 35091, 35211 un 36428. Plunger 82186 un brauciena 81567 ieskaites jāizseko līdz īstajai lidošanas ierīcei un nodošanai. |
| 35169 And Justice for Thrall | 79576 (1 v.) → 81412 (1 v., fāzēts) | NPC 81404 × 1 (0 v.), NPC 82133 × 1 (0 v.) | Yrel pārejas ieskaite 81404 un Garrosh 82133 sastopamas kā atsevišķi mērķi. Jāpārbauda vārtu saruna, divkauja un varoņa atgriešanās pie Yrel. |
| 35171 And Justice for Thrall | 80003 (1 v.) → 81415 (1 v., fāzēts) | NPC 81414 × 1 (0 v.), NPC 82133 × 1 (0 v.) | Durotan vārtu sarunai ir sava ieskaite 81414. Vajadzīgi 34918, 35098 un 35158, pēc tam jāpārbauda kopīgā Garrosh 82133 ieskaite un faktiska nodošana. |
| 35372 The Call of Oshu'gun | 82138 (1 v., fāzēts) → 82179 (1 v., fāzēts) | NPC 81867 × 1 (0 v.), NPC 81882 × 1 (0 v.) | Jāatrod mērķa 81867 izsaukums vai ieskaites avots 1116 kartē. Jāatrod mērķa 81882 izsaukums vai ieskaites avots 1116 kartē. |
| 35665 We Have Company | 82610 (4 v., fāzēts) → 82832 (2 v., fāzēts) | NPC 81056 × 1 (1 v., tikai fāzēti), NPC 81356 × 1 (0 v.) | Jāatrod mērķa 81356 izsaukums vai ieskaites avots 1116 kartē. Darba pieņemšanas nosacījumi 8/35664, 8/35693. |

## 5. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35152 The Sparring Arena | 79320 (1 v., fāzēts) → 76688 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 79320 (1 v., fāzēts) līdz atlīdzībai pie 76688 (1 v., fāzēts). Darba pieņemšanas nosacījumi 8/34698, 8/34699, 8/34700, 8/34702, 8/34703. |
| 35174 Pale Moonlight | 79457 (0 v.) → 79218 (1 v., fāzēts), 79457 (0 v.) | NPC 81670 × 1 (1 v., tikai fāzēti), NPC 79205 × 8 (36 v., tikai fāzēti) | TDB papildu saites creature_questender 79470. |
| 35208 Dark Iron Down | 81588 (1 v., fāzēts) → 81600 (1 v., fāzēts), 81601 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 81588 (1 v., fāzēts) līdz atlīdzībai pie 81600 (1 v., fāzēts), 81601 (0 v.). |
| 35210 A Great Escape | 236140 (1 v., objekts) → 84131 (2 v., fāzēts) | NPC 88164 × 1 (0 v.) | Sākuma objekts 236140 atrodams izvietojumā 117763, un tuneļa lietošanai norādīta 28498. Jāpārbauda iziešanas pāreja līdz 88164 ieskaitei un satikšanās ar Rexxar. |
| 35212 Deeproot | 75136 (3 v., fāzēts) → 81588 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 75136 (3 v., fāzēts) līdz atlīdzībai pie 81588 (1 v., fāzēts). |
| 35218 Iron Horde Orders | 80856 (2 v., fāzēts) → 233391 (1 v., objekts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 80856 (2 v., fāzēts) līdz atlīdzībai pie 233391 (1 v., objekts). Darba pieņemšanas nosacījumi 8/35037, 8/35934. |
| 35238 New Owner | 79853 (1 v.) → 79853 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 79853 (1 v.) līdz atlīdzībai pie 79853 (1 v.). |
| 35239 New Owner | 79853 (1 v.) → 79853 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 79853 (1 v.) līdz atlīdzībai pie 79853 (1 v.). |
| 35243 The Dark Lady's Gift | 81765 (1 v.) → 81765 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 81765 (1 v.) līdz atlīdzībai pie 81765 (1 v.). |
| 35249 Powering the Defenses | 78577 (1 v.) → 77737 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 78577 (1 v.) līdz atlīdzībai pie 77737 (1 v.). |

## 6. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35255 Power of the Genesaur | 75878 (1 v., fāzēts) → 75127 (4 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 75878 (1 v., fāzēts) līdz atlīdzībai pie 75127 (4 v.). |
| 35275 Inspecting the Troops | 81890 (1 v., fāzēts) → 81913 (1 v., fāzēts) | Saruna vai stāsta notikums | **Pārbaudīts līdz atlīdzībai.** Horde pēc 35272. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 343371. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35276 Inspecting the Troops | 81891 (1 v., fāzēts) → 81915 (1 v., fāzēts) | Saruna vai stāsta notikums | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35274. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 343391. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35285 Follow that Hotrod! | 81784 (1 v., fāzēts) → 81972 (1 v., fāzēts) | Saruna vai stāsta notikums | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35081, 35082. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 343429. Horde pēc 35081, 35082. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 343429. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35295 What's Theirs is Ours | 81959 (1 v., fāzēts) → 81961 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 81959 (1 v., fāzēts) līdz atlīdzībai pie 81961 (1 v., fāzēts). |
| 35317 The Dark Heart of Oshu'gun | 81953 (1 v., fāzēts) → 82070 (1 v., fāzēts) | NPC 82052 × 1 (0 v.), NPC 82053 × 1 (0 v.) caur 81556 (1 v.) | Jāatrod mērķa 82052 izsaukums vai ieskaites avots 1116 kartē. Darba pieņemšanas nosacījumi 8/35144, 8/35145. |
| 35356 Someone's Missing Arrow | Jāizseko saite → 82094 (1 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35377 Someone's Missing Axe | Jāizseko saite → 82080 (1 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. Darba pieņemšanas nosacījumi 6/67. |
| 35380 Second in Command | 82126 (1 v., fāzēts) → 82194 (1 v., fāzēts) | Saruna vai stāsta notikums | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35353. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 323789. Horde pēc 35353. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 323789. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35396 The Dark Heart of Oshu'gun | 82181 (1 v., fāzēts) → 82214 (1 v., fāzēts) | NPC 82052 × 1 (0 v.), NPC 82053 × 1 (0 v.) caur 81556 (1 v.) | Jāatrod mērķa 82052 izsaukums vai ieskaites avots 1116 kartē. Darba pieņemšanas nosacījumi 8/35397, 8/35398. |

## 7. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35416 Power of the Genesaur | 82337 (2 v.) → 74594 (4 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 82337 (2 v.) līdz atlīdzībai pie 74594 (4 v.). |
| 35487 We Burn the Dead | 82274 (0 v.) → 82274 (0 v.) | NPC 85563 × 6 (22 v.) caur 85593 (4 v.) | Jāpārbauda mērķu 85563 ieskaite un atlīdzība pie 82274 (0 v.). |
| 35511 Kaz the Shrieker | 82338 (2 v.) → 74606 (2 v., fāzēts), 82228 (1 v., fāzēts), 82338 (2 v.) | Saruna vai stāsta notikums | Darba papildu saites creature_questender 74606, creature_questender 82338. |
| 35537 News from Spires of Arak | 79627 (1 v.) → 78487 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 79627 (1 v.) līdz atlīdzībai pie 78487 (1 v., fāzēts). |
| 35549 Honoring a Hero | 82403 (1 v., fāzēts) → 81929 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 82403 (1 v., fāzēts) līdz atlīdzībai pie 81929 (1 v.). |
| 35550 Surviving in a Savage Land | 82402 (1 v., fāzēts) → 81920 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 82402 (1 v., fāzēts) līdz atlīdzībai pie 81920 (1 v.). |
| 35554 News from Spires of Arak | 79618 (1 v.) → 81492 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 79618 (1 v.) līdz atlīdzībai pie 81492 (0 v.). |
| 35556 The Secrets of Gorgrond | 81492 (0 v.), 232397 (0 v., objekts), 232400 (0 v., objekts) → 80978 (4 v.) | saruna 81103 × 1 (0 v.) | TDB papildu saites gameobject_queststarter 232398. Darba papildu saites creature_queststarter 81492. |
| 35557 The Secrets of Gorgrond | 232416 (0 v., objekts), 233291 (0 v., objekts), 237022 (0 v., objekts) → 74594 (4 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 232416 (0 v., objekts), 233291 (0 v., objekts), 237022 (0 v., objekts) līdz atlīdzībai pie 74594 (4 v.). |
| 35596 Feline Friends Forever | 80083 (1 v.) → 80083 (1 v.) | Saruna vai stāsta notikums | **Pārbaudīts līdz atlīdzībai.** Alliance. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 320974. Horde. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 320974. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |

## 8. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35611 Return to Veil Terokk | 79748 (12 v.) → 81770 (4 v., fāzēts) | Saruna vai stāsta notikums | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35286. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 343440. Horde pēc 35277. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 343440. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35636 All Due Respect | 79890 (1 v.) → 82621 (1 v., fāzēts) | priekšmets 111850 × 1, priekšmets 111892 × 1 | Jāpārbauda mērķu 111850, 111892 ieskaite un atlīdzība pie 82621 (1 v., fāzēts). |
| 35642 Mysterious Pod | Jāizseko saite → 82476 (2 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35666 Rangari in the Red | 75146 (3 v., fāzēts) → 80762 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 75146 (3 v., fāzēts) līdz atlīdzībai pie 80762 (1 v., fāzēts). |
| 35667 Skulltakers in Crimson Fen | 82732 (1 v., fāzēts) → 81218 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 82732 (1 v., fāzēts) līdz atlīdzībai pie 81218 (1 v., fāzēts). |
| 35704 When All Is Aligned | 84262 (1 v., fāzēts) → 81770 (4 v., fāzēts) | NPC 82806 × 80 (7 v., tikai fāzēti) caur 82817 (132 v.), 88648 (49 v.), 82803 (44 v.), 83487 (6 v.), 82804 (2 v.), 86287 (1 v.), NPC 77857 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu 82806, 77857 ieskaite un atlīdzība pie 81770 (4 v., fāzēts). |
| 35707 Tangleheart | 85077 (1 v., fāzēts) → 82574 (2 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 85077 (1 v., fāzēts) līdz atlīdzībai pie 82574 (2 v., fāzēts). |
| 35708 Tangleheart | 85119 (1 v., fāzēts) → 82575 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 85119 (1 v., fāzēts) līdz atlīdzībai pie 82575 (1 v., fāzēts). |
| 35718 Back on Track | 82713 (1 v.) → 82786 (1 v.) | Saruna vai stāsta notikums | **Pārbaudīts līdz atlīdzībai.** Horde pēc 35706. Piedāvājums un stāsta nodošana ar atlīdzību pie aktiera ar GUID 325680. [Kvesta audits](draenor-exploration-and-area-rewards-2026-12-10.md) |
| 35733 Rites of the Talonpriests | 81770 (4 v., fāzēts) → 82813 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 81770 (4 v., fāzēts) līdz atlīdzībai pie 82813 (1 v., fāzēts). |

## 9. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35807 Trophy of Glory: Erosian | Jāizseko saite → 74594 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35808 Trophy of Glory: Erosian | Jāizseko saite → 75127 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35809 Trophy of Glory: Dessicus | Jāizseko saite → 75127 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35810 Trophy of Glory: Dessicus | Jāizseko saite → 74594 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35811 Trophy of Glory: Crater Lord Igneous | Jāizseko saite → 74594 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35812 Trophy of Glory: Crater Lord Igneous | Jāizseko saite → 75127 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35814 Trophy of Glory: Fungal Praetorian | Jāizseko saite → 74594 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35815 Trophy of Glory: Charl Doomwing | Jāizseko saite → 74594 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35817 Trophy of Glory: Roardan the Sky Terror | Jāizseko saite → 75127 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35818 Trophy of Glory: Roardan the Sky Terror | Jāizseko saite → 74594 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |

## 10. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35819 Trophy of Glory: Khargax the Devourer | Jāizseko saite → 74594 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35820 Trophy of Glory: Khargax the Devourer | Jāizseko saite → 75127 (4 v.) | Saruna vai stāsta notikums | Jāatrod kvesta aktivizēšana. |
| 35828 I Drew Aggro...culture | 80874 (0 v.) → 75136 (3 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 80874 (0 v.) līdz atlīdzībai pie 75136 (3 v., fāzēts). |
| 35882 The Interest of Bruto | 77014 (3 v., fāzēts) → 77014 (3 v., fāzēts) | Saruna vai stāsta notikums | Darba papildu saites creature_queststarter 77014. |
| 35895 Terokk's Fall | 82813 (1 v., fāzēts) → 81770 (4 v., fāzēts) | NPC 83599 × 1 (1 v., tikai fāzēti), objekts 233382 × 1 (1 v., tikai fāzēti), NPC 83600 × 20 (46 v., tikai fāzēti), NPC 83647 × 5 (7 v., tikai fāzēti) | Jāpārbauda mērķu 83599, 233382, 83600, 83647 ieskaite un atlīdzība pie 81770 (4 v., fāzēts). Darba pieņemšanas nosacījumi 8/35734. |
| 35896 The Avatar of Terokk | 84122 (1 v., fāzēts) → 81770 (4 v., fāzēts) | NPC 84120 × 25 (0 v.) caur 84032 (14 v.), 84035 (5 v.), 84086 (4 v.), 84087 (2 v.), NPC 84058 × 4 (4 v., tikai fāzēti), NPC 84053 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu 84120, 84058, 84053 ieskaite un atlīdzība pie 81770 (4 v., fāzēts). |
| 35897 The Missing Piece | 81770 (4 v., fāzēts) → 82813 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 81770 (4 v., fāzēts) līdz atlīdzībai pie 82813 (1 v., fāzēts). |
| 35907 Attempted Murder | 83529 (1 v., fāzēts) → 83608 (1 v., fāzēts) | NPC 83551 × 1 (0 v.) | Jāatrod mērķa 83551 izsaukums vai ieskaites avots 1116 kartē. |
| 35915 Attempted Murder | 83549 (1 v., fāzēts) → 83609 (1 v., fāzēts) | NPC 83551 × 1 (0 v.) | Jāatrod mērķa 83551 izsaukums vai ieskaites avots 1116 kartē. |
| 35921 Bread and Circuses | 83606 (2 v.) → 79188 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda stāsta pāreja no 83606 (2 v.) līdz atlīdzībai pie 79188 (1 v.). Darba pieņemšanas nosacījumi 6/469. |

## Serveru un diagnostikas pārbaude

`2026_12_10_26_iyun_weald_leafling_punt.sql` darba MySQL saņēma statusu `RELEASED`. Pēc ielādes `bnetserver` un `worldserver` sasniedza gatavību un noslēdzās ar kodu 0. Darba avāriju mape palika tukša, un esošais `DBErrors.log` saglabāja 14 337 baitus. Izolētā MariaDB noslēdzās ar kodu 0 pēc sintētisko tēlu testa ierakstu tīrīšanas.

Ar atjaunināto zondi atkārtoti pārbaudīti arī 102 iepriekšējie atlīdzību ceļi. *Plant Pruning* atkārtoti sasniedza visas 12 kaujas ieskaites. Atsevišķais 152565 notikums vēl jāierosina.

Vietējā `build-extractors/bin/Release/fixed/2026-12-10-draenor-quest-batches-seventh/` saglabātas 268 diagnostikas un pārbaužu kopijas ar pārbaudītiem SHA-256. Manifesta SHA-256 ir `B6F8ECCC406E7AC82EDA50DD35595F8E0AC7D586C8ADF2F707B4A7DCEC5CBC2D`. Izņemts pagaidu zondes izpildfails, objekta fails, saistīšanas karte un simboli, atbrīvojot 193 079 302 baitus. Dzēšanas manifesta SHA-256 ir `BCC381109D4FD495E28BB54F5215C63F80EF3C84C8B987C591C67B4EC4EB8776`. Pēc tīrīšanas pārbaudītas darba bināro failu, konfigurāciju, saistīšanas bibliotēku un žurnāla kontrolsummas.
