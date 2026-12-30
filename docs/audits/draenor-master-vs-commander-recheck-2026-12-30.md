# Master vs. Commander

| Misija | ID | Jūra |
| --- | --- | --- |
| *Stalking the Master* | `633` | Barrier Sea |
| *Giving Chase* | `634` | South Sea |
| *Ambush on the High Seas* | `750` | South Sea |
| *In Hot Pursuit* | `751` | Barrier Sea |
| *Boarding the Master’s Call* | `752` | Barrier Sea |

Darba servera datubāzē pārbaudīts, ka pēc *Command of the Seas* `39057` Khadgars `92213` piedāvā un pieņem *Master vs. Commander* `39697`. Pārbaudīti izvietojumi `25394107` Lunarfall un `25394108` Frostwall, kā arī viena *Draenic Sea Chart* `128693` prasība. Migrācija `2026_12_20_28_master_vs_commander.sql` ir `RELEASED` ar SHA-1 `9671A863B6646B40EEB1CADFA7E84B8BE3F326F5`.

Darba būvējuma binārā pārbaude apstiprināja blokāžu, secīgās ieskaites un kartes saglabāšanas inventārā izsaukumu ceļus. Izolētais tests izmantoja jau pārbaudītas 2. līmeņa kuģubūvētavas sākuma stāvokli un iepriekšējā kvesta atlīdzības ierakstu. Testa sākumā tēliem piešķīra floti un Oil. Misiju pabeigšanas robežu pārbaudīja ar parastajiem servera pieprasījumiem, pārbīdot tikai testa misiju sākuma laiku. Testā uzvaru ceļam iestatīja 100% izredzes, un pirmās misijas neveiksmes mēģinājumam iestatīja 1% izredzes uzvarēt.

Abās Khadgara izvēlnēs kvests parādījās pēc iepriekšējā kvesta atlīdzības. Katras no piecām misijām starts abām frakcijām atskaitīja 150 Oil un noteica 172 800 sekunžu ilgumu. Vienu sekundi pirms termiņa serveris atteica pabeigšanu. Zaudējums misijā `633` deva iespēju mēģināt vēlreiz un saglabāja sākotnējo progresu. Katra uzvaras atlīdzības saņemšana palielināja ieskaiti par vienu soli. Atkārtots pieprasījums papildu ieskaiti nedeva. Pēc kvesta atmešanas un atkārtotas pieņemšanas iepriekš saņemtās ieskaites atjaunojās.

Alliance atvēra Barrier Sea ar `518` un South Sea ar `520`. Horde izmantoja attiecīgi `652` un `651`. Abas uzvaras atvēra jūras uz septiņām dienām. Testā simulēts Barrier Sea termiņa beigu stāvoklis pēc trešās misijas. Ceturtā misija atkal kļuva pieejama pēc atkārtotas Barrier Sea blokādes uzvaras.

Pirmās četras misijas karti nepiešķīra. Piektajā misijā pilnas somas saglabāja uzvaras atlīdzību izņemšanai, un pēc vietas atbrīvošanas tēls saņēma tieši vienu karti. Pēc kartes izmešanas serveris atvēra tikai `752` un pēc jaunas uzvaras atkal izsniedza karti. Khadgars to patērēja kvesta nodošanā, un atlīdzība izmaksāta vienreiz. Abu tēlu izolētajā datubāzē pārbaudīts 5. solis, abu jūru termiņi, trīs pieejami kuģi un kvesta atlīdzība. Pirms pārbaudes tur iztīrītas vēsturiskās testa rindas, tostarp 18 kuģu ieraksti. Pēc testa iztīrītas jaunās rindas. Spēles klientā vēl jāpārbauda misiju saraksts, attēlojums un pilna atkārtota pieslēgšanās.

Abi izolētie testi, to datubāze un esošais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Testos un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-master-commander-recheck` pārbaudītas 97 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `73FAFE6E186A97CE8F833AB34EAD67218A92C1B04A34E2AF7E2E1EE9573C57A7`. Izdzēsti trīs testa būves faili, kopā 66 842 280 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `A6B6595F57008A7C615B71405D3F6B9C6786FBCA0EF7E00C67604F46CC93B3E1`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
