# Un’Goro un Badlands kvestu krājumi

Marshal’s Refuse (`24701`) izmanto faktiskās Discarded Supplies lādes `202158`, `202159` un `202160`. Tām saglabāti modeļi, izvietojums, slēdzenes un kopējā laupījuma tabula `27848`. `Data8` piesaista šos trīs šablonus `24701` tikai kartes `1` zonā `490`. Parastā objekta, slēdzenes burvestības un laupīšanas pārbaude izmanto vienu kvestu pieejamības nosacījumu. Priekšmets `50443` ir atzīmēts kā kvesta laupījums.

Abām Survival of the Fattest versijām (`27825`, `27879`) reģistrēti faktiskie savācamie priekšmeti `62544` un `62547`. Parastā kvesta uzskaite iztīra atlikumu, atsakoties no kvesta vai to nododot. `24701` ir tāda pati uzskaite priekšmetam `50443`. Is This Stuff Still Good? (`24865`) jau darbojās. Oriģinālā Crate of Foodstuffs piedāvā piegādi un, to pieņemot, ieliek somā vienu priekšmetu `11113`.

## Servera pārbaudes

`Test-QuestObjectLootNative.ps1 -UnGoroBadlandsCollections -UnGoroBadlandsCollectionsBaseline` ar sākotnējiem datiem atkārtoja divus defektus. Neaktīvs tēls varēja paņemt Discarded Supplies, un abas frakcijas pēc atteikšanās paturēja Dustbelcher Meat. Labotajā testā pārbaudīti `24701`, `24865`, `27825` un `27879`. Tests izmantoja īstos objektu izvietojumus, slēdzeņu burvestības, laupīšanas paketes un kvestu devēju paketes. Abām Badlands frakcijām pārbaudīta gaļas un zīda noņemšana, atkārtota savākšana un atlīdzība.

Pārbaudītā `GameObject.obj` saite un izliktais `worldserver.exe` atbilst SHA-256 `FB8EAB03B3363FDC5876857D1F1F413A67C7E40278DDF55977139C89AE7B1025`. Migrācija `2026_12_01_23_ungoro_badlands_quest_supplies.sql` darba MariaDB ir `RELEASED`. Kanoniskās instances PID `18792` sasniedza gatavību un aizvērās ar kodu `0`. Pārbaudēs neradās jaunas avāriju atskaites, `DBErrors.log` ieraksti, servera brīdinājumi vai asserts. Esošais jauktais `DBErrors.log` saglabāts.

Diagnostika un abu SQL stāvokļu eksporta kopijas ir `build-extractors/bin/Release/fixed/2026-12-01-ungoro-badlands-collections`. Pārbaudīts 78 failu arhīvs ar manifesta SHA-256 `EB43BCF6942E3820CB9D07385E2F665B88F59CD3C3E4476C985EB8C6782E44D4`. Dzēsti astoņi pagaidu būvējuma faili (1 131 491 210 baiti) un vecākais atjaunošanas pāris (274 745 050 baiti). Saglabāti divi jaunākie atjaunošanas pāri.

Spēles klientā joprojām atsevišķi pārbaudāms lāžu vizuālais marķējums, atvēršanas animācija un atlīdzības saskarne.
