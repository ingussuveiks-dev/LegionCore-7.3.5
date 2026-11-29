# Hand-me-downs (14469)

## Cēlonis un labojums

- Dead Soldier `36756` klikšķis `69262` ar Legion `26972` efektu 3 sāk mijiedarbību. Vecais `INVOKER_CAST` ieplānoja `69261` pēc 200 ms un uzreiz palaida vienreizēju pazušanas ķēdi. Ja somā nebija vietas, priekšmeta burvestība atteica izpildi, kamēr avots jau sāka pazust.
- Jaunā apstrāde darbojas pēc faktiskā `69262` trāpījuma. Klikšķim vajag aktīvu `14469`, un serveris pārbauda konkrēto Dead Soldier novietojumu, fāzi, tuvumu, redzamību un vajadzību pēc pakas. Pirms `69261` izpildes pārbauda vietu somā, izmantojot parasto inventāra kļūdu. Native efekts 24 izveido `49599`. Avotu noņem tikai pēc pakas skaita pieauguma spēlētāja somā. Izdarīto klikšķi apstrādā tajā pašā servertikā, tāpēc vairs nav 200 ms brīva loga starp pakas izveidi un avota noņemšanu.
- Labojums izmanto tos pašus 23 Dead Soldier novietojumus un parasto atdzimšanu. Ieskaiti nosaka esošais 12 paku priekšmeta mērķis `266757`, un kvestu nodod `36749`. Paku saņem faktiskā klikšķa veicējs. Sergeant Dynamo `36987` lieto to pašu cover burvestību savā mijiedarbībā un saglabā esošo darbību.

## Pārbaude

- `Test-QuestObjectLootNative.ps1 -HandMeDowns` izmanto faktiskos Azshara novietojumus un native SpellClick paketi. Vecā izpilde reproducēja avota pazušanu bez pakas ar pilnu mugursomu. Pirmajai testa sagatavei bija jāpapildina aktiera atjauninājumi, lai novērotu iepriekšējā SmartAI piecu sekunžu pāreju no paslēpšanas uz noņemšanu.
- Labotajā izpildē pilna soma saglabāja avotu un pēc vietas atbrīvošanas tas iedeva tieši vienu paku. Pārbaudīts spēlētājs bez kvesta, atšķirīga fāze, lielāks attālums, atkārtota tā paša avota izvēle un otrs spēlētājs ar aktīvu kvestu. Pēc sagatavota stāvokļa 11/12 nākamā īstā paka atļāva kvesta atlīdzību. Pārbaudīts arī native cover trāpījums uz Sergeant Dynamo.
- Izolētā MariaDB migrācija izpildīta divreiz. Labotais tests beidzās ar kodu 0 un tukšu `stderr`, bez jauniem brīdinājumiem, avāriju failiem vai `DBErrors.log` ierakstiem. Klientā vēl jāpārbauda klikšķa attēlojums, avota pazušana un faktiskā nodošana.

## Uzlikšana

- Gala saistīšanā apstiprinātas aktuālās `scripts.lib` un `game.lib` un `spell_hand_me_downs_supplies` simbols. Kanoniskā `worldserver.exe` SHA-256 ir `E28EE30AE1A1197E2C1BAF29757208CEF066A747E8ECFE206985307D488A66D6`.
- Kanoniskais serveris sasniedza `ready` un noslēdzās ar kodu 0. Migrācija `2026_11_29_05_hand_me_downs.sql` ierakstīta kā `RELEASED` ar SHA-1 `5B8CE1419C9258A459C1F746F5EF449526BAF6BE`. Dzīvās datubāzes nolasījums apstiprināja klikšķa nosacījumu, abas `69262` piesaistes, 23 novietojumus ar 120 sekunžu atdzimšanu un sākotnējo 12 paku mērķi. Startā nebija jaunu brīdinājumu, avāriju failu vai `DBErrors.log` ierakstu. Izolētā MariaDB beidza darbu parastajā veidā ar kodu 0.
- Vietējā `build-extractors/bin/Release/fixed/2026-11-29-hand-me-downs` arhīvā ir 92 faili ar pārbaudītām SHA-256 kontrolsummām. Noņemti 15 pagaidu faili, kopā 894 558 534 baiti. Saglabāta atcelšanas kopija `.codex/hand-me-downs-20261129/worldserver.previous.exe`. Kanoniskā izpildfaila un konfigurācijas kontrolsummas pēc tīrīšanas sakrita.
