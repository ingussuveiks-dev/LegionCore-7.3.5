# Stormwind City Patroller maršruti

Pieciem Stormwind City Patroller (1976) izvietojumiem bija iestatīta ceļa punktu kustība, bet nebija ceļa piesaistes. Vietējā TDB 735.00 world arhīvā katra darba sākuma koordinātas precīzi sakrita ar attiecīgā aktiera maršruta punktu. Atjaunoti visi 66 punkti un deviņas pauzes. Katrs aplis sākas pie darba aktiera pozīcijas un turpinās arhīvā noteiktajā secībā.

| Darba GUID | Arhīva ceļš | Punkti | Pauzes sekundēs |
|---|---:|---:|---:|
| 265133 | 3138060 | 14 | 12 / 20 |
| 265183 | 3138400 | 12 | 18 / 10 |
| 265741 | 3145080 | 12 | 20 / 16 |
| 266017 | 3141220 | 12 | 11 / 20 |
| 266119 | 3143460 | 16 | 11 |

Izolētā pretpārbaudē visi pieci apsargi stāvēja uz vietas. Pēc labojuma katrs sasniedza visus punktus, nogaidīja paredzētajās pieturās un sāka nākamo apli. Servera zonde pārbaudīja grīdas augstumu 17 vietās katrā posmā un redzamības līniju starp punktiem. Sākotnējā zonde izlaida bezpauzes punktus, jo nākamais kustības posms sākas tajā pašā atjauninājumā. Gala pārbaude reģistrē ierašanos pie punkta, bet paužu mērījumā skaita tikai apstāšanās laiku. MySQL ēnu tabulās divkārtēja migrācija atstāja tos pašus piecus maršrutus. Pārbaudīta arī pielāgota ceļa un papildiestatījumu saglabāšana, konfliktējoša ceļa noraidīšana un abas iepriekšējās Old Town piesaistes. [Servera zonde](../../tools/tests/NativeStormwindPatrollerCircuits.cpp)

**265144 sākotnēji atlikts.** Arhīva maršruta 3138730 posms no `-9005.79 / 771.358 / 134.272` uz `-8979.82 / 751.514 / 126.193` šķērso VMAP šķērsli. Darba punktu ieraksts 265144 aptver tikai kāpņu daļu līdz sākumpunktam. Zondes pierādījumi glabājas lokālajā `.codex/level-audit-2026-12-18-continuation/stormwind-patroller-circuits-3-fixture/`. Turpinājumā atrasti un pārbaudīti abi kāpņu savienojumi. Klientā vēl jāpārbauda patruļu kustības attēlojums un sastapšanās ar Rogue. [265144 maršruta audits](stormwind-patroller-265144-2026-12-26.md)

Darba servera atjauninātājs reģistrēja migrāciju kā `RELEASED` ar SHA-1 `0F0968B244D0677680946D545FEFF72DC2273625`. Serveris sasniedza gatavību un aizvērās ar kodu 0. Gala zonde, servera starts un darba datubāzes nolasījums nepievienoja avāriju, brīdinājumu vai datubāzes kļūdu ierakstus.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-26-stormwind-patroller-circuits/` saglabāta 121 pārbaudīta diagnostikas datne. Diagnostikas manifesta SHA-256 ir `9F6A84C6A79450595DF69CC8350A3F7982F4D93E38CA4CDB368FEC41EB7DDBF4`. Dzēstas trīs testa būves datnes ar 88 199 082 baitiem. Dzēšanas manifesta SHA-256 ir `FA29EA0D1413761E6E7B9FDBE1C0702D2D232B5F2AB78A56A80278D419722EE1`. Pēc tīrīšanas sakrita visu 195 paturēto datņu kontrolsummas.
