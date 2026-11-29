# A Curious Bloom (24542) un Trouble From the Ground Up (25028)

Southern Barrens ir 112 divu `Budding Flower` modeļu novietojumi. Abi oriģinālie objekti `201737` un `201738` ir 50. tipa vākšanas avoti ar slēdzeni `259`. Abi lasa laupījumu no `27751`, kura vecajos datos nebija. `49815` pumpura rindas bija zem pašu objektu ID. Kļūda bloķēja paredzēto savākšanu abām frakcijām. [20.–30. līmeņa audits](level-20-30-quests-2026-11-29.md)

Vākšanai atjaunots viens pumpurs uz ziedu. Sākotnējā slēdzene, abi modeļi un esošās vietas saglabātas. Zieds atveras tikai tad, ja spēlētājam ir atbilstošs aktīvs kvests un vēl trūkst pumpuru. Pēc atmešanas esošā kvesta priekšmetu tīrīšana izņem līdz desmit savāktajiem pumpuriem. Parastā nodošana Naralex patērē prasītos desmit.

Sākotnējā native pārbaudē abas veidnes norādīja uz tukšo `27751`. Labotajā variantā īstā `Opening Kneeling` burvestība, laupīšanas pakete un abu variantu atlīdzība apstiprināja pareizo skaitu, abu modeļu lietošanu, frakcijas un priekšnoteikumu, atteikumu spēlētājam bez kvesta un pie pabeigta mērķa, pilnas somas atkārtojumu un atmešanas tīrīšanu. Klientā vēl jāapskata objektu mirdzums un parastā atjaunošanās. [Native pārbaude](../../tools/tests/BuddingFlowersNative.cpp)

Darba migrācija `C404DF974C93FE29767978F580B0A05A036CE29F` ir `RELEASED`. Faktisko gala saišu ievades faili un uzliktā EXE SHA-256 `484D209E9F6BEDD568DC0143A184BA4256668D214DF6DC2AC7025B7BE2E379B8` pārbaudīti. Kanoniskais worldserver sasniedza gatavību un korekti noslēdzās bez jaunām avārijām, brīdinājumiem vai `DBErrors` ierakstiem. Pirmajai zondei pietrūka `PageText` ielādes. Pēc tās pievienošanas sākotnējā un labotā varianta gala pārbaudēs diagnostika ir tīra.
