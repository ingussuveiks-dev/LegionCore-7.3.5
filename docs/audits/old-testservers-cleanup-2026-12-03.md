# Veco testu būvējumu tīrīšana

No 60.–70. līmeņa pārbaužu darba mapes izņemts 31 novecojis `worldserver.exe` vai `worldserver.map` fails 18 atkopšanas katalogos. Izņemšanas saraksts ir iepriekšējās pārbaudēs sagatavotais `obsolete-rollback-candidates.json`. Pirms dzēšanas pārbaudīti visu kandidātu absolūtie ceļi, izmēri un SHA-256, kā arī 2 211 diagnostikas faili 18 `fixed` arhīvos. Dzēšana veikta tikai katram pārbaudītajam failam, kamēr abi spēles serveri bija apturēti.

Izņemti 3 740 070 152 baiti. Pēc tīrīšanas sakrita abu kanonisko izpildfailu, saišu karšu, konfigurāciju, sertifikātu un nepieciešamo DLL kontrolsummas. Saglabāts jauktais `DBErrors.log`, testu avoti, datubāzu kopijas un diagnostikas arhīvi. Kanoniskajā `Crashes` mapē bija un palika nulle failu. Saglabātas nesenās Halls of Reflection, MySQL updater un Netherwing Cannon atkopšanas kopijas, kuras izņemšanas sarakstā nebija.

Dzēšanas manifests ir zem ignorētā `build-extractors/bin/Release/fixed/2026-12-03-retired-quest-builds/`. `removed.ndjson` SHA-256 ir `78B4432BCBA683F5CA6495ED4A7976333EDAC59929271683F9EDEAFB83DEFC77`.

## Identiskās 18. novembra būves

No četrām 18. novembra testu izlaides mapēm izņemti astoņi dublēti `worldserver.exe` un `worldserver.map` faili ar 655 137 763 baitiem. Dargal atlīdzības, personīgās sadursmes, Lyandra fāzes un Dargal progresa pāriem saglabāta identiska kopija atkopšanas katalogos. Katrs noņemamais un saglabātais fails pirms dzēšanas salīdzināts pēc SHA-256. Testu avoti, atšķirīgie `bnetserver` faili un vēl atvērtās klienta pieslēgšanās izmeklēšanas būves saglabātas.

Arhīvā `fixed/2026-12-05-identical-native-builds/` saglabāts 21 saistīšanas un diagnostikas fails. Arhīva manifesta SHA-256 ir `2C5B36D1B3D341B2C42D56706018A836539FBF667FEEF14E871DA32C7B75F2DB`. Dzēšanas manifesta SHA-256 ir `59096C3E3ED2987C8DF7DDEB5DD000E91D7E4EC045CFFCAAE48F076B380A101D`. Pēc tīrīšanas darba izpildfailu, saišu kartes un konfigurācijas kontrolsummas sakrita un avāriju mape bija tukša.

## Broken Shore būvju dublikāti

No 23. novembra Raven landing un PvE pagaidu būvēm izņemti četri `worldserver.exe` un `worldserver.map` faili ar 331 110 114 baitiem. Katram failam saglabāta pēc SHA-256 identiska kopija nākamā izvietojuma atkopšanas katalogā. Kanoniskās būves, linkera kartes, konfigurācijas un avāriju inventārs pārbaudīts pēc dzēšanas.

Arhīvā `fixed/2026-12-05-identical-broken-shore-builds/` saglabāti 15 izvietošanas un saistīšanas diagnostikas faili. Arhīva manifesta SHA-256 ir `CF906FA3CE63A11D340F04812F7D503BAF5939915080F5AA717497137AF2392F`. Dzēšanas manifesta SHA-256 ir `5DA0AD25A6D50552E68FBB3F21752CA6A99A804FC2C602F8C0BF02DF58764031`.
