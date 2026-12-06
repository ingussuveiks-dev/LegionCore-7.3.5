# Legion profesiju pasūtījumi

Četrpadsmit jau konfigurētiem pasaules uzdevumiem bija priekšmetu mērķi un īstie saņēmēji, bet trūka sākšanas apgabala. Rotācija tos varēja aktivizēt, taču serveris no priekšmeta mērķa vien nevarēja noteikt, kur uzdevums jāpievieno spēlētāja žurnālam. Datu labojums sasaista katru no šiem pasūtījumiem ar esošā saņēmēja apgabalu kartē 1220.

| Saņēmējs | Apgabals | Kvesti |
| --- | --- | --- |
| Veridis Fallon, Azsuna | 7355 | 41287, 41675 |
| Sylvia Hartshorn, Val’sharah | 7600 | 41292, 41316, 41338, 41658, 41670, 41676 |
| Valdemar Stormseeker, Stormheim | 7803 | 41297, 41317, 41344, 41642, 41666, 41678 |

Migrācija pārbauda oriģinālo priekšmeta mērķi, saņēmēja sasaisti un izvietojumu. Tā papildina tukšu apgabalu vienas diennakts rotācijām bez kalendāra notikuma. Esošie apgabali un rotācijas parametri saglabāti. DB2 prasības 41694 Azsuna un Val’sharah pusē, 45727 Stormheim pusē un norādītā profesijas prasme tiek pārbaudītas ierastajā servera ceļā.

## Servera un izvietošanas pārbaudes

- Izolētajā datubāzē migrācija piemērota divreiz. `Test-QuestObjectLootNative.ps1 -LegionProfessionWorkOrders` pārbaudīja īsto rotāciju, apgabalu un saņēmēju visiem 14 kvestiem abām frakcijām. Alliance spēlētājam pēc aktivizēšanās pilns priekšmetu skaits deva atlīdzību, daļējs skaits vēl nedeva. Horde spēlētājs materiālus sagādāja iepriekš un saņēma atlīdzību, pieprasot to pie īstā saņēmēja. Katrā gadījumā savāktos priekšmetus patērēja un atlīdzību vairs nevarēja saņemt atkārtoti. Pārbaudīta arī profesijas un piekļuves prasība, kā arī neaktivizēšanās plašākajā zonā. Kontrolmēģinājums ar sākotnēji tukšo `AreaID` visos 14 gadījumos atkārtoja trūkstošo uzdevuma sākumu. Abos gala mēģinājumos stderr bija tukšs un netika konstatētas jaunas avārijas vai servera kļūdas.
- Darba MySQL reģistrēja `2026_12_05_02_legion_profession_work_order_areas.sql` kā `RELEASED` ar SHA-1 `AB6AADEDBC7BF522B38E739CE018D776CE1A326B`. Pēc ielādes pārbaudīti visi 14 apgabali. Darba `worldserver` ar PID 17304 sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa MariaDB ar PID 15240 korekti aizvērās ar kodu 0.

Arhīvā `fixed/2026-12-05-profession-work-orders/` saglabāts 231 diagnostikas fails. Arhīva manifesta SHA-256 ir `129DA38D419367C74D06B94EC2DEB2380497ADD05A31FD06920D3209AC98479F`. Izdzēsti četri būves faili ar 150 590 152 baitiem. Dzēšanas manifesta SHA-256 ir `0D647DF5B97375220EFA4FF123F76A396B3444D89ED94056244928EFC240645A`. Saglabāta iepriekšējā `continuation/tanithria-tailoring-rollback` atkopšanas kopija. Pēc tīrīšanas darba izpildfailu un konfigurācijas kontrolsummas sakrita un avāriju mape bija tukša.

Spēles klientā vēl jāpārbauda kartes marķieri un paziņojumu attēlojums, kad uzdevumi nonāk parastajā rotācijā.

## Azsuna Enchanting pasūtījuma divas rotācijas

41669 izmanto divas atsevišķas rotācijas ar stāvokļa mainīgajiem 11312 un 13413. Abas paredz to pašu Enchant Cloak (128537) nodošanu Veridis Fallon. Tikai otrajai rindai bija Veridis apgabals 7355. Serveris publicēja uzdevumu pēc noklusējuma rotācijas apgabala abos gadījumos, tāpēc tukšā pirmā rinda liedza sākt arī otro rotāciju. Migrācija aizpilda 11312 tukšo apgabalu, saglabājot abas rindas un to mainīgos.

Abas rotācijas izspēlētas serverī abām frakcijām līdz atlīdzībai pie īstā saņēmēja. Kontrolmēģinājums ar sākotnējo tukšo lauku atkārtoja trūkstošo sākumu katrai rotācijai. Atkārtoti pārbaudīti arī visi iepriekšējie 14 pasūtījumi. Atkārtotā pārbaude precizē priekšmetu atlikuma gaidas, ja rotācijas atlīdzībā ir tāda paša veida materiāls kā nodotais.

Darba MySQL reģistrēja `2026_12_05_04_azsuna_enchanting_work_order_area.sql` kā `RELEASED` ar SHA-1 `3E93CBE5D32955E215C9D7E720E8651A88ED47C5`, un abās rindās pārbaudīts apgabals 7355. Darba `worldserver` ar PID 21860 sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa MariaDB ar PID 8344 korekti aizvērās ar kodu 0.

Arhīvā `fixed/2026-12-05-profession-enchanting/` saglabāti 163 diagnostikas faili. Arhīva manifesta SHA-256 ir `BFF47CE718C1AC608B0DFF49AFDA13BA6CD53382CFB2DE2723FB6BC40406DA84`. Izdzēsti četri būves faili ar 150 604 521 baitu. Dzēšanas manifesta SHA-256 ir `88B8A75882AB18C22BC4FB56DAB75B59372E37EC57EB1AD9E338161CF9F90AE9`. Pārbaudītas darba izpildfailu un konfigurācijas kontrolsummas. Spēles klientā vēl jāpārbauda marķieri abos rotācijas gadījumos.

## 29 trūkstošās pasūtījumu rotācijas

Šiem uzdevumiem bija saņēmēji un priekšmetu prasības, bet trūka rotācijas ierakstu. Katram uzdevumam klienta 26972 `QuestV2CliTask` un `WorldStateExpression` deva savu pasaules stāvokli. Migrācija reģistrē šos stāvokļus ar serverī izmantoto 24 stundu pasūtījumu grafiku un saņēmēja apgabalu. Ransa Greyfeather uzdevumi saglabā savu klienta apgabalu grupu 4350. Visas esošās nodošanas saites palika spēkā, ieskaitot Lanna Skyspark alternatīvo 41237 nodošanu. [Cursed Queenfish saņēmējs](https://warcraft.wiki.gg/wiki/Quest%3AWork_Order%3A_Cursed_Queenfish) [Highmountain Leystone saņēmējs](https://www.wowhead.com/ptr/quest%3D41206/work-order-leystone) [Valdemar Stormseeker uzdevumi](https://warcraft.wiki.gg/wiki/Valdemar_Stormseeker)

| Saņēmējs | Apgabals | Atjaunotie uzdevumi |
| --- | --- | --- |
| Veridis Fallon | 7355 | 41267, 41288, 41311, 41633, 41639, 41645, 41651, 41657, 41663 |
| Sylvia Hartshorn | 7600 | 41272, 41312, 41634, 41640, 41646, 41652, 41664 |
| Ransa Greyfeather | 7731 | 41206, 41235, 41237, 41635, 41659, 41665 |
| Valdemar Stormseeker | 7803 | 41277, 41298, 41313, 41636, 41648, 41654, 41660 |

Izolētā pārbaudē sākotnēji trūka visu 29 rotāciju. Atkārtota migrācijas piemērošana deva identiskus datus. Visi 29 uzdevumi izturēja pārbaudi abām frakcijām ar īstajiem saņēmējiem, priekšmetu patērēšanu un vienreizēju atlīdzību. Pārbaudīta sākšana pareizajā apgabalā, atbloķēšana un prasmes slieksnis uzdevumiem ar šādu prasību. Pārlaižot iepriekšējās regresijas izturēja 14 uzdevumi un abas 41669 rotācijas. Kontrolvaicājums parādīja arī citas saglabātās nodošanas saites, tāpēc pārbaude tika precizēta, lai salīdzinātu katru apstiprināto kvestu un saņēmēju pāri.

Darba MySQL atkārtotajā lasījumā sakrita 29 rotācijas, priekšmetu prasības un nodošanas saites. Migrācijas SHA-1 ir `3C005576F4382D149882CFE984B650A5378E0EBE`. Kanoniskais `worldserver` ieslēdzās un korekti aizvērās bez jaunām avārijām, kļūdām vai brīdinājumiem. Diagnostikas oriģinālfaili un dzēšanas manifests ir `fixed/2026-12-06-restored-work-orders/`. Arhīva manifesta SHA-256 ir `190702E9350AA791B6D12F0DA6649A8A217E1F8768CE262F17F9025FB8D7BCDF`. Pagaidu testa būve un simboli dzēsti, atbrīvojot 150 830 068 baitus. Klientā paliek pārbaudāms kartes marķieris un atlīdzības attēlojums.
