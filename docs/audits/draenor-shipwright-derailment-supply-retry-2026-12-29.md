# Derailment krājumu saņemšana un atkārtošana Iron Docks

Darba datubāzē Alliance `Derailment` (`38254`) un Horde `Derailment` (`38570`) prasa vienu lādiņu komplektu (`122515`) un vienu detonatoru (`122516`). Pārbaudīti visi pieci oriģinālie Iron Docks lāžu izvietojumi ar slēdzeni `1690`. Exarch Naielle (`90180`) un Sammy (`89937`) piedāvā kvestu pēc attiecīgā `We Need a Shipwright` posma, bet pie sliedēm kvestu pieņem `90177` un `92401`. Abi saņēmēji piedāvā attiecīgo `The Train Gang` kvestu (`38255` un `38571`).

Abām frakcijām katrs no abiem priekšmetiem tika pārbaudīts ar pilnām somām. Pēc servera laupījuma paņemšanas un loga aizvēršanas apstrādes lāde joprojām bija izmantojama. Pietika atbrīvot vienu somas vietu, lai no tās saņemtu vienu vajadzīgo priekšmetu. Pēc detonatora izmešanas pabeigtais kvests atgriezās nepabeigtā stāvoklī. Alliance atguva detonatoru no sākotnējās lādes, un Horde to atguva no rezerves lādes `117213`. Pie sliedēm uzdevuma nodošana paņēma abus priekšmetus un atvēra `The Train Gang`.

Atkārtoti izturēta pārbaude ar apmeklētāju bez kvesta, iesāktu laupījuma logu kvesta atmešanas brīdī un agrāk saglabātu lādes atdzišanas ierakstu. Darba servera kodam un datiem labojums nebija vajadzīgs. Izolētajā datubāzē izņemtas 36 testa inventāra rindas, 36 testa priekšmetu rindas un četras testa atlīdzības rindas. Lāžu marķieri un pārvietošanās pa dokiem vēl jāpārbauda spēles klientā.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Pārbaudēs un palaišanā nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-derailment-supply-retry` pārbaudītas 57 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `8AB75F9C3F939FFA2F54DA91572D5833A50AA5ACEA0843AC4A1EAE6D5AA7CB37`. Izdzēsti trīs lieki testa būves faili, kopā 65 923 422 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `6036CFB449F3EF92E0E5FC00AFF253B2256E24DED06295B4892AE1DA3D8B7298`.
