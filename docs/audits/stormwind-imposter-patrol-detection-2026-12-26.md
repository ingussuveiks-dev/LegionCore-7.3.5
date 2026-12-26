# The Imposter patruļu noteikšanas aura

Legion 26972 burvestība 221508 ir pastāvīga pašmērķa `DUMMY` aura. Tās `SpellXSpellVisual` 107329 izvēlas vizuālo ierakstu 60666. Darba datos patruļām trūka auras piesaistes. Vietējie burvestību un modeļa dati nosaka apļa attēlojumu. Patruļas joprojām izmanto servera parasto attieksmes, attāluma, redzamības un vajāšanas loģiku. [Sākotnējais vizuālo datu audits](rogue-the-imposter-native-route-2026-12-21.md#patruļas-noteikšanas-apļa-klienta-dati)

Migrācija piesaista auru desmit Stormwind City Patroller ar 1976 vai 37944 veidni un jau piesaistītu maršrutu. To vidū ir SI:7 tuvumā esošais 265950. Izvietojumu kopa balstās uz darba servera patrulējošo aktieru sarakstu. Esošie ceļi un citas auras tiek saglabāti.

Serveris 221508 nosūta redzama apsarga sākotnējās un turpmākajās auras paketēs tikai Rogue, kam Stormwind pašlaik piemēro `The Imposter` pamatnosacījumu. Kvesta pieņemšana atjauno auru jau redzamiem apsargiem. Zonas pamešana, atmešana vai īstā Detheroc uzvaras ieskaite noņem auru konkrētā spēlētāja skatā. Atgriežoties ar aktīvu kvestu, aplis atkal ir pieejams.

Izolētajā serverī sākotnējie dati atstāja 265950 ar maršrutu, bet bez 221508. Ar labojumu zonde uztvēra īstās `SMSG_AURA_UPDATE` paketes. Gan Alliance, gan Horde dalībnieks saņēma 221508 ar vizuālo identifikatoru 107329. Blakus esošs spēlētājs auru nesaņēma. Zonde pārbaudīja sākotnējās paketes, jau redzama aktiera atjauninājumu, atkārtotu auras ielādi, zonas maiņu, atmešanu, atkārtotu pieņemšanu un uzvaras ieskaiti. Tika pārbaudīta arī vajāšanas sākšana un parastā uzbrukuma attāluma saglabāšana. [Servera zonde](../../tools/tests/NativeImposterPatrol.cpp)

Pirmajai privātajai zondei paketes uztveršanai trūka darba servera standarta bibliotēkas inicializācijas, un tā otrreiz reģistrēja pakešu apstrādātājus. Gala versija izmanto parasto inicializāciju un esošo apstrādātāju reģistrāciju. Auras atkārtotās ielādes pārbaudē izsaukta tās dzimtā paketes nosūtīšanas funkcija pēc pārbaudītas addon atjaunošanas. Gala zondēs un SQL ēnu pārbaudēs nebija jaunu avāriju, brīdinājumu vai datubāzes kļūdu. MySQL apstiprināja visas desmit piesaistes, idempotenci, oriģinālos ceļus un esošo auru saglabāšanu.

Izvietotā `worldserver.exe` SHA-256 ir `2B3FF10FDC0584F3D6F68EE78C120A6FD499BC738EA4D8FA4532324B7901C6BE`. Gala saites kartē pārbaudīti atjauninātie `Player.obj`, `SpellAuras.obj` un `ReputationMgr.obj` apstrādātāji. Darba atjauninātājs reģistrēja migrāciju ar SHA-1 `2361CF054314A0C0D03E315A944BCE44E28A86F7`. Darba serveris startēja un korekti aizvērās ar kodu 0. Darba datubāzes nolasījums atkārtoti apstiprināja visas desmit piesaistes. Startā un nolasījumā nebija jaunu avāriju, brīdinājumu vai datubāzes kļūdu. Kompilācijā atkārtojās tie paši 13 iepriekšējās `Player.cpp` būves brīdinājumi.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-26-imposter-detection-aura/` saglabātas 127 pārbaudītas diagnostikas datnes. Izdzēstas piecas testa un izvietošanas starpbūves datnes ar 272 053 888 baitiem. Pēc tīrīšanas sakrita visu 208 paturēto datņu kontrolsummas. Diagnostikas manifesta SHA-256 ir `CACCFC19E3F224B419CEA48B62DA87D3582AD75B3E45C33EB03E3EE124699B4D`, dzēšanas manifesta SHA-256 ir `8DCC5450B6E727D412B92D1B1F5EEC9F8C2D1265FF1611830C23BFE63FFF515C`.

Klientā vēl jāpārbauda apļa attēlojums apsarga kustībā. Snaipera automātiskā izsaukšana paliek atvērta.
