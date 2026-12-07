# Sealing Fate Ashranā

Fate-Twister Seress 87391 Stormshield un Fate-Twister Tiklal 88570 Warspear piedāvā un pieņem deviņus 100. līmeņa iknedēļas pirkuma kvestus. Katrs dod vienu *Seal of Inevitable Fate* (1129).

| Samaksa | Kvesti secībā | Cenas secībā |
| --- | --- | --- |
| Zelts | 36054 → 37454 → 37455 | 500, 1 000, 2 000 |
| Apexis Crystals (823) | 36055 → 37452 → 37453 | 500, 1 000, 2 000 |
| Garrison Resources (824) | 36056 → 37456 → 37457 | 1 000, 2 000, 4 000 |

Darba datos Alianses aktierim bija tikai zelta piedāvājumi, Hordes aktierim nebija sākšanas saišu. TDB 735.00 apstiprina abu aktieru nodošanu. Darba datos saglabāti abu frakciju izvietojumi, 1129 atlīdzība un visas cenu pakāpes, bet četrām pakāpēm bija citas summas. Cenas un abu aktieru lomas izsekotas līdz 6.2 izmaiņām un Legion laika valūtu pārskatam. 26972 katalogs apstiprina mērvienības un 1129 maksimālo atlikumu 20. Izskatītā 26972 `QuestObjective.db2` izlasē šo Draenor mērķu cenu rindu nav. [6.2 atjauninājuma piezīmes](https://blizzardwatch.com/2015/06/22/fury-of-hellfire-patch-6-2-official-patch-notes/) · [Valūtu un cenu pārskats](https://www.wowhead.com/currency%3D1129/seal-of-inevitable-fate) · [Seress](https://warcraft.wiki.gg/wiki/Fate-Twister_Seress) · [Tiklal](https://warcraft.wiki.gg/wiki/Fate-Twister_Tiklal)

Katru augstāko pakāpi atver iepriekšējās pakāpes atlīdzība tajā pašā nedēļā. Vecā pārbaude lasīja pastāvīgo atlīdzību sarakstu, kurā iknedēļas pirkuma kvīts netiek rakstīta. Tagad pirkuma kvīti saglabā līdz ar samaksu un zīmogu vienā datubāzes transakcijā. Kopējais limits ir trīs pirkumi vai ieskaitītas Armory 36058 atlīdzības nedēļā. Citu avotu 1129 ieguvumi izlieto vietu 20 zīmogu atlikumā. Pie pilna atlikuma serveris noraida pirkumu pirms samaksas. 994 *Seal of Tempered Fate* joprojām iegādājams atsevišķi par 300 zelta. Vēsturiskos Honor kvestus 36057, 37458 un 37459 auditors atpazīst kā atsauktus variantus, jo Legion izņēma Honor Points 392. [Blizzard Legion pirmsizlaiduma piezīmes](https://worldofwarcraft.blizzard.com/en-gb/news/20151961/legion-pre-expansion-patch-notes)

## Pārbaudes

- Iepriekšējais izpildfails un sākotnējie dati atkārtoja trūkstošos piedāvājumus un bloķēto otro zelta pakāpi pēc pirmās atlīdzības.
- Pēc labojuma izolētā 7.3.5 servera pārbaude ar `NativeSealingFate.cpp` pārbaudīja visas deviņas pakāpes katrai frakcijai, faktiskos pieņemšanas un nodošanas pakešu apstrādātājus, 99. līmeņa tēla un pretējās frakcijas noraidīšanu, nepietiekamu samaksu, precīzu ieturējumu, atkārtotu atlīdzības pieprasījumu, kopīgo nedēļas limitu un 994 pārdevēju. Pārbaudīja 20 zīmogu atlikumu, atjaunošanu pēc zīmoga iztērēšanas un iepriekšējā nedēļā pieņemtu augstāku pakāpi pirms un pēc jaunās nedēļas pirmā pirkuma. Faktiskais nedēļas kvīšu ielādētājs pēc datubāzes transakcijām atjaunoja visas trīs katras cenu rindas kvītis. Ievadītas vēsturiskās Timewalking un Armory kvītis pārbaudīja limita uzskaiti.
- Izolētā SQL migrācija pēc atkārtotas palaišanas deva identisku nolasījumu. Sākotnējās izolētās rindas atjaunotas un pārbaudītas, testa tēlu ieraksti iztīrīti un MariaDB korekti izslēgta ar kodu 0. Visas 26 līmeņu auditora regresijas sekmīgas.
- Darba MySQL reģistrēja migrāciju 14 kā `RELEASED` ar SHA-1 `5B3EAA2969A786F37266319DD4ADDCF2105B3460`. Pārlasīti astoņpadsmit sākšanas un tikpat nodošanas ierakstu, visas deviņas cenas, izņemto valūtas nosacījumu skaits un esošie 994 pārdevēji.
- Gala saite izmantoja atjaunoto `Player.obj` no pārbaudītās `game.lib`. Pagaidu un kanoniskā izpildfaila SHA-256 ir `DEE8ED525AC9C913F9B84C7705CB9FB2444AFDA325B4F29E28CDA0F3070C9A5E`. Abos izpildfailos pārbaudīti piedāvājuma, pieņemšanas, atlīdzības un kvīts saglabāšanas izsaukumi. Kanoniskais serveris palaidās un pēc `server shutdown 0` noslēdzās ar kodu 0.

Pirmajā izolētajā pārbaudē proba atlasīja tukšu nosacījumu tabulu pēc novecojušo nosacījumu izņemšanas. Probas atkārtotajā pārbaudē zem servera dabiskā nosacījumu ielādētāja palika viens īsts, nesaistīts klases pieņemšanas nosacījums. Pirmais PE pārbaudes mēģinājums atrada Windows Python palaišanas saīsni, un atkārtotā pārbaude izmantoja lokālo Python interpretatoru. Gala pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Esošais jauktais 6 256 baitu žurnāls saglabāts.

`build-extractors/bin/Release/fixed/2026-12-07-sealing-fate/` satur 122 pārbaudītus diagnostikas failus. `sha256.json` SHA-256 ir `300DB4FB1C66D77B5F02513CE60EEE51F7FE3189720A32674DBD6031A27C1D73`. Noņemti desmit pārģenerējami testa un kompilācijas faili, atbrīvojot 1 128 385 504 baitus. Iepriekšējā izpildfaila, kartes un bibliotēkas kopijas saglabātas atjaunošanai.

Klientā vēl jāpārbauda Ashran piedāvājumu un atlīdzības logi abām frakcijām.

## Armory 36058 avotu pārbaude

Turpinājumā atrasts sākotnējais sarunas teksts un sagatavots labojums četriem garnizona laukumiem. [Armory servera pārbaude](armory-seal-2026-12-07.md)

Blizzard 7.0.3 labojums apstiprina, ka War Mill zīmoga ceļš Legion sākumā vēl pastāvēja. Legion laika pārskatā aprakstīta atsevišķa iknedēļas sarunas izvēle pie Kristen Stoneforge 77377 un Grun’lek 79815 abās trešā līmeņa ēkās. Kvesta 36058 darba ieraksts ir slēpta iknedēļas kvīts bez sākšanas vai nodošanas saites un bez atlīdzības valūtas. Abu NPC veidnēm joprojām piesaistīti `Scraps of Iron` un `Scrap Meltdown`. [Blizzard 2016. gada labojumi](https://worldofwarcraft.blizzard.com/en-gb/news/20195220/patch-hotfixes-august-12) · [Garnizona un Ashran avoti](https://www.wowhead.com/currency%3D1129/seal-of-inevitable-fate)

26972 `GarrBuilding.db2` norāda ēku 8 pirmajam, 9 otrajam un 10 trešajam līmenim. Darba datubāzē abi NPC ir izvietoti vienīgi ēkām 8 un 9, laukumos 23 un 24 kartēs 1159 un 1330. `GarrisonPlot.cpp` sagatavo NPC pēc faktiskās aktīvās ēkas ID un laukuma bez iepriekšējās pakāpes izvietojuma mantošanas. Ēkai 10 nav neviena `garrison_building_creature` ieraksta. Pārbaudītajos LegionCore 26972, TDB 735.00 un TDB 1210.26091 arhīvos neatradās atbilstošie trešā līmeņa izvietojumi, kvesta saites vai sarunas izvēle. Vietējā 26972 katalogā burvestības 170733 `Upgrades` ieraksti ir auras. Tie nesatur ne 36058 kvesta pabeigšanas, ne 1129 valūtas piešķiršanas efektu.

Bezmaksas zīmoga ceļš paliek atvērts līdz trešā līmeņa izvietojuma un sarunas vai atlīdzības sasaistes atgūšanai. Datu un kataloga pārbaudes pabeigtas bez jaunām servera kļūdām vai avārijām. Kataloga izdruka, darba datu nolasījums un arhīvu atlase glabājas lokāli `.codex/sealing-armory-2026-12-07/`. Noņemti četri kataloga kompilācijas faili, atbrīvojot 11 359 132 baitus.
