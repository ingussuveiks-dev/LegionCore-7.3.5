# Legion profesiju pasūtījumu priekšmeti

Pieci jau aktīvi profesiju pasūtījumi izmantoja agrāku priekšmeta ID vai daudzumu. 26972 `QuestObjective`, `ItemSparse` un attiecīgās izgatavošanas burvestības sakrīt ar TDB 735.00 ierakstiem. Esošās 24 stundu rotācijas, profesiju un piekļuves prasības, saņēmēji un atlīdzības saglabātas.

| Kvests | Nodošana | Saņēmējs |
| --- | --- | --- |
| 41645 *Silkweave Epaulets* | 1 × 126992 | Veridis Fallon |
| 41651 *Azsunite Pendant* | 1 × 130228 | Veridis Fallon |
| 41654 *Queen’s Opal Loop* | 1 × 136711 | Valdemar Stormseeker |
| 41657 *Draughts of Raw Magic* | 2 × 127837 | Veridis Fallon |
| 41675 *Blink-Trigger Headgun* | 1 × 132500 | Veridis Fallon |

Sākotnējā izolētā pārbaudē ielādējās visi pieci novecojušie mērķi. Divreiz piemērojot migrāciju, servera pārbaudē abi frakciju spēlētāji varēja nodot pareizo priekšmetu pie esošā saņēmēja. Nepareizie priekšmeti palika somā. Viena dzira vēl nedeva ieskaiti, bet no piecām jau līdzi paņemtām dzirām patērēja tieši divas. Pārbaudīti parastie uzdevuma atslēgšanas sliekšņi, atlīdzības pieprasījuma pakete un tās vienreizējā ieskaite. Sekmīgi atkārtotas arī agrākās 14 un 29 pasūtījumu pārbaudes un abas Azsuna Enchanting rotācijas. Mērķu pārbaudes režīms ir `Test-QuestObjectLootNative.ps1 -LegionWorkOrderObjectives`. Izejmateriālu iegūšana un izgatavošanas burvestības klientā paliek atsevišķa pārbaude.

Darba migrācijas `RELEASED` ieraksta SHA-1 ir `CA43E1DB6141648F7CB87FABC834DCCAC40CE7D6`. Salīdzinājumā pirms un pēc migrācijas visi pieci mērķi mainījās atbilstoši 26972 datiem, bet šiem kvestiem saglabājās iepriekšējās rotāciju un saņēmēju rindas. Gala pārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju. Izolētie sākotnējie dati saglabāti un 88 sintētiskie atlīdzības ieraksti noņemti. Arhīvā `build-extractors/bin/Release/fixed/2026-12-08-legion-work-order-objectives/` ir 106 pārbaudītas diagnostikas kopijas ar manifesta SHA-256 `7DF2919DDA710B01B6D584EA8469A3B12F9F8ED95B755004ED7890FBB3743FDC`. Pārģenerējamo testu failu dzēšana atbrīvoja 151 013 560 baitus. Darba serveri palika izslēgti.
