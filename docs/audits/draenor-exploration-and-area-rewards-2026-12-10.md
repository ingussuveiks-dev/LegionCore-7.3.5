# Draenor sarunas, fāzes un apgabalu atlīdzības

Izolētā servera zonde izmantoja esošos uzdevējus, izvietojumus un servera pakešu apstrādi. Iepriekšējo stāsta soļu atlīdzības iestatītas testa tēlu vēsturē. Stāsta kvestos pārbaudīta pieņemšana un faktiska nodošana. Apgabalu uzdevumiem izmantota 7.3.5 apgabalu grupa un klienta pieņemšanas nosacījumi. Atgriešanās jau pabeigtajā apgabalā atlīdzību neatkārtoja.

| Pārbaude | Serverī izpildītā secība |
| --- | --- |
| *The Razorbloom* un *Mossy Fate* | Patiesa sarunas atvēršana ar attiecīgajiem trim aktieriem un nodošana pie Thaelin vai Kaz. |
| *The Voice of Iyu* un *Heart of the Fen* | Sākotnējā pretinieka ieskaite un atlīdzība. Alliance *Heart of the Fen* izmantots fāzētais Khaano ar GUID 11752508. |
| *Just Another Stick in the Wall* | Pēc 36434 pārbaudīta tieši Penny’s Plunger 234558 lietošana un nodošana pie Durotan ar GUID 343562. |
| *No Time to Waste* | Abām frakcijām pieņemšana izsniedza Spiresalve 114820. Sākotnējā Kolrigg vai Lunzul sarunas izvēle piešķīra 84289 ieskaiti. Nodošana patērēja zāles un vienreiz piešķīra Outpost Building Assembly Notes 116394. |
| Apgabalu uzdevumi | Abām frakcijām pārbaudīta dabiskā uzdevuma sākšana, sākotnējo pretinieku ieskaites un naudas atlīdzība. Aprēķinātā atlīdzība nolasīta no testa tēla naudas starpības. |

Izmēģinājuma zondes slēgšanā pirmais *No Time to Waste* tests atstāja abas atlīdzības somā un izraisīja `Object::~Object` diagnostiku. Zonde tagad pārbauda fiksēto priekšmetu daudzumu pēc atkārtotā atlīdzības pieprasījuma un izņem izsniegtos priekšmetus pirms testa tēla iznīcināšanas. Atkārtotā pārbaude pabeigta bez šīs diagnostikas vai jaunas avārijas.

Testa rezultāti aptver konkrētos stāsta atzarus un servera ieskaites. Spēles klientā vēl jāapstiprina vizuālās ainas, fāžu pārejas un lidojumi. [100 kvestu audits](draenor-quest-batches-seventh-2026-12-10.md)
