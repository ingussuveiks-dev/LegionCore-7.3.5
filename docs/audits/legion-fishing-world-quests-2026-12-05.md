# Legion zvejas pasaules uzdevumi

Septiņiem zvejas uzdevumiem rotācijas rindās trūka sākšanas apgabala. To sākotnējiem lielajiem zivju bariem bija kvesta loma rindas, bet `FishingHole.chestLoot` norādīja uz tukšām laupījuma veidnēm. Vietējie 7.3.5 kartes dati, darbatabulu izvietojumi, kvesta kartes punkti un fāžu nosacījumi sakrita tālāk norādītajās vietās.

| Kvests | Apgabals | Zivju bars | Kvesta fāze |
| --- | --- | --- | --- |
| 41243 | 7731 | 254054 | 5971 |
| 41270 | 7617 | 247584 | 6321 |
| 41609 | 7729 | 247489 | 5972 |
| 41610 | 7352 | 254057 | 5486 |
| 41611 | 7334 | 247581 | 5485 |
| 41612 | 7668 | 254059 | 6322 |
| 41613 | 8332 | 254060 | 6323 |

Migrācija sasaista sākotnējo rotāciju ar īsto apgabalu un katru zivju baru ar tā jau esošo lomu. Kvesta zivs pieejama spēlētājam, kam tā vajadzīga aktīvā uzdevumā. Saglabāti zvejas prasmju un 41694 piekļuves nosacījumi, esošie zivju baru izvietojumi un fāzes, loma daudzumi un 12 stundu rotācijas ilgums.

## Servera un izvietošanas pārbaudes

- Izolētajā datubāzē migrācija piemērota divreiz. `Test-QuestObjectLootNative.ps1 -LegionFishingWorldQuests` abu frakciju spēlētājiem pārbaudīja visus septiņus uzdevumus pie īstajiem zivju bariem. Pārbaudīta sākšana pēc piekļuves un zvejas prasmes 75, īstā kvesta fāze, atkārtoti lomi no zivju bara, atlīdzība pēc desmit zivju savākšanas un fāzes noņemšana. Pārbaude atjaunoja zivju bara gatavības stāvokli starp lomiem, lai aptvertu atkārtotu laupījuma saņemšanu. Kontrolmēģinājums ar sākotnējiem datiem atkārtoja trūkstošo kvesta sākumu un tukšās laupījuma atsauces. Abos gala mēģinājumos stderr bija tukšs un nebija jaunu servera kļūdu vai avāriju.
- Darba MySQL reģistrēja `2026_12_05_03_legion_fishing_world_quests.sql` kā `RELEASED` ar SHA-1 `614DF3E265FE418DBF6854201F3B6423DCB27EA5`. Pēc ielādes pārbaudīti visi septiņi apgabali un zivju baru laupījuma identifikatori. Darba `worldserver` ar PID 19236 sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa MariaDB ar PID 4128 korekti aizvērās ar kodu 0.

Arhīvā `fixed/2026-12-05-profession-fishing/` saglabāti 137 diagnostikas faili. Arhīva manifesta SHA-256 ir `FC21CA5F5F1B3D48E479449BB2AA767B1850195E8E11B9BE82EED3C7226D692E`. Izdzēsti četri būves faili ar 150 637 633 baitiem. Dzēšanas manifesta SHA-256 ir `7BB2347DEBEE39DDC9FD8F2A8CB140807AEFDFC4871F4F506A149EABF3917992`. Pēc tīrīšanas darba izpildfaili un konfigurācija sakrita un avāriju mape bija tukša.

Vēl jāpārbauda zivju baru redzamība, makšķeres un pludiņa lietošana, zivju bara dabiskā atjaunošanās un kartes attēlojums klientā.

## Huge Stormrays (41275)

Atjaunots sākums pie 7.3.5 kvesta kartes punkta Stormheim apgabalā 8337. Esošais zonas atklātā ūdens loms dod 134571 aktīvā kvesta makšķerniekam. Uzdevumu var pabeigt ar desmit šādām zivīm. Spēlētāju ziņojumi piemin vairākas lielā zivju bara vietas. Darba un vēsturiskajos datos atradu pašu bara paraugu 247587, un tā sākotnējo izvietojumu un rotācijas sadalījumu vēl jāpārbauda. [Huge Stormrays vietu apraksti](https://www.wowhead.com/ptr/quest%3D41275/huge-stormrays)

Izolētajā serverī pārbaudītas abas frakcijas pie kartes punkta ar īsto 45727 piekļuves nosacījumu un zvejas prasmi 75. Serveris no atklāta ūdens laupījuma ieskaitīja desmit zivis un vienu reizi izsniedza atlīdzību. Kontrolmēģinājums ar tukšo apgabalu atkārtoja trūkstošo kvesta sākumu. Atkārtoti sekmīgas arī iepriekšējās septiņas zivju baru pārbaudes. Gala stderr bija tukšs un nebija jaunu servera kļūdu vai avāriju.

Darba MySQL reģistrēja `2026_12_05_06_stormheim_huge_stormrays_area.sql` kā `RELEASED` ar SHA-1 `77581B762BDC723FCEC11196E79278AD05A979DD`. Pēc ielādes pārbaudīts apgabals 8337. Darba `worldserver` ar PID 22024 sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa MariaDB ar PID 19000 korekti aizvērās ar kodu 0.

Arhīvā `fixed/2026-12-05-profession-stormray/` saglabāti 102 diagnostikas faili. Arhīva manifesta SHA-256 ir `15FDAEF44B8ED31F44434B6075E89357FDCD92F275A7B359E8251264B277997E`. Izdzēsti četri būves faili ar 150 595 227 baitiem. Dzēšanas manifesta SHA-256 ir `224FA62267B44BE6DD224373B0D9A97A7FBAC35BC786D6EDA47338A7A6A4FCD1`. Darba izpildfailu un konfigurācijas kontrolsummas sakrita un avāriju mape bija tukša.

## Stonescar Gorge zivju bars

Migrācija 28 atjauno 247587 pie klienta kvesta punkta `2780, 2323`. Kartes pārbaudē tas atrodas Stonescar Gorge apgabalā 8337, un ūdens virsma ir `142.458`. Divi spēlētāju pieraksti objekta un kvesta lapās novieto baru tajā pašā strauta posmā. Izvietojums lieto brīvu 7.3.5 fāzi 5609. Sākotnējā bara SQL fāzes saite nav atgūta. Skold-Ashil un Helmouth Shallows rotāciju sasaistes vēl jāapstiprina. [Stonescar Gorge objekta dati](https://www.wowhead.com/object%3D247587/huge-fever-of-stormrays) [Kvesta vietu pieraksti](https://www.wowhead.com/ptr/quest%3D41275/huge-stormrays)

Serverī bija saglabāts bara laupījums, bet veidne norādīja uz tukšu laupījuma ID. Tagad bara loms izmanto savu tabulu, un kvesta zivs pieejama aktīva kvesta makšķerniekam. Servera fāžu ielādētājs pieņem pasaules kvesta nosacījumu, un rotācijas izmaiņas liek spēlētāja pavedienam pārvērtēt fāzi. Abu frakciju testos pārbaudīta bara redzamība tikai pēc kvalificētas sākšanas, desmit zivju savākšana caur parasto lomu, viena atlīdzība un fāzes noņemšana. Atkārtoti izpildītas septiņu esošo baru pārbaudes un atklātā ūdens pārbaude. Fiziska iemetiena attēlojums un bara atjaunošanās parastā tempā vēl jāpārbauda klientā.

Darba MySQL migrāciju reģistrēja kā `RELEASED` ar SHA-1 `CAE0C88B2B2C7A20F87A46EE9AE5C0CFA5FF7196`. Kontrolstarts sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām servera kļūdām, brīdinājumiem vai avārijām.

## Helmouth Shallows un Skold-Ashil

Vietējie 7.3.5 dati apstiprināja, ka pārējās divas vietas ir atsevišķi uzdevumi ar savām 12 stundu rotācijām. Helmouth Shallows 41614 izmanto kartes punktu `3328, 1907`, baru 254055 un esošo fāzi 5601. Skold-Ashil 41615 izmanto `2062, 1402`, baru 254056 un esošo fāzi 5602. Abu kartes punktu ūdens virsma ir 0. Pie Helmouth Shallows saglabāju 7.3.5 apgabalu grupas dalībnieku 7698 un pievienoju ūdens apgabalu 7847, kur karte novieto mērķi. Skold-Ashil punkta ūdeni izvilktā karte pieskaita Stormheim pamatapgabalam 7541. [Helmouth Shallows un Skold-Ashil vietu pieraksti](https://www.wowhead.com/ptr-2/quest%3D41275/huge-stormrays) [Skold-Ashil kvesta un bara saite](https://www.wowhead.com/ptr/quest%3D41615/huge-stormrays)

Migrācija 33 sasaista barus ar esošajām loma tabulām un pievieno kvesta zivi 134571. Saglabāju parastās zivis, retās ēsmas nosacījumus, katra uzdevuma sākotnējo klienta piekļuvi un pasaules stāvokļa mainīgos. Baseline atkārtoja tukšās loma atsauces un abu baru trūkumu. Izolētajā serverī abas frakcijas izpildīja abus uzdevumus ar 45727 piekļuvi un vismaz 75 zvejas prasmi. Pārbaudīju abu baru fāzes, desmit zivju saņemšanu, vienu atlīdzību un fāzes noņemšanu. Atkārtoti izpildītas septiņas pārējās zivju baru pārbaudes, Stonescar Gorge bars un atklātā ūdens pārbaude. Fiziska iemetiena izskats, bara dabiskā atjaunošanās un zivju baru kartes attēlojums klientā vēl nav novēroti pēc labojuma.

Darba MySQL migrāciju reģistrēja kā `RELEASED` ar SHA-1 `601AB0BBC12F0B37C9446F851871C6D08EE013D8`. Privātajā datu kopijā atkārtota piemērošana nevienu rindu nemainīja. Visi regresijas procesi un darba kontrolstarts beidzās bez jauniem `DBErrors.log` ierakstiem, kļūdām un avārijām.

## Triju rotāciju atkārtota pārbaude 6. decembrī

Darba datos ir tieši trīs priekšmeta 134571 mērķi, katrs ar desmit zivju prasību. TDB 735.00 saglabā tos pašus trīs mērķus. Stonescar Gorge 41275 lieto pasaules stāvokli 10941, Helmouth Shallows 41614 lieto 11260, un Skold-Ashil 41615 lieto 11261. Katram ir savs 43 200 sekunžu ieraksts. Serveris no zvejas uzdevumu veidnes Stormheim zonā nejauši atlasa no viena līdz diviem zvejas kvestiem, skaitā iekļaujot jau aktīvos. Precīza Blizzard servera variantu secība nav pieejama.

`Test-LevelQuestOfferData.ps1` atkārtoti nolasīja visas trīs darba rotācijas, sešus fāžu nosacījumus un triju izvietoto baru lomu. Iepriekšējo servera pārbaužu rezultāti abām frakcijām pierāda katra varianta ceļu līdz atlīdzībai. Šajā reizē netika gaidīta dabiska 12 stundu maiņa un netika atkārtota makšķerēšana klientā. [90.–100. līmeņa atkārtotā pārbaude](level-90-100-quest-routes-2026-12-06.md)

## Lively Stormrays (41274, 41602, 41603)

Izvietojumi palika 7.3.5 datos ar fāzēm 5604, 5603 un 5605. Trūka visu trīs rotāciju, un zivju baru kopīgā laupījuma atslēga 65097 bija tukša. Katrs bars tagad izmanto savu jau esošo 134570 laupījuma ierakstu ar aktīva kvesta prasību. Fāzēm vajag gan aktīvu rotāciju, gan pieņemtu uzdevumu. Saglabāju vietējo atklātā ūdens lomu un 10 zivju mērķus. [41602 novērojumi Weeping Bluffs](https://www.wowhead.com/quest%3D41602/lively-stormrays) [41603 zivju bara novērojumi](https://www.wowhead.com/quest%3D41603/lively-stormrays)

Klienta 7.3.5 `QuestV2CliTask` un `WorldStateExpression` sasaista uzdevumus ar 10940, 11250 un 11251. `AreaGroupMember` apstiprina saglabātās apgabalu grupas. Vēsturiskās TrinityCore 2017-07-02 kartes koordinātas sakrīt ar baru grupām. Trīs fāzes katalogā trūka, tāpēc hotfix lieto blakus esošo makšķerēšanas fāžu 5601 un 5602 karogus. Lietoju šī servera 12 stundu makšķerēšanas rotāciju. Blizzard sākotnējo taimera ilgumu un rotācijas secību šiem trim variantiem neizdevās apstiprināt.

Izolēta servera pārbaude atkārtoja trūkstošās rotācijas un tukšo laupījuma sasaisti. Pēc migrācijām visi trīs varianti sasniedza atlīdzību abām frakcijām caur zivju bara laupījumu. Pārbaudīta piekļuve pēc pasaules uzdevumu atbloķēšanas un pie 75 prasmes, vienreizēja atlīdzība un bara fāzes noņemšana. Nebija jaunu servera kļūdu vai avāriju. Makšķeres iemešana un fāzes attēlojums klientā paliek pārbaudāms spēlē.

## Sešas papildu zvejas rotācijas

Sešiem uzdevumiem bija izvietoti zivju bari un 7.3.5 fāžu definīcijas. To esošie kvesta lomi bija aiz tukšām laupījuma atslēgām, un serverim trūka rotācijas ierakstu. Saglabāju esošās koordinātas, fāzes un lomus. `Lively Mossgill Perch` rotācijā iekļauts sākotnējais apgabals 7647 un divi zivju baru apgabali 7667 un 7702. `Huge Cursed Queenfish` saglabā esošo 41166 mērķa nosacījumu.

| Uzdevums | ID | Pasaules stāvoklis | Zivju bars | Rotācijas apgabali |
| --- | --- | --- | --- | --- |
| Huge Cursed Queenfish | 41265 | 10931 | 254058 | 7352 |
| Lively Mossgill Perch | 41269 | 10935 | 247583 | 7647, 7667, 7702 |
| Lively Highmountain Salmon | 41596 | 11244 | 260004 | 7800 |
| Lively Highmountain Salmon | 41597 | 11245 | 260005 | 8050 |
| Lively Cursed Queenfish | 41598 | 11246 | 259930 | 7334 |
| Lively Cursed Queenfish | 41599 | 11247 | 259931 | 7348 |

Pasaules stāvokļi ņemti no katra uzdevuma `QuestV2CliTask` un `WorldStateExpression` ieraksta. Izmantots vietējais 12 stundu grafiks, kā pārējiem šī servera zvejas pasaules uzdevumiem. Izolētā pārbaudē katram variantam pārbaudīts viens sākotnējais bars abām frakcijām. Pēc 41694 atbloķēšanas un 75 makšķerēšanas prasmes bars kļuva pieejams, 10 zivis deva vienu atlīdzību, un bara fāze aizvērās. Atkārtoti izturēja arī septiņi iepriekšējie zvejas uzdevumi un divas `Huge Stormrays` alternatīvas.

Pirmā sešu variantu pārbaudes fixture izlaida 41166 veidni un tādēļ ziņoja par nederīgu fāzes nosacījumu. Fixture tagad ielādē īsto veidni. Vienā vēlākā pārbaudē izolētā MariaDB instance sasniedza savu 20 minūšu darbības limitu testa vidū, un tests pārtrūka ar savienojuma kļūdu. Atkārtojumos ar jaunu izolēto sesiju visi deviņi labotie varianti izturēja pārbaudi. Izolētā sesija pēc testiem tika korekti aizvērta.

Darba MySQL atkārtoti nolasīti deviņi rotācijas ieraksti, deviņas fāžu saites, deviņas laupījuma veidnes, 36 izvietojumi, trīs Stormheim fāzes un trīs migrāciju kontrolsummas. Abi kanoniskie starti sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Diagnostikas oriģinālfaili un dzēšanas manifests ir `fixed/2026-12-06-fishing-rotations/`. Arhīva manifesta SHA-256 ir `8E4164087C891D1CF6A71D842384EA2785681EDA3F1D009A66343A81D1EE6C95`. Pagaidu testa izpildfails, simboli un sasaistes faili dzēsti, atbrīvojot 151 095 564 baitus. Darba izpildfailu kontrolsummas sakrita pirms un pēc tīrīšanas.

## Herbalism rotācijas 41296, 41299 un 41529

`Flourishing Fjarnskaggl` un `Bushy Aethril` atjaunoti ar esošajiem izkārtojumiem, fāzēm un sākotnējiem priekšmetu ID. Abi vākšanas objekti tagad izmanto savu laupījuma tabulu. Koplietotā 62227 tabula paliek piesaistīta `Flourishing Foxflower`. `Bushy Aethril` rotācija aptver visas trīs blakus esošās vietas ar sākotnējiem fāzētajiem augiem. Visus trīs pasaules stāvokļus apstiprina 7.3.5 `WorldStateExpression` ieraksti. Izmantots vietējais 12 stundu grafiks.

`Fjarnskaggl Cluster` 7.3.5 TDB saglabā viena pudura mērķi 103847. Esošais aktieris 103846 iedarbināja 1,5 sekunžu savākšanu 182302 un uzreiz mēģināja sākt ieskaites burvestību 205682. Serveris otro noraidīja ar rezultātu 123. SmartAI tagad izsauc to pēc faktiskā savākšanas trāpījuma, saglabājot sākotnējo 205681 ieskaiti. Tiek pārbaudīts aktīvs uzdevums, spēlētāja dzīvība un attālums gan klikšķī, gan trāpījumā.

Abas frakcijas servera pārbaudē izpildīja katru savākšanas uzdevumu ar īstajiem objektiem. 41299 un 41529 pārbaudīta Herbalism burvestība un laupījuma pakete katram no desmit augiem, 75 prasmes slieksnis, atlīdzība un fāzes aizvēršana. 41296 pārbaudīts atbloķēšanas nosacījums, attālums, savākšanas aizture un viena atlīdzība. Sākotnējā augu testā objekta atjaunošanas intervāls bija par īsu un tests sāka atvēršanu pirms laupījuma gatavības. Atkārtotā pārbaude sagaidīja gatavu objektu. Pēc labojumiem sekmīgas arī iepriekšējās zvejas regresijas.

Abi kanoniskie starti ielādēja darba datubāzes migrācijas, sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām vai brīdinājumiem. Atkārtotajā MySQL lasījumā sakrita abu migrāciju SHA-1, laupījuma saites, fāžu nosacījumi un secīgais klikšķa un trāpījuma ceļš. Diagnostikas oriģinālfaili un dzēšanas manifests ir `fixed/2026-12-06-gathering-rotations/`. Arhīva manifesta SHA-256 ir `E10ED73AE9019D17741CAFD30DCB7A3FDBFC7861BD4A7CB1FE627439AD5710B3`. Šīs pārbaudes pagaidu izpildfails, simboli un sasaistes faili dzēsti, atbrīvojot 151 174 683 baitus.

## Slippery Stormrays (41278)

Izskatīta visa 73 sekunžu 2016. gada izspēles secība ar kadriem ik pēc divām sekundēm un lielākiem kadriem pie mijiedarbībām. Sākumā spēlētājs Helmouth Shallows kartē parāda atrašanās vietu. Ap 6. sekundi viņš sāk vākt Boom Bait no spridzekļu kaudzes, tad iegūst papildu darbības pogu. Ap 14. sekundi ir redzams mērķēšanas aplis uz ūdens, ap 16. sekundi sprādziens un gaisā izmestās zivis. Katru nokritušo zivi savāc manuāli. Pēdējā savākšanas posmā redzamas 24/24 zivis un automātiska Stormray atlīdzība. Tā laika spēlētāju pieraksti apstiprina sešas zivis no bara un atrašanās vietas Helmouth Shallows un Tideskorn Harbor. [2016. gada izspēle](https://www.youtube.com/watch?v=dhliD8OvynU) [2016. gada ziņojums par zivju baru](https://www.wowhead.com/npc%3D104321/slippery-stormray-school) [Ziņojums par sešām zivīm no bara](https://www.wowhead.com/ptr/quest%3D41278/slippery-stormrays)

7.3.5 kvesta mērķis 282349 prasa vienu 135496 un mērķis 282158 prasa 24 priekšmetus 135489. Esošā Boom Bait lādes veidne 247875 jau norāda uz 135496 laupījumu. Aura 226650 izmanto `OverrideSpellData` 790, kas piedāvā zemes mērķēšanas burvestību 206396. `Fish Bomb` burvestībām 206419, 206421, 206422 un 206423 ir raķetes efekts, kas izpilda 206425 ar `Stunned Stormray` 104322 un izsaukuma īpašībām 1362. Ēsmas darbības burvestībai 206396 un vienības burvestībai 206417 vajadzīga servera sasaite. Klienta burvestību datos nav 135489 izveides efekta.

Publiskajā Boom Bait kartē ir desmit noapaļoti ēsmas punkti. 2017. gada TrinityCore kartes dati satur atsevišķus ēsmas un zivju meklēšanas apgabalus. No šiem avotiem un 7.3.5 kartes virsmas datiem atjaunoti septiņi ēsmas izvietojumi un pieci seklūdens zivju bari. Zivju baru pozīcijas rekonstruētas, jo sākotnējās izvietojuma rindas izskatītajos arhīvos neatradās. Rotācija izmanto vietējo 12 stundu zvejas grafiku, sākotnējo zvejas prasmi un pasaules stāvokli 10944. [Boom Bait kartes punkti](https://www.wowhead.com/object%3D247875/boom-bait)

Esošā 247875 lāde dod ēsmas priekšmetu caur 7.3.5 `Opening Kneeling` 6478. Kamēr spēlētājam ir aktīvs kvests un ēsma, aura 226650 dod zemes mērķēšanas darbību 206396. Derīgs sprādziens pie reāli izvietota bara izsauc sešas īpašniekam redzamas 104322 zivis ar 206425 izsaukuma īpašībām. Izmantots 206417 sprādziens un rekonstruēta zivju kustība uz piemērotu virsmu. Katra zivs dod priekšmetu tikai pēc nolaišanās un paša īpašnieka klikšķa. Pilna soma saglabā zivi atkārtotam mēģinājumam. Dabiskais kvesta atlīdzības ceļš izsniedz 20–30 Stormray ar servera piecu vienību soli. Saglabātie kvesta dati satur rotācijas sākuma laiku, lai iepriekšējās rotācijas munīcija un zivis nepārietu uz nākamo uzdevumu.

Sākotnējā pārbaude reproducēja trūkstošo rotāciju. Pēc atkārtoti piemērojamās migrācijas abas frakcijas izpildīja ceļu no zvejas prasmes 75 un ēsmas lādes līdz 24 zivīm un atlīdzībai ar klienta darbības un zivju klikšķa servera apstrādi. Pārbaudīti visi pieci bari, septiņu ēsmas punktu virsmas, tukšs mērķis uz sauszemes, atkārtots sprādziens, cita spēlētāja klikšķis, pilna soma un darbības atjaunošana tās pašas rotācijas laikā. Pārbaudīta arī iepriekšējās rotācijas ēsmas un darbības noņemšana, sākoties nākamajai. Sākotnējos testa mēģinājumos atklāti trīs atsevišķi cēloņi. Zemes mērķa pakete neiestatīja kartes identifikatoru. Testa somas pildījums rakstīja ārpus testa spēlētāja atbloķētajām vietām. Piektajā punktā VMap atrada klinti virs straumes. Pēc labojumiem gala pārbaude izdevās bez jaunām avārijām, kļūdām vai brīdinājumiem.

Kanoniskais `worldserver` ar SHA-256 `B3E4BE18F98063943461619B4226E6FDFC29931E631AE89C914BBFEAFC76F4C3` sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. MySQL migrāciju ar SHA-1 `FE75D85F54054D4288AF4F1428C03AEA1D5D26CB` atzīmēja `RELEASED`. Servera dati sakrita ar pārbaudītajiem izolētās datubāzes ierakstiem. Izpildfailā pārbaudītas jaunās Stormheimas reģistrācijas un esošie kvesta atlīdzības drošības nosacījumi. Diagnostikas oriģinālfaili un dzēšanas manifests ir `fixed/2026-12-06-slippery-stormrays/` ar arhīva manifesta SHA-256 `105A07A6AEEC9F9F6F6382C9CC6BD7FC7F31F1E056CDEA773071B84879142916`. Pēc pārbaudes dzēsti 15 pagaidu būves faili ar 1 548 792 888 baitiem. Saglabāta iepriekšējās kanoniskās būves atjaunošanas kopija. Zivju animācija, mērķēšanas aplis un izvietojumu redzamība spēles klientā vēl jāpārbauda.
