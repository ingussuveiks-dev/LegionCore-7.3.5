# Draenor 90.–100. līmeņa kvestu turpinājums

No 75 iepriekš atvērtajiem kvestiem 22 serverī pārbaudīti līdz atlīdzībai. Vēl vienam atjaunots jau pārbaudītais 35554 rezultāts. Kopā ceturtajā 100 kvestu atlasē ir 48 ar apstiprinātu atlīdzību un 52 atvērti. Disarming Sha’naar Horde variants 39513 pārbaudīts papildus atlasei. [Kvestu tabula ar rezultātiem un šķēršļiem](draenor-quest-batches-next-rotation4-2026-12-13.md)

| Labojums | Kommits |
| --- | --- |
| [Shredder Manual abu frakciju pieejamība](shredder-manual-factions-2026-12-13.md) | `6f2549b60` |
| [Mysterious Pod abu frakciju laupījums](gorgrond-pod-factions-2026-12-13.md) | `cfa426246` |
| [A Wrong of Earth and Fire pieejamība abām frakcijām](nagrand-molten-core-admission-2026-12-13.md) | `eb2ea9b09` |
| [The Land Provides sākotnējais savākšanas mērķis](icevine-frozen-plant-matter-2026-12-13.md) | `f3a81180a` |
| [Disarming Sha’naar atdzišana katram kristālam](tanaan-crystal-cooldowns-2026-12-13.md) | `9d03bae40` |

Servera pārbaudēs izmantotas sākotnējās izvietojumu rindas, kvestu pieņemšanas un atlīdzības apstrāde, oriģinālo slēdzeņu burvestības un laupījuma glabāšana. Garnizona un āra pieņemšanas un nodošanas kontrolpunkti 35459, 35557, 36495, 36601 un 36606 pārbaudīti atsevišķās kartēs ar sagatavotu kvesta stāvokli. Pārvietošanos, animācijas un faktiskos klienta paziņojumus vēl jāpārbauda spēlē.

Darba `worldserver` un `bnetserver` pēc katras migrāciju grupas sasniedza gatavību un aizvērās ar kodu 0. Pēc pēdējās darba pārbaudes aktīvajā Crashes mapē ir 0 failu, un jaunu DBErrors.log ierakstu nav. Esošais jauktais 15 054 baitu žurnāls saglabāts. Atsevišķā MariaDB zonde aizvērās ar kodu 0. Darba MySQL palika ieslēgts.

Diagnostikas arhīvā `build-extractors/bin/Release/fixed/2026-12-13-draenor-open75` ir 557 faili ar pārbaudītām SHA-256 summām. Tīrīšanas manifests uzskaita sešus izdzēstos zondes būves failus un 205 502 591 atbrīvoto baitu. Saglabāti atkārtojamie zondes avoti, diagnostika un darba serveru faili. Jauna darba EXE būve šīm datu izmaiņām nebija vajadzīga.
