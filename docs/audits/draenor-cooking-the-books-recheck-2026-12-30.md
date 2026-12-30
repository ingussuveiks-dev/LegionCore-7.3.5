# Cooking the Books

Darba servera datubāzē pārbaudīts, ka Khadgars `92213` piedāvā un pieņem kvestu `39003` pēc *We Don’t Need No Library Card* `39000`. Piedāvājuma nosacījumi sasaista Alliance ar Lunarfall `1473` un Horde ar Frostwall `1474`. Zangarras trigeri `10126` un `10193`, Cordana `94054`, piecas privātās grāmatas `94156` un *Felblind* `186481` izmanto paredzētās skriptu piesaistes. Uzdevuma trīs secīgie mērķi `94052`, `94053` un `94054` prasa pa vienai ieskaitei. Migrācija `2026_12_20_14_cooking_the_books_tower.sql` ir `RELEASED` ar SHA-1 `407A2844710A54273D8E07E1CDD79E64EA194E72`.

Darba būvējuma binārā pārbaude apstiprināja privātās Cordana skripta reģistrāciju un *Felblind* personīgās ieskaites ceļu ar aktīvā kvesta mēģinājuma pārbaudi. Izolētais tests abām frakcijām izmantoja jau pārbaudīto iepriekšējā kvesta atlīdzības ierakstu un parastos kvesta, trigera, dialoga un kaujas izsaukumus.

Abos dokos Khadgara izvēlnē kvests parādījās tikai pēc grāmatu kvesta atlīdzības. Attāls trigera pieprasījums nedeva ierašanās ieskaiti. Atkārtoti aktivizējot īsto torņa trigeri, palika viena ierašanās ieskaite un tā pati privātā Cordana. Pēc atmešanas un atkārtotas pieņemšanas parādījās jauna Cordana. Grāmatu nodošanas ieskaiti deva izvēle dialogā.

Abās cīņās Cordana palika pasargāta, kamēr bija dzīva kaut viena grāmata. Grupas biedra sitieni nenogalināja īpašnieka privātās grāmatas. Pēc piecu grāmatu sakāves Alliance spēlētāja un Horde peta sitiens lika Cordanai sākt atkāpšanos dzīvai. Konfrontācijas mērķis palika neieskaitīts līdz Cordana īstajam *Felblind* trāpījumam. Tas piešķīra vienu ieskaiti īpašniekam, aizvēra atkārtotas ieskaites iespēju un ļāva sākt portāla auru. Grupas biedrs ar citu pieņemtu mēģinājumu nesaņēma ne apdullinājumu, ne ieskaiti.

Pabeigtais kvests parādījās Khadgara izvēlnē abos dokos. Atlīdzība tika izsniegta vienreiz, saglabāta izolētajā datubāzē un pēc pārbaudes iztīrīta kopā ar pārējām testa atlīdzībām. Pirms pārbaudes izņemtas sešas vēsturiskās testa atlīdzības. Spēles klientā vēl jāpārbauda dialogs, portāla attēlojums un faktiskā atkāpšanās kustība.

Izolētais tests, tā datubāze un esošais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-cooking-recheck` pārbaudīta 81 datne. Saraksta `diagnostics-manifest.csv` SHA-256 ir `80EB2DE023DEC6A5661662FAFD2EB857C1349841C553F7872889DE2C8E601083`. Izdzēsti trīs testa būves faili, kopā 66 224 116 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `A1C2E54E7D4CAFAD7408A6C995B84CBE3EE13D554B3FEAF1E1715EF46F009D74`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
