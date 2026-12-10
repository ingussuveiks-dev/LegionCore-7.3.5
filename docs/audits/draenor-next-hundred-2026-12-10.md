# Nākamie 100 Draenor kvesti

Desmit grupas aptver 100 Draenor kvestus ar minimālo līmeni no 90 līdz 100. Atlasē nav ID no abām iepriekšējām Legion 10 × 10 tabulām. Izmantota kopējā audita atvērto konstatējumu atlase pa zonām un atkārtota tikai lasāma darba MySQL pārbaude.

Katram ID salīdzinātas sākšanas un nodošanas saites ar abu vietējo TrinityCore arhīvu rindām. TDB 735.00 un 12.1.0.26091 atlasītajiem kvestiem satur vienādas 207 sākšanas un nodošanas saites. Skaitlis pie aktiera vai objekta ir tā izvietojumu skaits 1116 kartē. Fāzētām, izsauktām un instancēs esošām lomām vajadzīgs atbilstošais stāsta solis. Mērķu saraksti nolasīti no darba MySQL. Atsevišķās zondes pārbaudīja pieņemšanu, mērķus un atlīdzību.

## 1. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33969 Vile Defilers | 78102 (1 v.) → 78102 (1 v.), 78115 (0 v., bez kvesta karoga) | objekts 228051 × 5 | **Pārbaudīts līdz atlīdzībai.** Pieņemšana un nodošana pie Vindicator Namuun pēc Light’s Rest, 5 kristāli. [Kvesta audits](talador-defiling-crystals-2026-12-10.md) |
| 33972 Vile Defilers | 75249 (1 v.) → 75249 (1 v.), 78066 (0 v., bez kvesta karoga) | objekts 228051 × 5 | **Pārbaudīts līdz atlīdzībai.** Pieņemšana un nodošana pie Mehlar Dawnblade pēc Light’s Rest, 5 kristāli. [Kvesta audits](talador-defiling-crystals-2026-12-10.md) |
| 33785 Karg Unchained | 73097 (0 v.) → 73097 (0 v.), 74238 (1 v., bez kvesta karoga) | NPC 74186 × 25 | Darba datos ir aktiera Karg Bloodfury 74238 vieta, bet parastajai veidnei nav kvesta marķiera. Jāizseko stāstā izsauktais Frostwolf Champion un Karg pēc Iron Wolf kaujas. [Kvesta avots](https://www.wowhead.com/quest%3D33785/karg-unchained) |
| 35176 Keeping it Together | 77209 (0 v.) → 77209 (0 v.), 79243 (1 v., fāzēts), 79328 (0 v., bez kvesta karoga) | NPC 84455 × 1, priekšmets 112730 × 1, kritērijs 41327 × 1 | 77209 ir darba garnizona izvietojumos. Jāpārbauda garnizona fāžu pāreja, būves priekšmets 112730 un kritērijs 41327. |
| 35329 I See Dead People | 81960 (1 v., fāzēts), 82065 (1 v., bez kvesta karoga) → 82100 (0 v.), 82101 (0 v.) | priekšmets 113095 × 1, NPC 82095 × 1 | 82065 ir sākuma aktieris ar sarunas atzīmi. Jāpārbauda 113095 un noslēguma Bryan Finn 82100/82101 pēc ainas. |
| 35339 A Parting Favor | 82065 (1 v., bez kvesta karoga), 82100 (0 v.), 82101 (0 v.), 82329 (1 v., bez kvesta karoga) → 82124 (0 v.), 82126 (1 v., fāzēts) | NPC 82108 × 1, priekšmets 113106 × 6 | Darba attiecībās ir četri Bryan Finn sākuma varianti. Jāizseko atbilstošais ainas stāvoklis, 113106 savākšana un Alice Finn nodošana. |
| 35614 Artificer Romuul | 74741 (3 v., fāzēts) → 74741 (3 v., fāzēts), 82479 (0 v., bez kvesta karoga) | Saruna vai stāsta notikums | 74741 ir darba pasaules fāzēs 4998 un 4996. Jāpārbauda pareizā Romuul fāze un sekotāja saņemšana. |
| 35617 Fiona | 76204 (1 v., fāzēts) → 76204 (1 v., fāzēts), 82481 (0 v., bez kvesta karoga) | Saruna vai stāsta notikums | 76204 ir pasaules fāzē 2570, un 82481 atrodas garnizonā 1331 kartē. Jāpārbauda maršruts pēc 34997 un sekotāja atlīdzība. |
| 35631 Rulkan | 75884 (2 v.) → 75884 (2 v.), 82495 (0 v., bez kvesta karoga) | Saruna vai stāsta notikums | Ir divi 75884 pasaules izvietojumi, no kuriem viens ir fāzēts. Jāpārbauda piedāvājums pēc 33082 un sekotāja saņemšana. |
| 34124 The Battle of Thunder Pass | 76487 (1 v.) → 76484 (0 v.), 77485 (1 v.), 88120 (0 v., bez kvesta karoga) | NPC 76491 × 1, saruna 76484 × 1 | Darba datos ir Lokra un divas novietotas Durotan veidnes. Jāizspēlē pagaidu norises 88120 saite, 76491 un saruna 76484. |

## 2. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33871 Seek Out the Seer | 79724 (0 v.) → 76665 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 33874 Aruumel's Rest | 76665 (1 v.) → 76665 (1 v.) | NPC 76824 × 1 | Jāizseko mērķa darbība 76824. |
| 33882 Just Peachicky | 76826 (1 v.) → 76826 (1 v.) | NPC 76922 × 7 | Jāizseko mērķa darbība 76922. |
| 34013 Never Forget | 78083 (1 v.) → 78083 (1 v.) | priekšmets 108896 × 1, priekšmets 108897 × 1, priekšmets 109622 × 1 | Jāizseko priekšmeta avots 108896, 108897, 109622. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. Darba pieņemšanas nosacījumi 8/34240, 8/34242. |
| 34403 Arcane Essence | 78513 (0 v.) → 78513 (0 v.) | priekšmets 110390 × 6 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34406 Caught In The Chaos | 78513 (0 v.) → 78513 (0 v.) | NPC 78442 × 8 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34415 An'dure The Giant | 78513 (0 v.) → 78513 (0 v.) | priekšmets 110418 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34448 Kaelynara Sunchaser | 78513 (0 v.) → 78538 (1 v.) | NPC 78501 × 1, NPC 78703 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34721 Seek Out the Seer | 79724 (0 v.) → 76665 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34761 Clear! | 79901 (0 v.) → 79901 (0 v.) | priekšmets 111637 × 6 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |

## 3. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33706 Laying Dionor to Rest | 82302 (1 v.) → 82302 (1 v.) | NPC 82384 × 1 | Jāizseko mērķa darbība 82384. |
| 35247 Zero Xuks Given | 84748 (1 v., fāzēts) → 85980 (0 v.) | NPC 84748 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35262 Service of Rangari Kaalya | 81772 (1 v., fāzēts) → 78052 (0 v., bez kvesta karoga), 80987 (3 v., fāzēts), 81772 (1 v., fāzēts) | Saruna vai stāsta notikums | Darba papildu saites creature_questender 80987, creature_questender 81772. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda kvesta karogs stāsta posmā. |
| 36432 Seeking the Scout | 75146 (3 v., fāzēts) → 85426 (1 v.), 85432 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36436 Plant Pruning | 85426 (1 v.) → 85432 (0 v.) | NPC 81721 × 12 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36437 Ambassador to the Ancient | 85426 (1 v.) → 85432 (0 v.) | NPC 81723 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36439 Shredder vs. Saberon | 85432 (0 v.) → 85431 (0 v.) | NPC 82369 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36440 Saberon Population Reduction | 85431 (0 v.) → 85436 (0 v.) | NPC 81738 × 10 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36441 Reclaiming Property | 234474 (2 v., objekts) → 85431 (0 v.), 85436 (0 v.) | priekšmets 115442 × 8 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 36442 Taking the Death Bloom | 85436 (0 v.) → 82302 (1 v.) | priekšmets 113187 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |

## 4. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 34898 Ikky | 85320 (0 v.) → 85320 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35322 I See Dead People | 81961 (1 v., fāzēts) → 82100 (0 v.), 82101 (0 v.) | priekšmets 113095 × 1, NPC 82095 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 35482 Admiral Taylor | 82278 (1 v., fāzēts), 82293 (0 v.) → 82375 (0 v.) | NPC 82379 × 1, NPC 82314 × 1, NPC 82320 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35669 Wanted: Keeho's Severed Paw | 233099 (0 v., objekts) → 81920 (1 v.) | priekšmets 113292 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 35670 Wanted: Spineslicer's Husk | 233099 (0 v., objekts) → 82622 (1 v.) | priekšmets 113293 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 35672 Wanted: Venombarb | 233099 (0 v., objekts) → 82612 (1 v.) | NPC 82646 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35674 Wanted: Keeho's Severed Paw | 233100 (0 v., objekts) → 81929 (1 v.) | priekšmets 113292 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 35675 Wanted: Spineslicer's Husk | 233100 (0 v., objekts) → 82664 (1 v.) | priekšmets 113293 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 35676 Wanted: Venombarb | 233100 (0 v., objekts) → 82669 (1 v.) | NPC 82646 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35697 Peace Offering | 82691 (0 v.) → 83463 (1 v.) | NPC 82699 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |

## 5. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35156 Removing the Paper Trail | 231901 (1 v., objekts) → 81361 (1 v.) | objekts 231806 × 8 | **Pārbaudīts līdz atlīdzībai.** Ogre Scrolls, astoņas kastes un atlīdzība pie Dalgorsh. [Kvesta audits](nagrand-paper-trail-2026-12-10.md) |
| 34770 The Honor of a Blademaster | 81790 (0 v.) → 81790 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35101 Terror of Nagrand | 81195 (0 v.) → 81193 (1 v.) | priekšmets 112620 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 37981 The World Famous Ring of Blood! | Jāizseko saite → 84783 (1 v.) | NPC 85375 × 1, NPC 85376 × 1, NPC 85377 × 1, NPC 85380 × 1, NPC 85373 × 1 | Jāizseko mērķa darbība 85375, 85376, 85377, 85380, 85373. |
| 34271 The Fate of Gordawg | 81953 (1 v., fāzēts) → 80595 (1 v.) | priekšmets 113077 × 1 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Darba pieņemšanas nosacījumi 8/35144, 8/35145. |
| 34512 Declawing The Competition | 79310 (1 v.) → 79310 (1 v.) | priekšmets 110714 × 10 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34593 Obtaining Ogre Offensive Orders | 79282 (1 v.) → 81144 (1 v.) | priekšmets 111065 × 1, priekšmets 111066 × 1 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34597 Removing the Paper Trail | 231901 (1 v., objekts) → 81144 (1 v.) | objekts 231806 × 8 | **Pārbaudīts līdz atlīdzībai.** Ogre Scrolls, astoņas kastes un atlīdzība pie Rangari Mirana. [Kvesta audits](nagrand-paper-trail-2026-12-10.md) |
| 34678 Up and Running | 79576 (1 v.) → 79674 (1 v.) | priekšmets 112963 × 1, priekšmets 112957 × 1, priekšmets 112962 × 1 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34719 ... and My Hammer | 79743 (1 v.) → 79743 (1 v.) | priekšmets 111577 × 1 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |

## 6. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 37563 The Frostwolves Stand Ready | 76730 (0 v.), 88147 (0 v.) → 76730 (0 v.), 88147 (0 v.) | NPC 89096 × 1 | Jāizseko mērķa darbība 89096. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 33483 Mulverick's Plight | 72890 (1 v.) → 72890 (1 v.), 79047 (0 v.) | priekšmets 107075 × 1, priekšmets 107066 × 2, objekts 225826 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta slēdzene un lietošana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 33484 The Slavemaster's Demise | 79047 (0 v.) → 78222 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 33784 Gormaul Tower | 76557 (0 v.) → 73886 (0 v., bez kvesta karoga), 76240 (2 v., fāzēts) | NPC 76183 × 1, NPC 78969 × 1, NPC 78970 × 1, NPC 76208 × 1, kritērijs 35755 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda kvesta karogs stāsta posmā. Darba pieņemšanas nosacījumi 8/33816, 8/34380. |
| 33898 Slaying Slavers | 76662 (0 v.) → 76662 (0 v.) | NPC 72833 × 12 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34070 At the End of Your Rope | 77210 (1 v.) → 77210 (1 v.) | NPC 77111 × 5 | Jāizseko mērķa darbība 77111. Darba pieņemšanas nosacījumi 8/34067, 8/34069, 8/34093, 8/34264. |
| 34102 The Mark of Defiance | 227806 (0 v., objekts) → 77210 (1 v.) | NPC 77427 × 6 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34209 Vouchsafe Our Arrival | 79252 (0 v.) → 72814 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34227 What Must Be Done | 72837 (0 v.) → 72874 (0 v.) | objekts 228029 × 1, NPC 89137 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda objekta slēdzene un lietošana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 34228 A Clew of Worms | 72836 (0 v.) → 72837 (0 v.) | NPC 73227 × 15 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |

## 7. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33331 Captured Critters | 77270 (0 v.) → Jāizseko saite | NPC 73973 × 5 | Jāizseko mērķa darbība 73973. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 33419 A Matter of Life and Death | 70902 (0 v.) → 70902 (0 v.) | NPC 78890 × 1, NPC 78889 × 1, NPC 78891 × 1 | Jāizseko mērķa darbība 78890, 78889, 78891. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 33112 Ominous Portents | 77184 (1 v.) → 77184 (1 v.) | NPC 72907 × 1 | Jāizseko mērķa darbība 72907. |
| 33135 Cleaning Up Gul'var | 77417 (1 v.) → 72637 (0 v.) | NPC 77518 × 20 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 33256 The Defense of Karabor | 72413 (1 v., fāzēts) → 73395 (5 v., fāzēts), 80568 (0 v.) | NPC 73772 × 1 | Jāizseko mērķa darbība 73772. |
| 33269 Cleaning Up Gul'var | 72637 (0 v.) → 72637 (0 v.) | NPC 77518 × 20 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34806 Prune the Podlings | 74547 (0 v.) → Jāizseko saite | NPC 72829 × 15 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34897 Rangari Roundup | 80378 (0 v.) → 73425 (1 v.) | NPC 80387 × 5 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35625 Shelly Hamby | 76748 (1 v., fāzēts) → 76748 (1 v., fāzēts), 82487 (0 v., bez kvesta karoga) | Saruna vai stāsta notikums | Darba papildu saites creature_questender 76748. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda kvesta karogs stāsta posmā. |
| 37322 The Prophet's Final Message | Jāizseko saite → 237790 (0 v., objekts) | priekšmets 119208 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |

## 8. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 38578 A Message of Terrible Import | 90584 (0 v.) → 90644 (0 v.) | NPC 90612 × 1, NPC 90644 × 1 | Jāizseko mērķa darbība 90612, 90644. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 37891 Assault on Ironhold Harbor | Jāizseko saite → 90309 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 37940 Assault on Ironhold Harbor | Jāizseko saite → 90481 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 37968 Assault on the Temple of Sha'naar | Jāizseko saite → 90309 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 38044 Bleeding the Bleeding Hollow | Jāizseko saite → 90481 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 38045 Bleeding the Bleeding Hollow | Jāizseko saite → 90309 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 38046 Battle At The Iron Front | Jāizseko saite → 90309 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 38047 Battle At The Iron Front | Jāizseko saite → 90481 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 38250 Assault on the Ruins of Kra'nak | Jāizseko saite → 90309 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 38252 Assault on the Ruins of Kra'nak | Jāizseko saite → 90481 (0 v.) | NPC 98104 × 1 | Jāizseko mērķa darbība 98104. Jāizseko faktiska piedāvājuma aktivizēšana. |

## 9. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 39565 Rumble in the Jungle | Jāizseko saite → 92805 (0 v.) | NPC 92766 × 1, NPC 92817 × 1, NPC 92819 × 1 | TDB papildu saites creature_queststarter 92805. Jāizseko mērķa darbība 92766, 92817, 92819. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 39509 Bloodied Blades of Zeth'Gol | 96014 (0 v.) → 96014 (0 v.) | priekšmets 128428 × 25 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39510 A Little Wetwork | 96014 (0 v.) → 96014 (0 v.) | priekšmets 128429 × 15 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39511 Blood of Fallen Brothers | 96014 (0 v.) → 96014 (0 v.) | priekšmets 128431 × 20 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39512 Secrets of the Shadow Council | 96014 (0 v.) → 96014 (0 v.) | priekšmets 128432 × 20 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39513 Disarming Sha'naar | 96014 (0 v.) → 96014 (0 v.) | priekšmets 128433 × 8 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 39514 Harnessing Their Power | 96014 (0 v.) → 96014 (0 v.) | priekšmets 128434 × 1 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39567 Bloodied Blades of Zeth'Gol | 90974 (0 v.) → 90974 (0 v.) | priekšmets 128428 × 25 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39568 A Little Wetwork | 90974 (0 v.) → 90974 (0 v.) | priekšmets 128429 × 15 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39569 Breaking Their Fel Bonds | 90974 (0 v.) → 90974 (0 v.) | priekšmets 128431 × 20 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |

## 10. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 34216 Safe Passage | 72814 (0 v.) → 72837 (0 v.) | NPC 72835 × 1 | Jāizseko mērķa darbība 72835. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36438 Beatface vs. Boulder | 85432 (0 v.) → 85431 (0 v.) | NPC 82368 × 1 | Jāizseko mērķa darbība 82368. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 33662 Beatface vs. Boulder | 85089 (1 v.) → 82222 (1 v.) | NPC 82368 × 1 | Jāizseko mērķa darbība 82368. |
| 34229 The Sleeper Has Awakened | 72837 (0 v.) → 72837 (0 v.) | NPC 70844 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34230 Eye Need That | 72874 (0 v.) → 72874 (0 v.) | priekšmets 109700 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34277 Stop the Flow | 72836 (0 v.) → 72836 (0 v.) | NPC 73372 × 7 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34278 Desecration of the Dead | 72837 (0 v.) → 72837 (0 v.) | NPC 73320 × 15 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34280 All is Revealed | 72874 (0 v.) → 72874 (0 v.) | NPC 73832 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 34291 Have a Heart | 72874 (0 v.) → 73480 (0 v.) | priekšmets 110150 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 34292 Eliminate the Shadow Council | 72836 (0 v.) → 72836 (0 v.) | NPC 73899 × 12 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |

## Darba serveri un pierādījumi

Darba izlaidumā ir 65d9f13c8 un 2759aa239. Abos darba kontrolstartos bnetserver un worldserver sasniedza gatavību un noslēdzās ar kodu 0. Avāriju mapē bija 0 failu, un DBErrors.log saglabāja 14 337 baitus bez jauniem ierakstiem. Testa datubāzē noņemti divi priekšmeti un četri atlīdzību ieraksti. Izolētā MariaDB noslēdzās ar kodu 0.

Arhīvā fixed/2026-12-10-draenor-next-hundred/ saglabātas 155 diagnostikas kopijas ar pārbaudītu SHA-256. Manifesta SHA-256 ir 5FC29FECE40C0E5481694CFE41F66E0B94C1B3F100E00B461DCE0C62567B8EB1. Izdzēsti 12 pagaidu būves un aizstātas atkopšanas kopijas faili, atbrīvojot 1 192 030 441 baitu. Dzēšanas manifesta SHA-256 ir 1F93FFBD6A846FE37993D05275A16E989D44C7B20EF73C18FF3AA9BEB6F0D42A. Saglabāta tūlītējā atkopšanas kopija pirms Nagrand labojuma. Pēc tīrīšanas pārbaudītas darba bināro failu, bibliotēku un konfigurāciju kontrolsummas.
