# Nothing Remains atgriešanās savā garnizonā

Darba datubāzē Solog Roark (`91242`, izvietojums `11039627`) pie Knara bunkura piedāvā Alliance `38258` pēc `38256` atlīdzības un Horde `38573` pēc `38572` atlīdzības. Servera tests abām frakcijām pārbaudīja pieņemšanas atteikumu pirms iepriekšējā kvesta atlīdzības un pieņemšanu pēc tās. Ziņojumu savā garnizonā gaida Varian Wrynn (`92219`, karte `1159`) vai Vol’jin (`92400`, karte `1153`).

Pārbaudē vietējais `CMSG_CANCEL_CAST` pieprasījums pārtrauca jau iesāktu Garrison Hearthstone burvestību `171253`. Spēlētājs palika dokos ar ziņojumu, kas joprojām bija jānodod. Atkārtoti lietojot Hearthstone, serveris pieprasīja pārcelšanu un pēc pārcelšanas apstiprinājumiem ielaida spēlētāju savā garnizona instancē. Abos gadījumos bija pieejama arī kaimiņa instance uz tās pašas kartes.

Ierašanās pati nepiešķīra *Nothing Remains* atlīdzību. Abu frakciju vadītāji pieņēma ziņojumu un pēc nodošanas piedāvāja *All Hands on Deck* (`38259` vai `38574`). Pirms nodošanas serveris atteica nākamā kvesta pieņemšanu. Izolētajā datubāzē izņemtas četras testa atlīdzības rindas. Testa varoņu instanču piesaistes bija izņemtas.

Darba servera kodam un datiem labojums nebija vajadzīgs. Hearthstone attēlojums un ielāde vēl jāpārbauda spēles klientā. Šī pārbaude beidzās pie *All Hands on Deck* pieņemšanas.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Pārbaudē un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-nothing-remains-recheck` pārbaudītas 57 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `CAAE46528834075C2B7D1679807610B4F3C94004EE503D842248183AABB5CA58`. Izdzēsti trīs lieki testa būves faili, kopā 65 771 702 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `4DD5F0A9DB4B9F5AFA205ABE22C58AEA6F0D05066A3FF4EBDC7C7892FD7E7D9B`. Saglabātas abas jaunākās atkāpšanās versijas.
