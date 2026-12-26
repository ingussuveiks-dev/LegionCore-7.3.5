# Stormwind patruļa 265144 gar kāpnēm

Stormwind City Patroller 1976/265144 stāvēja uz vietas, jo tam nebija piesaistīta ceļa. TDB 735.00 maršrutā 3138730 servera VMAP pārbaude apstiprināja šķērsli lejupceļā no `-9005.79 / 771.358 / 134.272` uz `-8979.82 / 751.514 / 126.193`. Augšupceļa taisnajā posmā no apakšējās pieturas uz `-8997.55 / 759.071 / 131.732` maršruta un grīdas augstuma atšķirība vietām pārsniedza 30 jardus.

Ar Legion 26972 kartes navigācijas datiem atrasti divi savienojumi. Lejupceļā izmantoti divi navigācijas pagrieziena punkti, augšupceļā septiņi grīdas sekošanas punkti. Atjaunotais 18 punktu aplis sākas pie darba aktiera. Tajā saglabāti visi deviņi arhīva punkti, abu pieturu virziens un sākotnējās 11 un 17 sekunžu pauzes. Migrācija piesaista tikai konkrēto aktieri viņa sākotnējā vietā. Esošs pielāgots ceļš tiek saglabāts, un darba datos jau ierakstītie kāpņu punkti 265144 paliek pieejami.

Izolētā pretpārbaude atkārtoja gan sākotnējo sadursmi, gan stāvēšanu bez aktīva ceļa. Ar labojumu zonde pārbaudīja redzamības līniju un grīdas augstumu 17 vietās katrā posmā, ieskaitot apļa noslēgumu. Apsargs noiet visus 18 punktus, nogaida abās pieturās un sāk nākamo apli. Piecas iepriekš atjaunotās patruļas arī izgāja regresijas pārbaudi. Divkārtēja migrācija MySQL ēnu tabulās apstiprināja vienu stabilu piesaisti. Pārbaudīta arī konflikta noraidīšana, pielāgota ceļa un papildiestatījumu saglabāšana, pārvietota aktiera izslēgšana un abas blakus patruļas. [Native zonde](../../tools/tests/NativeStormwindPatrollerCircuits.cpp)

Darba servera atjauninātājs reģistrēja migrāciju kā `RELEASED` ar SHA-1 `74DD49F7F41FFEF8AC35EC2ED98F1704D31E4E46`. Serveris sasniedza gatavību un aizvērās ar kodu 0. Darba nolasījums apstiprināja piesaisti, visus 18 punktus, abas pauzes un iepriekš ierakstītos 11 kāpņu punktus. Pārbaudēs neradās jaunu avāriju, brīdinājumu vai datubāzes kļūdu.

Lokālajā `build-extractors/bin/Release/fixed/2026-12-26-stormwind-265144/` arhīvā saglabātas 143 pārbaudītas diagnostikas datnes. Izdzēstas sešas testa būves datnes ar 176 391 367 baitiem. Pēc tīrīšanas sakrita visu 195 paturēto datņu kontrolsummas. Diagnostikas manifesta SHA-256 ir `8921E2E5B0D9E1046A4BE32841AAA80BB31B823D1208CE13E4849F3824216818`, dzēšanas manifesta SHA-256 ir `6D01BBAE96A27043526427650394A5FCFEDB864ED59D6AED2CD0B1D5C7BD8E80`.

Klientā vēl jāpārbauda kustības un pagriezienu attēlojums uz kāpnēm, kā arī sastapšanās ar Rogue.
