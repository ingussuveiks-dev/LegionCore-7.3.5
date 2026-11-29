# Club Foote (14034)

## Cēlonis

Chief Engineer Foote `34754` pirmajai sarunas izvēlei `10556/0` bija secība, kas pēc spēlētāja sitiena animācijas mēģināja ielikt somā Ship Schematics `46827` un pēc tam izsauca Foote nāvi. SmartAI priekšmeta darbība turpināja saiti arī pēc neveiksmīga `Player::AddItem`. Dzīvajos datos Foote laupījumam nebija šo shēmu. Kvestam ir viens priekšmeta mērķis `264764`, un Gazlowe `3391` to pieņem un nodod.

Esošās sarunas izvēles `10556/0` un `10556/1` lieto pretējus auras `58951` nosacījumus uz paša Foote. Spēles ieraksta apraksts apstiprina secību no apdullināšanas līdz kabatu pārmeklēšanai un kautiņa sākumu pie pirmās izvēles. Bija pieejams apraksts un ieraksta metadati. Video straumes piekļuve tika liegta, tāpēc kadru secība, poza un sākotnējais apdullinājuma ilgums no ieraksta nav pārbaudīti. [Spēles ieraksta apraksts](https://www.youtube.com/watch?v=ttoBWpFKv7g)

## Labojums

- Migrācija atrauj priekšmeta ielikšanu un tiešo nāvi no pirmās izvēles. Foote esošajam novietojumam `87316` piesaista skriptu, kas pārbauda dzīvu tēlu, sarunas attālumu, parādīto izvēli, aktīvu kvestu un jau piederošas shēmas.
- Pirmā izvēle uzliek `58951`, nogulda Foote un pēc veiksmīgas auras uzlikšanas izpilda esošo spēlētāja animāciju un Sashya izsaukumu ar diviem `34707`. Legion `26972` katalogā `58951` ir paliekoša `6/4` aura. Foote gadījumam izvēlēts 60 sekunžu limits. Pēc tā atgriežas iepriekšējā poza. Inženierijas sarunas `10556/2` datubāzes nosacījums ir aktīvs kvests `40880`.
- Pārmeklēšanai vajag dzīvu Foote ar šī skripta auru un otro izvēli. Pēc pilnu somu atteikuma shēmu paņemšanu var atkārtot. Veiksmīga izvēle iedod vienu īstu priekšmetu. Kvesta progress un atlīdzības atļauja nāk no esošās priekšmetu apstrādes.

## Pārbaude

- Native pārbaude izmanto īstos Foote un Sashya novietojumus, datubāzes sarunas nosacījumus, WoW sarunas paketes, somas un priekšmeta mērķi. Vecā datu versija ar pilnām somām atkārtoja Foote nāvi bez shēmām. Migrācija divreiz sekmīgi palaista izolētajā MariaDB.
- Ar labotajiem datiem pārbaudītas abas redzamās izvēles, nepareiza izvēļu secība, divu Sashya tēlu izsaukums, atkārtota izvēle, atteikums spēlētājam bez kvesta, pilna soma, vēlāk saņemts viens priekšmets, atlīdzības atļauja un inženierijas izvēle. Auras termiņa testā vajag abus native atjauninājumus. Pirmais samazina auras ilgumu līdz nullei, nākamais noņem beigušos auru. Pārbaudīts arī auras atteikums un iepriekšējās pozas atjaunošana pēc termiņa.
- Klientā vēl jāpārbauda pozas attēlojums, kautiņa klātbūtne un kvesta nodošana Gazlowe.

## Uzlikšana un tīrīšana

- `Test-QuestObjectLootNative.ps1 -ClubFoote` ar izolēto datubāzi pabeidza labotās secības pārbaudi ar izejas kodu 0. Pārbaudīti atsevišķi testa žurnāli un kanoniskā avāriju mape. Nebija jaunu brīdinājumu, avāriju vai `DBErrors.log` ierakstu. Privātā MariaDB izslēdzās ar kodu 0.
- Gala saistīšanā apstiprināti aktuālie `scripts.lib` un `game.lib`, kā arī jaunā `npc_club_foote` izvēles apstrādes funkcija. Uzliktā `worldserver.exe` SHA-256 ir `BBEABD0C139650C90713B833928C4E58ADCA74C89AA5604FEE35BAA88B8F0DBA`.
- Kanoniskais serveris sasniedza `ready`, ielādēja migrāciju `2026_11_29_00_club_foote.sql` un pēc `server shutdown 0` beidzās ar kodu 0. Dzīvajā MariaDB migrācija ir `RELEASED` ar SHA-1 `D76109CCD01E6450ED39F5F532A285EF57D387B5`. Apstiprināta skripta piesaiste, divas atlikušās SmartAI darbības un trīs sarunas izvēles.
- Vietējā `build-extractors/bin/Release/fixed/2026-11-29-club-foote` arhīvā ar SHA-256 pārbaudīti 106 diagnostikas faili. Izdzēsti 17 pagaidu faili, kopā 897 319 731 baits. Atcelšanas kopija ir `.codex/club-foote-20261129/worldserver.previous.exe`. Pēc tīrīšanas kanonisko izpildfailu un konfigurācijas kontrolsummas sakrita.
