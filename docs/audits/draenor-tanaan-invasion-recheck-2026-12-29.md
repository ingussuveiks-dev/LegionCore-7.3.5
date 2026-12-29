# The Invasion of Tanaan brauciena saglabāšana

Alliance `38435` piedāvā Yanas Seastrike pēc *Ship Shape* `39055`, un Horde `37889` piedāvā Solog Roark pēc `39242`. Testa tēliem bija iepriekšējās kuģubūvētavas un transportkuģa saņemšanas stāvoklis. Pirms *Ship Shape* atlīdzības jaunais kvests nebija pieejams. Pēc pieņemšanas parasta pārcelšana uz Tanaan atstāja ierašanās mērķi bez ieskaites. Atgriežoties dokos, īstā satikšanās ar Khadgar ierakstīja ieskaiti `92213`.

Izvēle `0` dialogā `18490` publicēja Alliance ainu `1012` ar pakotni `1441` vai Horde ainu `1032` ar pakotni `1444`. Ainas atcelšana atļāva jaunu mēģinājumu. Kvesta atmešana noņēma auru un veco ainu. Parasts ainas notikums un iepriekšējās ainas pabeigšanas pieprasījums braucienu neiedarbināja. Tikai jaunākās ainas pabeigšanas pieprasījums sāka pārcelšanu. Saglabājot stāvokli pirms apstiprinājuma, laukā `127` vēl nebija apstiprināta brauciena.

Apstiprināto braucienu saglabāja pirms `WorldPort` apstiprinājuma. Pēc parastās kartes pārejas uz Tanaan (`1464`, apgabals `7514`) tests izveidoja jaunu servera sesiju tajā pašā ierašanās vietā un ielasīja saglabātos kvesta datus ar parasto ielādētāju. Tas atjaunoja apstiprināto braucienu, Khadgar ieskaiti un gaidāmo ierašanās mērķi. Pie pareizās frakcijas kapteiņa parādījās viena ierašanās ieskaite `90117`, un Yrel vai Draka pieņēma nodošanu. Abiem kapteiņiem bija attiecīgā *Obstacle Course* piedāvājuma saite. Pēc atlīdzības izolētajā datubāzē vairs nebija nepabeigta brauciena ieraksta. Izņemtas sešas testa atlīdzības rindas.

Darba servera labojums nebija vajadzīgs. Tests izmantoja apstiprināto ierašanās vietu un servera kvesta ielādētāju. Pilns klienta pieslēgšanās cikls, ainas atskaņošana, skaņa, kamera un *Obstacle Course* izpilde paliek atsevišķas pārbaudes.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Servera testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-invasion-recheck` pārbaudītas 70 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `382A761935D13BEB44040F541A3FBBB1B165FBDDC051BB9FFC6D787D327A82ED`. Izdzēsti trīs lieki testa būves faili, kopā 66 306 691 baits. Saraksta `deleted-build-files.csv` SHA-256 ir `1BB3E7641BF7FD73B61F98EE6FD2EFA8883B8DCBB48B1C7F3640FE03A7E44C8E`.
