# Naval Commander

| Frakcija | Kvests | Būvdarbu vadītājs | Flotes galds | *A Supply Pickup* |
| --- | --- | --- | --- | --- |
| Alliance | `39056` | Merreck Vonder `93822` | `94399` | `637` |
| Horde | `39243` | Rolosh Wavechaser `94789` | `94398` | `639` |

Spēles servera datubāzē pārbaudīti abu frakciju piedāvājumi, nodošanas saites, NPC izvietojumi, trīs mērķi un izlaistās migrācijas `2026_12_20_17_naval_commander.sql` un `2026_12_20_18_naval_commander_reward_locale.sql`. Abām frakcijām apstiprināts angļu atlīdzības teksts un saglabāts krievu tulkojums.

Izolētajā servera testā abas frakcijas vispirms izpildīja *Ship Shape*. Tēli pasūtīja transportkuģi, nogaidīja 60 sekundes, saņēma *The Hungry Riverbeast* `529` un nodeva kvestu. *The Invasion of Tanaan* atlīdzība izmantota kā testa priekšnoteikums. Pirms tās brigadieris nepiedāvāja *Naval Commander*, un pēc tās kvesta izvēlnē parādījās tikai savas frakcijas variants. Servera kodā pārbaudītas arī savas frakcijas doku, *Ship Shape* atlīdzības un faktiski saņemtā transportkuģa prasības.

Pie augšējā brigadiera tikšanos ieskaitīja vienreiz. Pie savas frakcijas galda tēls uzsāka *A Supply Pickup* ar saņemto kuģi, samaksāja tieši 5 Oil un saņēma tikai uzsākšanas ieskaiti. Serveris atteica uzdevumu bez Oil, ar neatbilstošu kuģi vai NPC, ārpus mijiedarbības rādiusa un tēlam bez kvesta un transportkuģa. Sauszemes uzdevums un pāragra pabeigšana nedeva flotes ieskaiti. Abas misijas ilga 60 sekundes un izdevās ar servera aprēķināto 99% iespēju.

Pēc sekmīgas misijas pabeigšanas kuģis atbrīvojās, saņemot misijas atlīdzību, un atkārtots pieprasījums XP nepalielināja. Pēc kvesta atmešanas un atkārtotas pieņemšanas serveris atjaunoja visus trīs mērķus ar ieskaiti `1` katrā. Augšējā brigadiera izvēlne parādīja pabeigto kvestu, un atkārtota nodošana naudu vairs nepiešķīra. Izolētajā datubāzē pārbaudītas abas kvesta atlīdzības un abi 60 sekunžu misiju ieraksti. Pirms pārbaudes izolētajā datubāzē izņēma divus vēsturiskus testa misiju ierakstus. Pēc pārbaudes iztīrīja izmantoto testa tēlu ierakstus, tostarp divus transportkuģus, divas misijas un 11 kvestu atlīdzības.

Izmaiņas ir regresijas testā un šajā auditā. Spēles klientā vēl jāpārbauda flotes paneļa un marķieru attēlojums un atkārtota pieslēgšanās. Brigadiera pārvietošanās starp abām doku vietām paliek [iepriekšējā audita](draenor-naval-commander-2026-12-20.md) atvērts gadījums. Abi testa misiju iznākumi bija sekmīgi. Neveiksmīgas misijas atkārtošanas ceļš pārskatīts kodā.

Izolētais servera tests pabeigts ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Testā un palaišanā nebija jaunu servera brīdinājumu, kļūdu, pārbaudes nosacījumu kļūmju, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-naval-tutorial-recheck` pārbaudīta 71 datne. Saraksta `diagnostics-manifest.csv` SHA-256 ir `4B7FA7CBE4C9763D9880FFE316070253330A7450134123C8BC18F7B4E203F64D`. Izdzēsti trīs lieki testa būves faili, kopā 66 872 273 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `4CCCDAE2F490E8491D4CD07D26D1EBC52E8C01FD60DD964EC4CDB6971BBE66F5`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
