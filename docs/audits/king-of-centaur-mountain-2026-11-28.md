# King of Centaur Mountain (13995)

## Cēlonis

Gorgal `34634` sāk aizsardzību pēc pieņemtā kvesta, iziet maršruta piecus punktus un ar `65804` uzstāda Horde Banner `195148`. Trīs Kolkar Wrangler `3272` pāri un Kurak `34635` tiek izsaukti no laika saraksta `3463401`. Vecā Kurak pāreja `2→3` pēc uzbrukuma sākšanas sūtīja Gorgal `DATA(1,1)`. Gorgal rinda `5` aizsāka pazušanu. SmartAI vispirms noņēma redzamību un piecas sekundes vēlāk noņēma pašu tēlu. Tas sākās ar dzīvu Kurak. Ierakstā pārskatīti visas 1:45 secības kadri ar četru sekunžu soli. Tajos Gorgal ir klāt Kurak cīņā, un uzdevuma nodošanai ir atsevišķs tēls. [Spēles ieraksts](https://www.youtube.com/watch?v=4n2vISi1nX8)

## Labojums

- Migrācija `2026_11_28_25_king_of_centaur_mountain.sql` izņem priekšlaicīgo signālu un tā saņēmēju, piesaista Gorgal esošajam novietojumam `87547` un piektā punkta notikumu precīzajam maršrutam `34634`. Kurak uzbrukums izsaucējam, trīs viļņi un karoga burvestība izmanto esošos datus.
- Gorgal paliek līdz paša izsauktā Kurak faktiskajai nāvei. Pēc īsas divu sekunžu pauzes Gorgal un atlikušie dzīvie uzbrucēji aiziet. Kurak līķis paliek laupīšanai. Kvesta vienīgo mērķi `266467` pilda parastā nogalināšanas un grupas ieskaites loģika. Kvestu nodod `34638`.
- Mēģinājums pieder spēlētājam ar aktīvu kvestu. Atmešana, aiziešana, zaudētais Kurak un taimauts atceļ gaidošās darbības un izved attiecīgā mēģinājuma dzīvos uzbrucējus. Pēc atcelta mēģinājuma ar nepabeigtu kvestu saruna ar sākuma vietā atgriezušos Gorgal ļauj mēģināt vēlreiz. Gorgal faktiska nāve nepabeigtu aizsardzību atzīmē kā neizdevušos tās uzsācējam.
- SmartAI maršruta beigās dzēš iepriekšējā punkta sasniegšanas stāvokli. Ja atcelšanas brīdī pēdējā punkta paziņojums jau bija saņemts, nākamais mēģinājums sāk savu maršrutu no pirmā punkta.

## Pārbaude

- Native pārbaude lieto īsto SmartAI, piecus datubāzes maršruta punktu paziņojumus, karoga burvestību, trīs Kolkar pārus un Kurak. Tā pārbauda Gorgal redzamību, kamēr Kurak ir dzīvs, svešu `DATA` un dzīva aktiera nāves paziņojumu, īstu spēlētāja un pavadoņa vienu letālu sitienu, tuvā un attālā grupas biedra atšķirīgo ieskaiti, atkārtotu nāves apstrādi, ceļa atcelšanu pēdējā punktā, atkārtošanu sarunā, pazudušu Kurak un Gorgal nāvi. Pārbaude izmanto atsevišķas pagaidu tēlu un autorizācijas shēmas.
- Veco datu pārbaudē Gorgal kļuva neredzams, kamēr Kurak vēl bija dzīvs. Tas bija sagaidītais kļūdas atkārtojums. Migrācija divreiz sekmīgi palaista izolētajā datubāzē. Ar labotajiem datiem tas pats tests pabeidza visu secību ar procesa kodu 0, tukšu `stderr`, tukšu `DBErrors.log` un bez jauna avārijas ziņojuma.
- Agrīnā pārbaudes versija vienā lielā solī patērēja vairāku SmartAI rindu taimerus. Kļūdainās pārbaudes atkāpšanās laikā pagaidu uzbrucēji vēl turēja norādi uz pārbaudes Gorgal. Steks no `Map::UnloadGrid` noveda līdz `Unit::_removeAttacker`. Pārbaudē ieviesti 100 ms soļi un pirms tēla izņemšanas izbeigta tā cīņa. Tika ielādētas arī Kurak laupījuma rindas un kvesta mērķa karogi, apstrādāta aizkavētā ieskaite un atvērta privātā tēlu shēma, ko izmanto Gorgal atdzimšana. Atvienošanās brīdinājumi privātajā MariaDB sakrita ar šo testa procesu avārijām.
- Klientā vēl jāpārbauda gājiens pa visu nogāzi, karoga attēlojums un redzamība dažādos attālumos, Gorgal veselība dabiskā cīņā, kā arī nodošana `34638`.

## Uzlikšana un tīrīšana

- Gala saistīšanā apstiprināti aktuālie `scripts.lib` un `game.lib`, kā arī Gorgal nāves apstrādes, atjauninājuma un `SmartAI::EndPath` simboli. Kanoniskais `worldserver.exe` sakrīt ar pārbaudīto būvējumu, kura SHA-256 ir `B382BA4A6A74987FD6FEB0FDE71E0D6A4DBCA93661641F30875B0B328B27818E`.
- Kanoniskais serveris ielādēja migrāciju un sasniedza `ready`. Dzīvā MariaDB apstiprināja `RELEASED` ar SHA-1 `A957DDDE201CFF7091B92BD7480B6D41DE38335F`, jauno Gorgal skriptu, Kurak uzbrukuma notikumu bez pazušanas saites un kvesta nodošanu `34638`. Pārbaudes procesam izpildīts parastais `server shutdown 0`. Tas beidzās ar kodu 0. Kanoniskajā startā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Privātā MariaDB arī apstājās ar parasto izslēgšanu.
- Diagnostikas oriģināli glabājas vietējā `build-extractors/bin/Release/fixed/2026-11-28-king-of-centaur-mountain`. Ar SHA-256 pārbaudīti 240 faili. Dzēsti 29 testa būvējuma un pagaidu konfigurācijas faili, kopā 913 743 440 baiti. Atcelšanas kopija ir vietējā `.codex/centaur-defense-20261128/worldserver.previous.exe`. Pēc tīrīšanas kanonisko bināro un konfigurācijas failu kontrolsummas sakrita.
