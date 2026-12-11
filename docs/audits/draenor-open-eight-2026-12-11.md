# Draenor 90.–100. līmeņa astoņu atvērto kvestu turpinājums

## Pabeigtie 33729 un 34097 Born to Shred

Abas frakcijas ieguva 100 × 75948 ar oriģinālā prototipa Electrostatic Distortion, saņēma vienu darba datos paredzēto atlīdzību un pieņēma *Engineering Her Demise*, joprojām atrodoties prototipā. Nodošanas aktieris 75968 ir 75942 pasažieris 1. sēdvietā. Gan darba pasaules dati, gan 2015. gada transportlīdzekļu arhīvs satur šo sasaisti. Pārbaude publicēta kommitā `e6b28e3f8`. [Born to Shred pārbaude](talador-born-to-shred-2026-12-11.md)

## 33731 un 34099 The Battle for Shattrath

Legion 26972 LFG 778 rāda karti 1207, scenāriju 331 un grūtības ID 12. Visu sešu sākotnējo soļu kritēriju lapas ir notikumu tipa 92. To dati satur 42809, 42033, 42032/42109, 41623, 39193/40692/41842 un 40688/42038. Darba `scenario_data` rindā LfgDungeonID ir nulle, 778 nav `lfg_entrances`, un 1207 nav instances veidnes vai dalībnieku izvietojumu. Kvesta 33731 saņēmējs ir Durotan 79604. Kvesta 34099 saņēmēja ir Yrel 79608. [WoD nodošanas aktieru ieraksti](https://github.com/TrinityCore/TrinityCore/issues/15294)

Atrasta cita 26972 projekta realizācija, kuras notikumu ID sakrīt ar klienta datiem. Tā pievieno savu instances kodu, koordinātas un pielāgotos palīgaktierus 900130/900131. Tā arī aizvieto 75805 SmartAI. Mūsu 75805 saņem abus iepriekšējos kvestus 34962 un 34963. Trūkst oriģinālo 1207 izvietojumu un pašu pāreju ierakstu, kā arī abu frakciju pārbaudes no ieejas līdz atlīdzībai ar šo spēles kodu. Atsauces realizācija paliek ārpus darba pasaules. [Citas 26972 realizācijas SQL](https://github.com/Titans-Project/LegionCore-Reforged/blob/aae8300/sql/updates/world/2026_10_25_00_battle_for_shattrath_scenario.sql) · [Scenārija pārejas](https://warcraft.wiki.gg/wiki/The_Battle_for_Shattrath)

## 35172 Your Second Blacksmithing Work Order

Pirmajiem pasūtījumiem darba datos ir divi reāli piedāvājumi. 77359 sāk Alliance 35168 un 79867 sāk Horde 37569. Otrajam pasūtījumam 35172 vēsturiskais 19831 POI ir saglabāts, un 2015. gada NPC dati apstiprina tikai nodošanu Yulia Samras 77792 vai Kinja 79817. Legion 26972 `QuestV2` rāda vienu pabeigšanas bitu 16787 ierakstiem 35172 un 37587. Arī abu pirmo kvestu bitu dati sakrīt, tiem ir 16783. Kopīgais bits nepasaka, kurā brīdī otrā kvesta piedāvājumam jāparādās.

Konteineri ir 49 Alliance un 58 Horde. Abiem jau zināmajiem pasūtījumiem 103/123 `OnCompleteSpellID` ir nulle. Darba servera pasūtījuma savākšana neapstrādā kritēriju 182. Arī jaunākais vietējais TrinityCore to atzīmē kā neimplementētu `CollectGarrisonShipment`. Joprojām vajadzīgs sākotnējā piedāvājuma pierādījums un abu konteinera kritēriju pārbaude ar īstu savākšanas notikumu. [WoD nodošanas aktieru ieraksti](https://github.com/TrinityCore/TrinityCore/issues/15294) · [Pasūtījuma apraksts](https://legacyofwarcraft.com/db/tww/quest/35172.html)

## 34890 The Final Step

26972 priekšmetu dati apstiprina Horde 112542 → 164202 → 40876. Alliance 112543 ir atsevišķs ceļš 164203 → 40877. Abiem notikumiem darba `event_scripts` nav rindu. Arhīva SQL rindā redzamais 40876 ir tēla modeļa DisplayID no `creature_model_info`. Horde teksts norāda lietot rulli pie Morkurk un saņemt pastiprinājumu. Atsevišķā 162568 burvestība rāda trīs izsauktus Kirin Tor Magus, bet nav atrasta saite no 40876 uz šīs burvestības izpildi. Izsauktais 80389 darba WDB saucas Kirin Tor Magus. 162326/162327 → 162328 izsaukuma definīcija ir zināma, bet paša izsaukuma piesaiste šī kvesta posmam paliek atvērta. Statiskā Magister Krelas 80390 atlīdzība ir pārbaudīta iepriekš. [WoD Horde kvesta apraksts](https://warcraft.wiki.gg/wiki/The_Final_Step_(Horde)) · [Iepriekšējā atlīdzības pārbaude](talador-final-step-reward-2026-12-11.md)

## 35005 un 35019 Prepare for Battle

Darba datubāzē 159390 joprojām ir abu kvestu atlīdzības burvestība. Papildu 26972 `SpellEffect` pārbaudē vienīgais 168172 izsaukums ir 238031 (159390 efekts 1, tips 140). Atsevišķa 168172 efekta nav, un darba SmartAI nav alternatīva izsaukuma. Iepriekš pārbaudīto pilno WoD katalogu un abu frakciju video rezultāti saglabāti atsevišķi. Vajadzīgs WoD efekta ieraksts vai pierakstīta izpilde pēc atlīdzības. [WoD katalogu un video audits](tanaan-prepare-for-battle-168172-2026-12-11.md)

## Serveri un testa faili

Abi kanoniskie serveri sasniedza gatavību un pabeidza darbu ar kodu 0. *Born to Shred* pabeigtajā pārbaudē un kanoniskajā palaišanā nebija jaunu servera brīdinājumu vai kļūdu. Kanoniskā `Crashes` mape ir tukša. Iepriekšējais 14 337 baitu `DBErrors.log` saglabāts. Izolētā MariaDB korekti beidza darbu ar kodu 0, un abu pārbaudes tēlu priekšmetu un atlīdzības ierakstu atlikums ir nulle.

Diagnostikas arhīvā `build-extractors/bin/Release/fixed/2026-12-11-draenor-open-eight` pārbaudītas 108 failu kopiju SHA-256 summas. Noņemti četri regenerējami testa būvējuma faili, kopā 192 638 506 baiti. Precīzie ceļi un summas saglabātas `cleanup.json`. Kanonisko izpildfailu un konfigurācijas integritāte pārbaudīta pēc tīrīšanas.
