# Wings of Steel (37139)

## Cēlonis un labojums

- Azshara transportlīdzeklim `490` Legion `26972` datos ir viena sēdvieta `5466` bez `CAN_CONTROL`. Sēdošais spēlētājs nekļūst par īpašnieku vai vadītāju. Vecā 17. punkta darbība `OWNER_OR_SUMMONER` neatdeva šo pasažieri. Saistītais `68576` tik un tā izsēdināja viņu.
- Izmanto faktisko pasažieri no sēdvietas `0` pēc native maršruta `37139` pabeigšanas. Uz viņu uzliek oriģinālo `12438` Slow Fall. Pēc auras apstiprināšanas izsauc kopīgo `68576` un pārbauda faktisku izsēdināšanu. Saglabātas visas 17 maršruta pozīcijas, `46598` iekāpšana, `68576` kopīgā apstrāde un esošais SmartAI atgriešanās taimeris.
- Ja auras uzlikšanu vai izsēdināšanu uz laiku noraida, noslēgumam ir līdz četriem mēģinājumiem kopā. Ja aura joprojām nav pieejama, pasažieris paliek sēdvietā, un serveris ieraksta brīdinājumu. Iekāpšanas nosacījums aizver jau aizņemtu sēdvietu un pabeigtu lidojumu. Ja native iekāpšanas notikums, kas jau bija rindā, nonāk līdz aktierim pēc ierašanās, tas saņem to pašu aizsargāto izsēdināšanu bez jauna maršruta sākšanas.

## Pārbaude

- `Test-QuestObjectLootNative.ps1 -WingsOfSteel` izmantoja īsto SpellClick paketi, statisko Wings of Steel `101057` novietojumu, native sēdvietu un servera kustību pa visiem maršruta punktiem. Vecā datu versija 17. punktā izsēdināja pasažieri bez auras.
- Labotajā izpildē pārbaudīta cita spēlētāja iekāpšanas noraidīšana aizņemtā sēdvietā, brīvprātīga agrā izkāpšana un jauna braucēja iekāpšana. Ar bloķētu `12438` pēdējā punktā pasažieris palika sēdvietā. Pēc bloķējuma noņemšanas saņēma auru un native izsēdināšanu. Tuvumā esošs spēlētājs auru automātiski nesaņēma. Atsevišķi pārbaudīta native iekāpšanas callback apstrāde pēc ierašanās, atdzimšana ar atkārtotu iekāpšanu un kopīgā `68576` izsēdināšana Military Gyrocopter `37145`.
- Sākotnējās testa sagataves labojumi izmantoja faktiskā maršruta kartes struktūru un pirms tuvuma pārbaudes apstādināja agrās izkāpšanas kustību, lai testa blakusstāvētājs paliktu ierašanās vietā. Labotais skrējiens beidzās ar kodu 0, tukšu `stderr` un bez jauniem brīdinājumiem, avāriju failiem vai `DBErrors.log` ierakstiem. Ilgstošas atteices brīdinājums pārskatīts kodā. WoW klientā vēl jāpārbauda pasažiera modelis, kamera, krišanas ātruma attēlojums un faktiskā nosēšanās.

## Uzlikšana

- Migrācija divreiz sekmīgi izpildīta izolētajā MariaDB. Gala saistīšanā apstiprinātas aktuālās `scripts.lib` un `game.lib`, Wings of Steel AI un iekāpšanas nosacījuma simboli. Kanoniskā `worldserver.exe` SHA-256 ir `CD7DCD48E7673766F5E503E7DA8547F8D699FEF13974FF1DD9A878B055895D02`.
- Kanoniskais serveris sasniedza `ready` un beidza darbu ar kodu 0. Dzīvā MariaDB apstiprināja `2026_11_29_06_wings_of_steel.sql` stāvokli `RELEASED` ar SHA-1 `7636C67565980A07DA263623339BA07138289C38`, 17 maršruta punktus, oriģinālo iekāpšanas darbību un jauno nosacījumu. Apstiprināts arī kopīgais `68576` skripts un Military Gyrocopter 15 punktu maršruts. Startā nebija jaunu brīdinājumu, avāriju failu vai `DBErrors.log` ierakstu. Izolētā MariaDB izslēdzās ar kodu 0.
- Vietējā `build-extractors/bin/Release/fixed/2026-11-29-wings-of-steel` arhīvā ir 118 faili ar pārbaudītām SHA-256 kontrolsummām. Izdzēsti 16 pagaidu faili, kopā 900 357 089 baiti. Saglabāta atcelšanas kopija `.codex/wings-of-steel-20261129/worldserver.previous.exe`. Kanoniskās konfigurācijas un izpildfaila kontrolsummas pēc tīrīšanas sakrita.
