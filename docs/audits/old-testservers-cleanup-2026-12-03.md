# Veco testu būvējumu tīrīšana

No 60.–70. līmeņa pārbaužu darba mapes izņemts 31 novecojis `worldserver.exe` vai `worldserver.map` fails 18 atkopšanas katalogos. Izņemšanas saraksts ir iepriekšējās pārbaudēs sagatavotais `obsolete-rollback-candidates.json`. Pirms dzēšanas pārbaudīti visu kandidātu absolūtie ceļi, izmēri un SHA-256, kā arī 2 211 diagnostikas faili 18 `fixed` arhīvos. Dzēšana veikta tikai katram pārbaudītajam failam, kamēr abi spēles serveri bija apturēti.

Izņemti 3 740 070 152 baiti. Pēc tīrīšanas sakrita abu kanonisko izpildfailu, saišu karšu, konfigurāciju, sertifikātu un nepieciešamo DLL kontrolsummas. Saglabāts jauktais `DBErrors.log`, testu avoti, datubāzu kopijas un diagnostikas arhīvi. Kanoniskajā `Crashes` mapē bija un palika nulle failu. Saglabātas nesenās Halls of Reflection, MySQL updater un Netherwing Cannon atkopšanas kopijas, kuras izņemšanas sarakstā nebija.

Dzēšanas manifests ir zem ignorētā `build-extractors/bin/Release/fixed/2026-12-03-retired-quest-builds/`. `removed.ndjson` SHA-256 ir `78B4432BCBA683F5CA6495ED4A7976333EDAC59929271683F9EDEAFB83DEFC77`.
