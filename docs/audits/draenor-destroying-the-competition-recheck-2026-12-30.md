# Destroying the Competition

| Frakcija | Kvests | Būvdarbu vadītājs | Kuģa pasūtījums | *A Little Combat* |
| --- | --- | --- | --- | --- |
| Alliance | `39404` | Merreck Vonder `93822` | `227` | `636` |
| Horde | `39401` | Rolosh Wavechaser `94789` | `228` | `638` |

Darba servera datubāzē pārbaudītas abu frakciju piedāvājuma un nodošanas saites, *Naval Commander* priekšnoteikums, trīs mērķi, rasējuma priekšmets `126900` ar burvestību `185609` un 50 *Garrison Resources* atlīdzība. Migrācija `2026_12_20_19_destroying_the_competition.sql` ir `RELEASED` ar SHA-1 `538282B69E1BADC5FCEF015544F6267FA6826C18`.

Darba būvējuma binārā pārbaude apstiprināja rasējuma reģistrāciju, abu būves valūtu pārbaudi un atskaitīšanu, kuģa būves atjaunošanu un iznīcinātājkuģa zaudējumu misijas beigās. Pārbaudes skriptā atjaunota faktiskā izsaukumu ķēde no `CreateShipment` caur `SaveDestroyerTutorialProgress` līdz inventāra un kuģubūvētavas progresa saglabāšanai. Iepriekšējais skripts gaidīja tiešu izsaukumu. Gan sākotnējā pārbaudes kļūme, gan sekmīgā atkārtotā pārbaude ir diagnostikas arhīvā.

Izolētais tests izmantoja jau pārbaudīto kuģubūvētavas stāvokli un transportkuģi. Tas katrai frakcijai pārbaudīja atteikumu pirms *Naval Commander* atlīdzības un savas frakcijas piedāvājumu pēc tās. Tēli rasējumu apguva ar parasto priekšmeta lietošanas pieprasījumu. Pasūtījums prasīja 75 Oil un 25 *Garrison Resources*, un īpašnieks kuģi `473` varēja savākt pēc 60 sekundēm. Sākuma valūtas nodrošināja testa vide. Maksa pārbaudīta tēla bilancē un tās saglabāšanas ceļš pārbaudīts darba būvē.

Abas *A Little Combat* misijas maksāja 10 Oil. Serveris atteica startu tikai ar transportkuģi vai ar dublētu iznīcinātājkuģi, kā arī pabeigšanu pirms pilnām 60 sekundēm. Paredzētajā sakāvē iznīcinātājkuģi izņēma no flotes un transportkuģi atbrīvoja. Pēc atmešanas un atkārtotas pieņemšanas rasējuma, būves un kaujas mērķu ieskaite atjaunojās vienreiz katram. Kvesta nodošana pie savas frakcijas brigadiera piešķīra 50 *Garrison Resources* vienreiz. Izolētajā datubāzē palika abi kaujas ieraksti, abi transportkuģi un abas kvesta atlīdzības.

Pirms testa no izolētās datubāzes izņēma vēsturiskos sintētisko tēlu ierakstus, tostarp 17 kuģus, divas misijas un vienu neizņemtu būves pasūtījumu. Pēc testa iztīrīja jaunās rindas. Izolētais servera tests un MariaDB pabeidza darbu ar izejas kodu `0`. Klientā vēl jāpārbauda būves un flotes paneļi, sakāves attēlojums un atkārtota pieslēgšanās.

Esošais spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Izolētajā testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-destroyer-recheck` pārbaudītas 83 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `448E010EEAFD287B639DC8D367A45A1CA550EAEBC90A0616A4C4A7476D36CC63`. Izdzēsti trīs testa būves faili, kopā 66 840 128 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `1C3C6D8B258AD7725DC5EC3E9218FCE9568960AC73E8BAF34868318BBF754D21`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
