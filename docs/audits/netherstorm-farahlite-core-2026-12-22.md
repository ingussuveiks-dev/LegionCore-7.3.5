# Hitting the Motherlode (10293)

Zuben Elgenubi 20067 piedāvā un pieņem kvestu pēc 10290. Vietējā TDB 735.00 world arhīvā Cragskaar 20202 ir vienīgais *Farahlite Core* 29164 avots ar 100% iespēju. Darba datos viņam bija 76,9629%, un priekšmetu retos gadījumos varēja dot arī Farahlon Breaker 18886. Kvesta mērķis prasīja vienu kodolu, taču bez kvesta laupījuma ieraksta kodols pēc atmešanas palika somā.

Migrācija `2026_12_22_16_farahlite_core.sql` atjauno vienu garantētu kvesta laupījuma vienību pie Cragskaar un izņem precīzi identificēto papildu avotu. Kvesta laupījuma ieraksts piesaista kodolu tā izņemšanai, atmetot vai nododot kvestu. Saglabāts Cragskaar izvietojums 25448 un patrulēšanas veids. Migrācija divreiz izpildīta pagaidu MySQL tabulās un pārbaudīta blakus esošo laupījumu rindu saglabāšana.

## Serveris

Ar sākotnējiem datiem zonde atkārtoja kodola palikšanu somā pēc kvesta atmešanas. Ar labotajiem datiem pārbaudīts priekšnosacījums, īstais izvietojums, laupījuma nepieejamība bez kvesta, mājdzīvnieka pēdējais sitiens, līķa laupījums, atteikums paņemt kodolu otrreiz, atmešana, atkārtota pieņemšana, spēlētāja pēdējais sitiens un nodošana Zuben. Atkārtoti izturēta Markaru zonde.

Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Pārbaudēs neradās jaunu avāriju, brīdinājumu, kļūdu vai `DBErrors.log` ierakstu. No 23 748 kataloga kvestiem mainījās tikai 10293. Atvērtie laupījuma priekšmetu izņemšanas atradumi samazinājās no 2 862 līdz 2 861.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-22-farahlite-core/` saglabātas 104 datnes ar pārbaudītām kontrolsummām, tostarp sākotnējo laupījuma rindu kopija. Diagnostikas manifesta SHA-256 ir `9FE219A92CED1179B15E4E5D00C6AACE24C6D9C627CA4807B7A1A1AAC18D6B4B`. Kopīgā testa būve vēl vajadzīga Ethereum Wrapping pārbaudei.

## Klients

Atvērtas faktiskās patrulēšanas, cīņas, laupījuma loga, kvesta atmešanas un nodošanas pārbaudes klientā.
