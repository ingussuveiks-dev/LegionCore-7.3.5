# Chip un Candy kvestu atzari

| Goblina tēls | Pie KTC Oil Platform | Pie Slave Pits |
| --- | --- | --- |
| Vīriešu | Nogalināt Chip Endale, `25203` | Iegūt Candy Cane sirdi, `25243` |
| Sieviešu | Iegūt Chip Endale sirdi, `25202` | Nogalināt Candy Cane, `25244` |

Pirmslabojuma pārbaude pieņēma neatbilstošus atzarus un apstiprināja, ka Sassy piedāvāja Final Confrontation tikai pēc visu trīs Slave Pits priekšnoteikumu atlīdzībām, tostarp abu savstarpēji izslēdzošo Candy kvestu atlīdzībām. Jaunajiem piedāvājumiem tagad ir attiecīgā tēla nosacījums, un katrā vietā var sākt vienu atzaru. Final Confrontation `25251` prasa Escape Velocity `25214` atlīdzību un vienu jau atlīdzinātu Candy atzaru. Agrāk pieņemtu kvestu drīkst nodot arī pēc tēla izskata maiņas, un jau nopelnītā atzara atlīdzība der tālākajai pārejai. [Vēsturiskais Lost Isles maršruts](https://www.wow-pro.com/source-code-kezan-the-lost-isles/) [Final Confrontation priekšnoteikumi](https://db.pandawow.me/?quest=25251)

Serverī pārbaudītas abas izvēles pie oriģinālajiem Ace, Izzy un Sassy, īsti Chip Endale un Candy Cane nāves un laupījuma notikumi, arī mājdzīvnieka pēdējais sitiens, kā arī abu vajadzīgo atlīdzību iegūšana abās secībās. Sassy piedāvāja `25251` pēc abām atlīdzībām, un sākotnējie divi konfrontācijas mērķi sākās tukši. Agrāk testētā Candy sirds savākšana, atmešana un atkārtota pieņemšana pārbaudīta vīriešu tēla atzarā. Klientā vēl jāpārbauda piedāvājumu attēlojums, iekāpšana formas tērpā un pati konfrontācija. [Servera regresija](../../tools/tests/NativeLostIslesCandyBranches.cpp)

Migrācija `2026_12_20_48_lost_isles_story_branches.sql` darba datos reģistrēta kā `RELEASED` ar SHA-1 `1F770B09FB2497B7F565EF540E53A5D4D88F3296`. Pārbaudīti visi astoņi piedāvājuma nosacījumi un atzaru grupas. Izpildīti 52 kataloga testi. Pirmajā konfrontācijas atzaru pārbaudē pēc Chip nāves nebija vēl apstrādāta spēlētāja atliktā ieskaite. Pēc parastās notikumu rindas apstrādes atkārtotā pārbaude apstiprināja ieskaiti. Izolētais datubāzes process izslēdzās ar kodu `0`.

Arhīvā `fixed/2026-12-20-lost-isles-candy-branches` saglabāta 241 diagnostikas datne ar manifesta SHA-256 `5580D282619A83B48A8B6F6BE8C66F065F9EDA6E59456D927C9F9C084F912650`. Noņemtas 12 pagaidu būvju un vecākās atrites datnes ar 556 943 275 baitiem. Dzēšanas manifesta SHA-256 ir `D5157F14E2943F2BF4070F9695BE98390AA68343881775E16DD0D6A3CDCAF3EC`. Saglabāti abi jaunākie darba servera atrites pāri un gala sasaistes objektu faili.
