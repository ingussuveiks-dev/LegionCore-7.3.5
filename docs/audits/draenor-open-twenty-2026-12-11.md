# Draenor 90.–100. līmeņa 20 kvestu turpinājums

No 20 kvestiem 12 pārbaudīti līdz atlīdzībai un attiecīgajām servera sižeta pārejām. Tajā kārtā astoņi palika atvērti. Nākamajā kārtā abi *Born to Shred* pārbaudīti līdz atlīdzībai, un seši kvesti vēl ir atvērti. [Astoņu kvestu turpinājums](draenor-open-eight-2026-12-11.md)

## Pabeigtās servera pārbaudes

| Kvests | Pārbaudītais ceļš | Kommits |
| --- | --- | --- |
| 33786 *Crippled Caravan* | No Reenu līdz Fiona sākotnējai fāzei, ieskaitei un atlīdzībai. | `00f746e38` |
| 34987 *The Gunpowder Plot* | Abas frakcijas atvēra mucu, paņēma pulveri, iedarbināja detonatoru un saņēma atlīdzību. | `b0ea05402` |
| 34378 *Establish Your Garrison* | No Gazlowe piedāvājuma pēc 34765 līdz ainas apstiprinājumam, pārcelšanai uz Frostwall un Hearthstone atlīdzībai. | `2a7648159` |
| 34446 un 35884 *The Home Stretch* | Abu frakciju doki, atlīdzība, attiecīgā aina un worldport apstiprinājums uz Draenor. | `d9741b5a2` |
| 34427 un 34478 *A Potential Ally* | Atjaunota Frostflurry Focus aina abām frakcijām. Pārbaudīta faktiskā priekšmeta lietošana, viena ieskaite un atlīdzība. | `8393ba70e` |
| 34398 un 36881 *The Dark Portal* | Viens Alliance dēlis un Khadgar piedāvājums abām frakcijām. Pārbaudīta filmas apstiprinājuma pakete, worldport, atlīdzība un nākamā kvesta pieņemšana. | `bf7f223bb` |
| 34769 *A Choice to Make* | Corral un Tankworks izvēles no oriģinālā Drafting Table, attiecīgais marķieris un atlīdzība pie D'kaan. | `9f895beda` |
| 34682 *Operation: Surprise Party* | Copter 79677 sēdvieta, astoņu punktu servera maršruts un atlīdzība pie Ogir. | `abcdba0dd` |
| 33826 *Where's My Wolf?!* | Atjaunota Torash padošanās ieskaite. Pārbaudīta faktiskā Nerok atbrīvošana un atlīdzība pie izsauktā Durkath. | `7e4a8fa6b` |

Iepriekšējo sižeta posmu stāvokļi izmantoti fāžu sagatavošanai izolētos testa tēlos. Klientā vēl jāpārbauda attēls, skaņa, vadība un tabulā norādītie papildu maršruti. [Pārbaudīto kvestu tabula](draenor-quest-batches-tenth-2026-12-11.md) · [Frostflurry Focus labojums](tanaan-potential-ally-frostflurry-2026-12-11.md) · [The Dark Portal](tanaan-dark-portal-admission-2026-12-11.md) · [A Choice to Make](nagrand-outpost-choice-2026-12-11.md) · [Operation: Surprise Party](nagrand-surprise-party-copter-2026-12-11.md) · [Torash padošanās](frostfire-torash-surrender-2026-12-11.md)

## Atvērtie kvesti

### 35005 un 35019 Prepare for Battle

Pilnos WoD `Spell` un `SpellEffect` katalogos no 6.0.1.18379 līdz 6.2.4.21742 atklājās, ka 159390 no 6.0.1.18738 izsauc 168172. Pašam 168172 nav definīcijas vai efektu. Horde 2015. gada un jaunāks Alliance video nodošanas beigās rāda sabiedroto kustību. Izsaukuma izpildi vai konkrētu efektu no attēla nevar noteikt. Atlīdzība abām frakcijām jau bija pārbaudīta. Vajadzīgs sākotnējais efekta ieraksts vai paketes, kas sasaista 159390 ar tā izpildi. [WoD datu un video audits](tanaan-prepare-for-battle-168172-2026-12-11.md)

### 33731 un 34099 The Battle for Shattrath

Legion 26972 Horde 33731 kokā 35001 ir kritērijs 24381. Alliance 34099 kokā 34999 ir 24380. Abi ir scenārija pabeigšanas tipa 152 kritēriji scenārijam 331. DB2 soļi secībā 747, 1421, 748, 752, 753 un 895 ved no Khadgar ievada līdz Blackhand uz flagkuģa. Darba dati piesaista 331 kartei 1207, kurai nav `instance_template`, `creature` vai `gameobject` rindu. Arī abu vietējo TDB arhīvu 735.00 un 1210.26091 attiecīgajās tabulās kartei 1207 ir nulle rindu. Izvietojumi un soļu pārejas no oriģinālā 7.3.5 ceļa joprojām jāatrod.

Saņēmēji darba datos ir Horde Durotan 79604/377218 fāzē 4228 un Alliance Yrel 79608/377219 fāzē 4229. Abu frakciju ceļveži sakrīt ar šo sadalījumu. [Horde maršruts](https://www.wowhead.com/ptr/quest=33731/the-battle-for-shattrath) · [Alliance maršruts](https://www.wowhead.com/ptr-2/quest=34099/the-battle-for-shattrath)

### 35172 Your Second Blacksmithing Work Order

26972 kritērija koka 38535 divas lapas 25619 un 25752 prasa tipa 182 pabeigtu garnizona pasūtījumu. Alliance 77792 pie konteinera 49 izsniedz 103. pasūtījumu. Horde 79817 pie 58 izsniedz 123. pasūtījumu. Abi pasūtījumi ir *Truesteel Ingot*, ilgst 14 400 sekundes, dod 108257, un to `OnCompleteSpellID` ir nulle. Darba kvestu datos ir abi nodošanas aktieri. Nav sākuma aktiera rindas, StartItem, SourceSpellID vai priekšnoteikuma, kas pierādītu sākotnējo piedāvājumu. `Garrison::CompleteShipments` savāc gatavos pasūtījumus un nepiešķir 182 kritēriju. `AchievementMgr` šim tipam atstāj neimplementētu atzaru. Nepieciešams pierādīts 35172 piedāvājuma avots un sākotnējais pabeigta kalēja pasūtījuma apstiprinājums. [Kvesta teksts](https://wow-god.com/quest/35172-your-second-blacksmithing-work-order) · [Draenor darba pasūtījumi](https://warcraft.wiki.gg/wiki/Work_Order)

### 34890 The Final Step

No Krelas pieņemšanas līdz aizbildņa dotai Morkurk ieskaitei, Nexus laupījumam un faktiskai 430. atlīdzības komplekta izvēlei viss pārbaudīts serverī. Kvestu atstāj atvērtu, jo trūkst teleportācijas ruļļa 164202 izsūtītā notikuma 40876 piesaistes un nav pārbaudīta izsauktā Krelas 80389 nodošana. [Morkurk un atlīdzības pārbaude](talador-final-step-reward-2026-12-11.md)

### 33729 un 34097 Born to Shred

33729 sāk pie Gazlowe 75941/377222 un 34097 pie Thaelin 75874/377220. Oriģinālie 75721 izvietojumi ir 378790/4235 Horde un 378801/4234 Alliance. Aktīva kvesta 153073 pārbaude un 153074 rada 75942 ar Vehicle 3156. *Electrostatic Distortion* 173000 izveido AreaTrigger 3184, kas darba datos izsauc 173015. *Death from Above* 173021 izsauc 173022. Karte satur 31 tiešu 75948 un sešus papildu izvietotus radījumu tipus ar 75948 ieskaites pāradresāciju.

Abi sākotnējie prototipi pārbaudē `shredder-vehicle-combat-loaded` ielaida īsto spēlētāju 0. sēdvietā un piešķīra 75942. Sākotnējais Electrostatic Distortion katrai frakcijai sakāva vienu īstu 75948 un ieskaitīja to vadītājam. Tālāk nepieciešams pierādīt visas 100 ieskaites no paša prototipa kaujas un kurā brīdī jāparādās oriģinālajai nodošanas kastei. 153149 ir aura, kas izsauc 153150 un aktieri 75968. Vietējos 26972 pretizsaukumos, `spell_area`, `spell_linked_spell` un darba SmartAI rindās neatradās 153149 sākotnējais ierosinātājs. Aktierim 75968 nav statiska izvietojuma. [Prototipa un nodošanas apraksts](https://warcraft.wiki.gg/wiki/Born_to_Shred) · [WoD Talador maršruts](https://www.wow-pro.com/horde-talador-guide-source/)

## Serveru un pagaidu failu pārbaude

Pēc abām darba datu migrācijām autentifikācijas serveris un pasaules serveris sasniedza gatavību un pabeidza darbu ar kodu 0. Atkārtotajās pārbaudēs nav jaunu kanonisko brīdinājumu vai kļūdu. Kanoniskā `Crashes` mape ir tukša, un iepriekšējais 14 337 baitu `DBErrors.log` saglabāts.

Sākotnējā prototipa kaujas pārbaudes procesā nebija ielādēta burvestību bonusa tabula. Izolētā pārbaude beidzās ar `c0000005` funkcijā `SpellMgr::GetSpellBonusData`, kam sekoja tieši četri izolētās MariaDB pārtrauktie savienojumi. Pēc vajadzīgās tabulas ielādes tā pati kauja abām frakcijām tika atkārtota un pabeidzās bez jauniem ierakstiem. Izolētā MariaDB korekti izslēdzās ar kodu 0. Pārbaudes palaidējs ziņoja par četriem sākotnējiem brīdinājumiem. Pārbaudīto testa tēlu priekšmetu, atlīdzību ierakstu un garnizonu atlikums ir nulle.

484 diagnostikas failu kopiju SHA-256 pārbaudītas arhīvā `build-extractors/bin/Release/fixed/2026-12-11-draenor-open-twenty`. Noņemti četri regenerējami testa būvējuma faili, kopā 194 289 909 baiti. Precīzie ceļi un kontrolsummas ir `cleanup.json`. Saglabāti testu avoti, pārbaudes ar atvērtajiem šķēršļiem un WoD katalogu pierādījumi. Kanoniskie servera izpildfaili un konfigurācija pārbaudīti pēc tīrīšanas.
