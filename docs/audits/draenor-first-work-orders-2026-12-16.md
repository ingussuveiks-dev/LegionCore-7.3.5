# Pirmie garnizona amatniecības pasūtījumi

Horde *Your First Jewelcrafting Work Order* 37573 izvēlējās parasto 131 pasūtījumu. Tas ilgst četras stundas un izsniedz 115524. Pamācībai 26972 `CharShipment` paredz tūlītējo 132, kas izsniedz prasīto 116843. Dzimtā burvestība 173059 izveido 132 un piešķir 86115 sākšanas ieskaiti. Alliance saglabā savu tūlītējo 118 un burvestību 172837. Pēc atlīdzības abu frakciju darbnīcas atkal izmanto parastos 105 un 131. Esošā pasūtījuma ieraksti datubāzē netika mainīti.

Ja somā pietrūka vietas, gatavas pamācības piegādes kaste izdzēsa pasūtījumu, arī ja priekšmets nebija ievietots somā. Pabeigtā pamācības piegāde tagad saglabājas, līdz priekšmetu var ievietot somā. Savākšana turpina izmantot vienu transakciju priekšmeta saglabāšanai un apmaksātā pasūtījuma izņemšanai, un saglabā kalves aizsardzību.

## 26972 pasūtījumu un mērķu pārbaude

Salīdzināti `Garrison.cpp` pamācības pasūtījumi ar 16 dzimtajām `CharShipment` rindām un darba kvesta priekšmetu prasībām. Katrā rindā atbilstošais tūlītējais pasūtījums piegādā vienu priekšmetu no attiecīgās ēkas kastes.

| Amats | Alliance kvests un pasūtījums | Horde kvests un pasūtījums | Priekšmets |
| --- | --- | --- | --- |
| Alchemy | 36641 / 114 | 37568 / 122 | 116842 |
| Blacksmithing | 35168 / 113 | 37569 / 124 | 112971 |
| Enchanting | 36645 / 115 | 37570 / 126 | 116844 |
| Engineering | 36646 / 116 | 37571 / 128 | 116845 |
| Inscription | 36647 / 117 | 37572 / 130 | 116846 |
| Jewelcrafting | 36644 / 118 | 37573 / 132 | 116843 |
| Leatherworking | 36642 / 119 | 37574 / 134 | 116840 |
| Tailoring | 36643 / 120 | 37575 / 136 | 116841 |

## Izspēles pārbaudes serverī

`NativeJewelcraftingWorkOrder.cpp` pretpārbaudē Horde pēc parastā pasūtījuma pieprasījuma saņēma četrstundu 131 bez 86115, un Alliance ar pilnu somu pazaudēja gatavo pamācības pasūtījumu. Labotajā būvē abām frakcijām pārbaudīta pieņemšana pie sākotnējiem aktieriem, tūlītējā pasūtījuma pakete, pilnas somas atkārtota atvēršana, tieši viena piegāde pēc vietas atbrīvošanas, piecu Taladite Crystal atlīdzība un parasta četru stundu pasūtījuma izveide pēc nodošanas. Testā piegādāti izgatavošanas reaģenti. Klienta logi un pašu reaģentu ieguve paliek pārbaudāma spēlē.

Ar to pašu `Garrison.obj` atkārtota abu frakciju kalves pamācība, ieskaitot saglabāta pasūtījuma pārlādi, pilnu somu, atkārtotu savākšanu, atlīdzību un turpmāko parasto pasūtījumu. Pārbaudītas arī kopīgās raktuvju, dārza, kara dzirnavu un resursu kastes. Pārējo sešu amatu priekšmetu avoti ir izsekoti katalogā, un to izpilde līdz atlīdzībai vēl jāpārbauda.

## Izvietošana un diagnostika

Izvietotā `worldserver.exe` SHA-256 ir `5C0324BA321E0FFEAA509BAFCD65109B6D284AF8D930E32E8C25A60E8B52041E`. Gala sasaistē pārbaudīts jaunais `Garrison.obj`, Ashran instances režīms un Cymre sarunas reģistrācija. Gan darba serveris, gan izolētā MariaDB korekti beidza darbu ar kodu 0. Gala pārbaudēs nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai `DBErrors.log` rindu. Agrīnā testa trūkstošos misiju un lapu ierakstus novērsa ar korektu izolētā kataloga tvērumu un ielādes secību. Atkārtotajai kalves zondei pievienotas tās pašas sasniegumu bibliotēkas ievades, kas izmantotas darba būvē.

`build-extractors/bin/Release/fixed/2026-12-16-first-work-orders/` ir 164 pārbaudīti pierādījumu faili. Arhīva manifesta SHA-256 ir `E031766F5181A943F181B8E4D0A3B3108843C82D33EDB52CE4B268BF0C4E0B50`. Noņemti 28 atjaunojami būves faili, kopā 828 335 232 baiti. Dzēšanas manifesta SHA-256 ir `1707DADE1AC627D323F4379FDE5536F8A5F9EDC1223CFB96CE342B6183F9ECD6`. Saglabāta iepriekšējās Ashran būves atjaunošanas kopija.
