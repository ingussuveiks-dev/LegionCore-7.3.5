# Azsharite Experiment Number Two (14388)

## Cēlonis

Gormungan izvēle `10780/2` pārbaudīja aktīvu kvestu un `Shrunkified`, bet pati darbība atlasīja Rocketway Rat `36437` piecu jardu rādiusā. Ķēde turpinājās, ja atlasē nebija nevienas žurkas. Izvēle varēja dot progresu spēlētājam uz zemes un iedarboties uz cita spēlētāja žurku. Apdullināšanu `68749` mēģināja izpildīt Gormungan pēc žurkas izņemšanas. Legion `26972` datos burvestības pirmais efekts mērķē sava izpildītāja pasažieri sēdvietā `0`.

Kvesta teksts paredz samazināšanu pie Assistant Greely, iekāpšanu žurkā un braukšanu pie Gormungan. Pārbaudīti 2017. gada spēles ieraksta metadati un apraksts. Video straumes piekļuve tika liegta, tāpēc secības attēlojums un klienta laiki paliek atvērti. [2017. gada spēles ieraksta apraksts](https://www.youtube.com/watch?v=txewHayRmwI)

## Labojums

- Greely sākotnējā izvēle joprojām uzliek `68710`. Esošais Rocketway Rat klikšķis `46598` papildus aktīvajam kvestam prasa samazināšanas auru. Serveris sasaista braucēju ar viņa pašreizējo kvesta pieņemšanu, kad native iekāpšana ieraksta pasažieri transportlīdzekļa `519` sēdvietā `0`.
- **SQUEAK!!** tiek parādīts dalībniekam ar īstu, derīgu braucienu. Izvēles apstrāde otrreiz pārbauda parādīto izvēli, sēdvietu, dzīvo žurku un Gormungan novietojumu `250495`. Tieši braucēja žurka izpilda `68749` un apdullina savu pasažieri, kamēr viņš ir sēdvietā. Pēc apstiprinātās auras žurkas īstā nāve izlaiž braucēju. Pēc tam darbojas sākotnējais dialogs, samazināšanas auras noņemšana, `36438` ieskaite un sarunas aizvēršana.
- Auras zudums vai atmests kvests pārtrauc braucienu un ļauj mēģināt atkārtoti. Ja apdullināšanas burvestība tiek noraidīta, dzīvā žurka un brauciens paliek pieejami atkārtotai sarunai. Native vadības maiņas laikā var pārbaudīt arī sākotnējā, uz laiku apturētā žurkas skripta datus.
- Turpinājumā lietots esošais SmartAI `36438` ieskaites izsaukums ar tā parastajiem attāluma un grupas nosacījumiem. To iedarbina braucējs pēc derīgas sarunas. Iepriekšējo `14377` un `14385` sarunas pārejas izmanto savus sākotnējos mērķus. Esošajiem saglabātajiem `36438` skaitītājiem datu forma bija vienāda visiem saņemšanas ceļiem, un migrācija tos saglabā.

## Pārbaude

- `Test-QuestObjectLootNative.ps1 -AzshariteRat` izmanto faktiskos Greely, Gormungan un žurku novietojumus, sākotnējos dialogu nosacījumus un native sarunas un klikšķa paketes. Ar vecajiem datiem pārbaude atkārtoja neatļauto izvēles iznākumu uz zemes. Ar labotajiem datiem tas pats mēģinājums saglabāja gan dzīvu blakus žurku, gan nepabeigtu kvestu.
- Native pārbaude aptver derīgu Greely auru, atteikumu spēlētājam bez kvesta vai auras, faktiskas sēdvietas, pilno `Creature::Update` ceļu, atmešanu un jaunu pieņemšanu, auras zudumu, neveiksmīgu apdullināšanu un atkārtotu izvēli. Divi neatkarīgi braucēji pabeidza savas darbības atsevišķi. Tuvumā esošs tiesīgs grupas biedrs saņēma parasto kopīgo ieskaiti pēc pārbaudīta braucēja darbības.
- Iziets arī viss `14377` sarunas ceļš no `10780` līdz `10786` un `14385` izvēle ar priekšmetu `49230`. Pārbaudīti abu kvestu sākotnējie mērķi. Klientā vēl jāpārbauda brauciens, apdullināšanas un izbīļa attēlojums un kvesta nodošana Greely.

## Uzlikšana un tīrīšana

- Migrācija divreiz sekmīgi palaista izolētajā MariaDB. Labotā native pārbaude beidzās ar kodu 0, tukšu `stderr` un tukšu `DBErrors.log`. Abās salīdzinājuma pārbaudēs nebija jaunu avāriju failu vai servera brīdinājumu. Privātā MariaDB izslēdzās ar kodu 0.
- Gala saistīšanā apstiprināti aktuālie `scripts.lib` un `game.lib` un abu aktieru jaunie skripti. Uzliktā `worldserver.exe` SHA-256 ir `CED626FA427DFF4E71A7D550BDDB02A438A68018023EE05277209B4C648D9F00`.
- Kanoniskais serveris ielādēja `2026_11_29_02_azsharite_rat.sql`, sasniedza `ready` un pēc `server shutdown 0` beidzās ar kodu 0. Dzīvā MariaDB apstiprināja `RELEASED` ar SHA-1 `E1CCF8107B2653796DAB9562EE706684E8AF7306`, abu skriptu piesaistes, Greely un Gormungan saites, kā arī papildinātos sarunas un iekāpšanas nosacījumus. Kanoniskajā startā nebija jaunu brīdinājumu, avāriju vai `DBErrors.log` ierakstu.
- Vietējā `build-extractors/bin/Release/fixed/2026-11-29-azsharite-rat` arhīvā ar SHA-256 pārbaudīts 101 diagnostikas fails. Dzēsti 16 testa būvējuma un pagaidu konfigurācijas faili, kopā 893 207 286 baiti. Saglabāta atcelšanas kopija `.codex/azsharite-rat-20261129/worldserver.previous.exe`. Pēc tīrīšanas kanonisko izpildfailu un konfigurācijas kontrolsummas sakrita.
