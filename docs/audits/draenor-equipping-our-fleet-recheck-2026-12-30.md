# Equipping Our Fleet

| Frakcija | Kvests | Iepriekšējais kvests | Speciālists | Nākamais kvests |
| --- | --- | --- | --- | --- |
| Alliance | `39666` | `39655` | Salty Jorren `93812` | `39665` |
| Horde | `39675` | `39674` | Kronk Rustspark `94801` | `39676` |

Darba servera datubāzē pārbaudīti abi kvesti, speciālistu izvietojumi, jautājuma mērķis `96582` un lādes `243938` laupījums `61975`. Lāde dod vienu kvesta priekšmetu *Blast Furnace* rasējumu `128274`. Katram tirgotājam ir 17 preču ieraksti. Pārbaudīta pāreja uz savas frakcijas *A True Naval Commander*. Migrācija `2026_12_20_22_equipping_our_fleet.sql` ir `RELEASED` ar SHA-1 `0F557C1155F13F2B7650EA89A6C4FF6B67310920`.

Izolētais tests abām frakcijām izmantoja jau pārbaudītas kuģubūvētavas sākuma stāvokli un iepriekšējā kvesta atlīdzības ierakstu. Kvesta izvēlnē piedāvājums parādījās pie augšējā būvdarbu vadītāja pēc aizvietotājkuģa kvesta atlīdzības. Vecajā doku vietā piedāvājuma nebija. Speciālista izvēlnē bija pieejams gan sākotnējais jautājums, gan tirgotāja iespēja. Tikšanos ieskaitīja vienreiz pēc jautājuma izvēles sarunas attālumā.

Diviem spēlētājiem katrā frakcijā bija atsevišķas lādes. Otra spēlētāja mēģinājums atvērt svešo lādi rasējumu nedeva. Kvesta atmešana atsauca veco lādi. Ar pilnām somām rasējums palika lādē, un pēc vietas atbrīvošanas tēls to paņēma no tās pašas lādes pēc atgriešanās dokos. Rasējuma izmešana atjaunoja priekšmeta mērķi un izveidoja svaigu lādi. Alliance gadījumā to pārbaudīja ar kartes maiņu, Horde gadījumā ar periodisko garnizona atjauninājumu.

Pabeigtais kvests parādījās savas frakcijas speciālista izvēlnē. Nodošana patērēja rasējumu vienreiz un saglabāja otra spēlētāja aktīvo lādi. Atkārtots atlīdzības pieprasījums papildu naudu nepiešķīra. Izolētajā datubāzē apstiprinātas abu kvestu atlīdzības, un pēc pārbaudes tās iztīrītas kopā ar pārējām izmantotajām sintētisko kvestu atlīdzībām. Pirms pārbaudes no izolētās datubāzes izņemtas sešas vēsturiskās testa atlīdzības.

Darba būvējuma binārā pārbaude apstiprināja speciālista dialoga, privātās lādes sadursmes un atkārtotas ieiešanas izsaukumu ceļus. Spēles klientā vēl jāpārbauda kvesta marķieri, dialoga un lādes attēlojums, kā arī sadursme kustībā.

Izolētais tests, tā datubāze un esošais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Testā un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-fleet-equipment-recheck` pārbaudīta 81 datne. Saraksta `diagnostics-manifest.csv` SHA-256 ir `9D70ECE1E2B8DA5BC402FE86BECD4B566E4767442A21FF2FC3EBF0B27936F2A1`. Izdzēsti trīs testa būves faili, kopā 66 967 768 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `41BBCE15ACE2DCDF633FBA8BDA517D6BBA25EF27365C78B6C203208B236374EE`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
