# Draenor 90.–100. līmeņa sešu atvērto kvestu turpinājums

## The Battle for Shattrath 33731 un 34099

Legion 26972 dati sasaista LFG 778 ar karti 1207, scenāriju 331 un grūtības ID 12. Darba `scenario_data` ir 331/1207 ieraksts ar grūtības un LFG vērtībām 0. Darba datos trūkst 778 ieejas un 1207 instances veidnes, radījumu un objektu. Arī vietējos TDB 735.00 un 1210.26091 arhīvos neatradās šīs instances sākotnējo dalībnieku izvietojumi. Khadgar 75805 darba scenārija piedāvājuma zari izsaka dialogu. Nav atrasta ceļošana uz 1207. WoD avotos nodošanas aktieri ir Durotan 79604 un Yrel 79608. [WoD aktieru ieraksti](https://github.com/TrinityCore/TrinityCore/issues/15294) · [Horde scenārija apraksts](https://warcraft.wiki.gg/wiki/The_Battle_for_Shattrath_(Horde)) · [Alliance kvesta gaita](https://www.wowhead.com/quest=34099/the-battle-for-shattrath)

Ar darba servera 1207 kartes ģeometriju pārbaudītas 222 publiskās atsauces koordinātas. Katram punktam atradās tuvākā virsma. Septiņi atsauces punkti atšķīrās no tās vairāk nekā par trim jardiem. Kartes augstuma zīme tabulā ir atsauces Z mīnus `Map::GetHeight`. Novirze viena pati nepasaka, vai aktieris bijis gaisā vai uz kustīga objekta. [26972 atsauces SQL](https://github.com/Titans-Project/LegionCore-Reforged/blob/aae8300/sql/updates/world/2026_10_25_00_battle_for_shattrath_scenario.sql)

| Atsauces GUID | Veidne | Z starpība jardos |
|---|---:|---:|
| 146926103 | 900131 | +3,57 |
| 146926104 | 900131 | +3,08 |
| 146926105 | 900131 | +3,49 |
| 146926106 | 84752 | +35,01 |
| 146926120 | 77204 | −6,72 |
| 146926121 | 77204 | −5,87 |
| 25926012 | 233774 | −4,78 |

Atsauces realizācija ievieš savus palīgaktierus 900130 un 900131, satur pielāgotu 2601301 objektu un aizstāj Khadgar 75805 SmartAI. Mūsu 75805 apkalpo arī abu frakciju iepriekšējos kvestus 34962 un 34963. WoD Horde ceļvedis norāda runāt ar Gazlowe pie 50,49/34,97 un pēc kaujas izmantot Khadgar portālu uz Vol’jin’s Pride. Alliance ceļvedis norāda runāt ar Thaelin Darkanvil pie 50,5/34,9 un pēc ainas lietot Portal to Talador, lai nodotu kvestu pie Yrel Redemption Rise. Šie ir kartē rādītie orientieri. Pilnai pārbaudei vajadzīgi sākotnējā pārejas ierosinātāja dati un reproducējami 1207 dalībnieku XYZ, orientācija un fāzes. Ar reālajiem aktieriem vēl jāpārbauda seši posmi, atgriešanās un nodošana abām frakcijām. Vienīgajā vietējā netukšajā 26972 pakešu failā ir veikala un pieslēgšanās dati. [Horde maršruts](https://www.wow-pro.com/horde-talador-guide-source/) · [Alliance maršruts](https://www.wowhead.com/quest%3D34099/the-battle-for-shattrath) · [Vietējo pakešu pārbaude](echoes-of-deathwing-2026-12-07.md#legion-735-pakešu-ieraksti)

Izolētajā serverī abas frakcijas pieņēma kvestu tikai pēc 34962 vai 34963 atlīdzības. Pašreizējā darba būve pieņemšanas brīdī uzreiz atzīmē kvestu kā pabeigtu ar nulli scenārija ieskaišu, jo `CanCompleteQuest` izlaiž mērķus ar `HIDE_ITEM_GAINS`. Ar īstu atlīdzības izvēles pakotni abi sākotnējie saņēmēji pieņēma kvestu un izsniedza priekšmetu pirms kaujas. Horde darba NPC ir Durotan 79604/377218 fāzē 4228 ar atlīdzības komplektu 436. Alliance darba NPC ir Yrel 79608/377219 fāzē 4229 ar komplektu 450.

Labojuma kandidāts pārbauda 35001/34999 ieskaiti pirms kvesta pabeigšanas un apbalvošanas. Agrāk saglabātu nepamatoti pabeigtu kvestu tas atver no jauna pie nodošanas vai pirms ienākošās 331 fināla ieskaites kartē 1207. Izolētajā testā izmantoti īstie 26972 scenārija koki, sākotnējais kvesta piedāvājums un abi īstie saņēmēji. Testa kods kartē 1207 ievadīja scenārija notikumus. Pārbaudīts, ka priekšlaicīgs fināla notikums nedod ieskaiti. Visi seši posmi pabeidzās secībā, fināls deva vienu katras frakcijas ieskaiti un atkārtota atlīdzības izvēle nedeva papildu priekšmetu vai naudu. Katrā frakcijā pārbaudīti abi iepriekš saglabāta statusa labošanas ceļi.

Kandidāts glabājas lokāli `.codex/draenor-open-six-2026-12-11/shattrath-criteria-candidate.patch` kopā ar `NativeShattrathCriteria.cpp`. Ielāpa SHA-256 ir `60AF53897D1502A4C55A335B936F91B377A2C371EB078767E80F3F36570E2608`. To atliek līdz darbojošai ieejai un scenārijam. Pašlaik prasība pēc 331 fināla liegtu abām frakcijām pabeigt kvestu darba pasaulē. Pārbaudē nebija spēlētāja vadītas ieejas, kaujas, atgriešanās, atkārtotas ieiešanas vai atteikšanās un atkārtotas pieņemšanas.

### Ieejas un izvietojumu pakešu pārbaude

Projekta, vietējā TrinityCore un pārējo `C:/wamp64/www` projektu, `D:/wow`, darbvirsmas, dokumentu un lejupielāžu pārbaudē vienīgais netukšais 7.3.5 ieraksts bija `store-debug-20260923.pkt`. Tam ir būvējums 26972 un 69 pilni pakešu ietvari. Tajā ir 0 `CMSG_AREA_TRIGGER`, `CMSG_GOSSIP_SELECT_OPTION`, `SMSG_GOSSIP_MESSAGE`, `SMSG_TRANSFER_PENDING`, `SMSG_NEW_WORLD`, `SMSG_PHASE_SHIFT_CHANGE`, `SMSG_SCENARIO_STATE`, `SMSG_UPDATE_OBJECT` un `CMSG_QUEST_GIVER_CHOOSE_REWARD`. Nav arī saspiestu vai apvienotu pakešu. Pārējo piecu netukšo WoW ierakstu galvenēs ir būvējums 18414.

Pārbaudīto publisko GitHub koku vidū bija Titans, WoWHellgarve, AshamaneCore-Legion735 un PreservationLegionCore. SPP Legion ziņojums par 33731 satur spēles video saiti. Titans sākotnējā realizācija izmanto gan spēlētāja attālumu līdz arkai, gan Khadgar dialoga darbību. Avotos nav pievienots 7.3.5 pakešu ieraksts, no kura varētu noteikt sākotnējo ieejas ierosinātāju un dalībnieku izvietojumus. [SPP Legion ziņojums](https://github.com/spp-issues/SPP-Legion-Issues/issues/331) · [Titans realizācijas kommitā publicētais kods](https://github.com/Titans-Project/LegionCore-Reforged/commit/0d7fc54734e255d18122f3f05bfee886c59210a2) · [Horde apraksts par iešanu cauri arkai](https://warcraft.wiki.gg/wiki/The_Battle_for_Shattrath_(Horde))

No 26972 `WorldSafeLocs.db2` nolasīts kartes 1207 punkts 4697 *Talador Iron Horde Scenario - Start*. Tā koordinātas ir `3029.214355, 2806.744873, 67.415016` un virziens `84.982239°`. Jaunākajā vietējā TDB `world_safe_locs` tie paši lielumi saglabāti ar noapaļojumu. Punkts 4697 atrodas aptuveni 19,5 jardus no atsauces realizācijas LFG ierašanās punkta. 4852, 4853 un 4854 ir attiecīgi ostas, kaujas kuģa un Blackhand kuģa kapsētu punkti. Darba `game_graveyard_zone` visiem trim saglabā neitrālu sasaisti ar zonu 6662. Sākumpunkta ieraksts nepasaka, kura spēlētāja darbība ierosina pāreju un vai abas frakcijas ierodas identiski.

Klienta `AreaTrigger.db2` ir 3 717 ieraksti, tostarp 199 kartē 1116 un 0 kartē 1207. No 1116 ierakstiem tuvākais punkts Titans izmantotajam arkas centram ir 9796, aptuveni 772 jardus tālu, ar 25 jardu rādiusu. Darba `areatrigger_teleport` nav pārejas uz 1207. `GameObjects.db2` kartē 1207 ir četras statiskas klienta ceļa norādes 238897–238900 ap `3007.3, 3127.1`. Darba datos ir `Portal to Talador` veidne 231620, bet kartē 1207 nav objektu vai radījumu izvietojumu.

Darba datos ir Gazlowe 77191, Thaelin 77192, Khadgar 77195 un Iron Star 86671 veidnes. Thaelin izvēlne 17094 sasaistīta ar `BroadcastText` 88735 par došanos uz ostu, un 77195 izvēlnes 16850 opcija izmanto 99356. Abām opcijām `VerifiedBuild` un `ActionMenuID` ir 0, un aktieriem nav izvietojuma vai SmartAI darbības. Šie ieraksti ir pieturas punkti turpmākam salīdzinājumam. Lai pabeigtu kvestus, joprojām vajadzīgs ieraksts ar pāreju uz 1207 un aktieru parādīšanos, sākot no ieejas ar aktīvu 33731 vai 34099. Nolasījumi saglabāti lokāli `packet-followup-*.txt` un `packet-followup-*.tsv` mapē `.codex/draenor-open-six-2026-12-11/`.

### WoD izspēles arhīvā atrastie aktieru izvietojumi

Vietējā Hellscream 6.x arhīva `old/6X/spawn/creature.sql.from_quest_run` ir 689 dažādi kartes 1207 izvietojumi 44 radījumu veidnēm. Faila SHA-256 ir `AF70FFD31A6D8575A01CBDC8A480DE456821D24114814CD14F95C2B36CE3BF2A`. Ieejas tuvumā ir Gazlowe 77191 pie `3038.81, 2823.00, 67.1969`, Thaelin 77192 pie `3042.79, 2823.98, 67.1028` un Iron Star 86671 pie `3040.50, 2826.12, 67.1028`. Arhīvā ir arī divi Khadgar 77195 punkti tālāk ostā un uz kuģa. Rindās Gazlowe un Thaelin saglabāti vienā grūtības un fāzes variantā. Šis WoD momentuzņēmums nepierāda, kuros posmos katrs aktieris ir redzams Legion 26972, un nesatur pāreju no kartes 1116 uz 1207. Izvietojumu izraksts glabājas lokāli `.codex/draenor-open86-2026-12-13/shattrath-wod-map1207.txt`. Lai atjaunotu abas versijas, joprojām vajadzīgs 7.3.5 ieraksts par ieejas aktivizēšanu un aktieru publicēšanu katrai frakcijai.

## Your Second Blacksmithing Work Order 35172

Turpinājumā atrasts vēsturiskais beta satura statuss. Izlaistie pirmie pasūtījumi un turpmākā materiālu savākšana izlabota un pārbaudīta abām frakcijām. [Kalves pārbaude](blacksmithing-work-orders-2026-12-11.md)

Darba `Garrison.cpp` izsekojams kalves 17. tipa pirmā pasūtījuma nosacījums. Tas pieprasa Alliance 35168 vai Horde 37569 un pamācībā izvēlas attiecīgi 113 vai 123. Kad pirmais kvests ir atalgots, pasūtījumu apstrādā darba vietas parastie 103 un 123 ar burvestībām 171959 un 173066. Šajā ceļā neizmanto 35172 vai tā `QuestV2` līdzinieku 37587. `CompleteShipments` pabeigto pasūtījumu savāc un izsniedz materiālus. Šiem diviem pasūtījumiem `OnCompleteSpellID` ir 0, un savākšana neizsauc tipu 182 konteinera 49 vai 58 kritērijam. 35172 darba veidnei nav `SourceSpell` vai sākuma NPC saites. Vēsturiskajos ierakstos apstiprināti Yulia Samras 77792 un Kinja 79817 kā nodošanas aktieri. Vajadzīgs otrā piedāvājuma sākotnējais avots un abu frakciju ieskaite ar faktisko savākšanas darbību. [WoD NPC avots](https://github.com/TrinityCore/TrinityCore/issues/15294) · [Otrā pasūtījuma apraksts](https://legacyofwarcraft.com/db/tww/quest/35172.html)

## The Final Step 34890

Turpinājumā apstiprināti Horde pastiprinājuma paziņojuma aktieris 81507 un vairoga brīdinājuma aktieris 81505. Krelas aprakstā pievienojas jau iepriekšējā kvestu posmā. Izolēti apstiprināta 40876 palaišana pie iesaistīta Morkurk un atlīdzība pie statiskā Krelas. Ruļļa pastiprinājuma izsaukums vēl ir atvērts. [Ruļļa pārbaude](talador-final-step-reward-2026-12-11.md#ruļļa-pastiprinājums-un-krelas)

Horde ruļļa 112542 burvestības 164202 apraksts sasaista pastiprinājumu ar lietošanu pie Morkurk un notikumu 40876. Alliance 112543 ceļš lieto 164203 un 40877. Abiem notikumiem darba `event_scripts` ir tukšs. Horde stāsta tekstā norādi par pastiprinājumu dod Vol’jin’s Pride Grunt. Darba WDB atgriež vairākas šā nosaukuma veidnes, un darba `creature_text` nav attiecīgās norādes rindas, ar ko sasaistīt vienu izvietoto aktieri ar notikumu. 162568 definīcija izsauc 80516, 80548 un 80549. Vēl jāatrod, kādu aktieru kopu izsauc 40876 un kā tas konkrētajā fāzē sasaistīts ar Krelas parādīšanos. Atlīdzība pie statiskā 80390 ir pārbaudīta iepriekš. [164202 apraksts un efekts](https://www.wowhead.com/es/spell=164202/pergamino-de-teletransporte-en-masa) · [Horde stāsta gaita](https://warcraft.wiki.gg/wiki/The_Final_Step_(Horde)) · [Atlīdzības pārbaude](talador-final-step-reward-2026-12-11.md)

## Prepare for Battle 35005 un 35019

Tanaan ceļvedis saista 159390 *Cooldowns* ar paaugstināta līmeņa tēlu atlīdzību. Build 26972 burvestības pirmais efekts 215 ir `SPELL_EFFECT_UPGRADE_CHARACTER_SPELLS`, kura darba kodola apstrādātājs ir `EffectNULL`. Nākamais efekts 238031 ir 140 un atsaucas uz 168172. Meklētajai 168172 joprojām nav efekta definīcijas vai izpildes ieraksta. Šīs divas nepilnības var pārbaudīt atsevišķi, kad atrodami attiecīgie dati. Abas kvesta atlīdzības tika pārbaudītas agrāk. [Tanaan ceļvedis](https://www.wowhead.com/guide/quests/guide-to-questing-in-tanaan-jungle) · [WoD katalogu un abu frakciju video audits](tanaan-prepare-for-battle-168172-2026-12-11.md)

## Serveri un testa faili

Pirmais izolētais scenārija tests pārtrūka ar piekļuves izņēmumu, jo testa inicializācijā trūka `LoadAchievementCriteriaData`. Četri tajā pašā sekundē pārtrauktie privātās MariaDB savienojumi palika tās žurnālā. Pēc servera inicializācijas soļa pievienošanas tests izpildīja visus sešus posmus. Gala testā inicializēta arī spēlētāja sasniegumu apstrāde. Abi sešu posmu un atlīdzības ceļi, kā arī atsevišķā sākotnējās kļūdas atkārtošana beidzās bez jauniem diagnostikas ierakstiem. Testa datubāzei pēc sintētisko datu tīrīšanas nebija atlikušu testa priekšmetu vai atlīdzību, un tās process beidza darbu ar kodu 0.

Kanoniskie `bnetserver` un `worldserver` abi sasniedza gatavību un tika korekti izslēgti ar kodu 0. Nebija jaunu servera brīdinājumu, kļūdu vai avāriju. `Crashes` ir tukša, un iepriekšējais 14 337 baitu `DBErrors.log` ir saglabāts.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-11-draenor-open-six/` saglabātas 144 diagnostikas failu kopijas ar pārbaudītām SHA-256 summām. Dzēsti deviņi pagaidu būves faili, kopā 800 421 816 baiti. Pēc dzēšanas pārbaudītas darba bināru, bibliotēku, konfigurācijas un diagnostikas summas. `manifest.json` SHA-256 ir `21877AB38B845EC1431B2A9ED8743D09E1046F027FCE89FAF8954FC462617AC8`. `cleanup.json` SHA-256 ir `6D1BB79E3DCB0CD93F6EAA73FE8F4BB780ABC37F603FC9BC3C7A3CE568309859`.
