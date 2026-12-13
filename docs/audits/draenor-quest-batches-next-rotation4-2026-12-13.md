# Draenor 90.–100. līmeņa kvesti — ceturtā 10×10 pārbaudes kārta

Pārskatīti 100 kvesti desmit grupās. Pēc turpinājuma līdz atlīdzībai serverī apstiprināti **78 kvesti**. **22** vēl gaida atlīdzības pārbaudi. Lunarfall izvēles lidojumi atzīmēti pie attiecīgajiem kvestiem. [Jaunākais turpinājuma audits](draenor-open50-five-batches-2026-12-13.md) · [52 atvērto kvestu turpinājums](draenor-open52-followup-2026-12-13.md) · [75 atvērto kvestu turpinājums](draenor-open75-followup-2026-12-13.md) · [Iepriekšējā 10×10 kārta](draenor-quest-batches-next-rotation3-2026-12-12.md)

Atlasē ir 7 kvesti ārpus iepriekšējo partiju tabulām un agrāk statiski apskatīti maršruti bez atrastas pilnas atlīdzības pārbaudes. Izmantota darba MySQL datubāze un Legion klienta būves 26972 dati. Ar TDB 735.00 un 12.1 arhīviem sakrita 186 un 186 sākuma un nodošanas saites. Iepriekšējo kvestu stāvoklis zondē sagatavots pēc darba priekšnoteikumiem. Klienta attēlojums un faktiskā pārvietošanās paliek atsevišķa pārbaude.

## 1. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 33944 | And the Elekk Too?! | obj. 226987 → 76826 | priekšmets 108747 × 1 | **Līdz atlīdzībai.** Abas frakcijas. 226987/124099 pieņemšana izsniedza 108747, atlīdzība pie 76826/331617. |
| 34090 | Thaelin's Quick Fix | 75874 → 75874 | NPC 75894 × 1, NPC 75895 × 1, NPC 75892 × 1 | **Līdz atlīdzībai.** Alliance. Pēc SmartAI saišu labojuma katrs lādiņš ieskaitīja savu mērķi un Thaelin izsniedza atlīdzību. [Labojums](talador-thaelin-explosive-targets-2026-12-13.md) |
| 34154 | Destination: Unknown | 77582 → 79434 | NPC 77579 × 1, NPC 79171 × 1, NPC 79173 × 1 | **Atvērts.** Pēc 34157 paredzēti abi īstie Demonic Gateway. 227675/124131 izpilda 160035 → 159326 uz 1268 pie (404.814, 505.161, 243.199). 230146/105136 izpilda 160036 → 159720 atpakaļ uz 1116 pie (1452.82, 3158.04, 101.967). Jāatrod Mongrethod 77579 sākotnējais izsaukums un jāapstiprina spēlētāja pāreja ar 1295 ainu abos virzienos. [WoD maršruts](https://www.wow-pro.com/alliance-talador-source-code/) |
| 34564 | Destination: Unknown | 77582 → 79434 | NPC 79171 × 1, NPC 77579 × 1, NPC 79173 × 1 | **Atvērts.** Horde variantam tie paši divi vārti un pārejas 160035/160036. Mapē 1268 izvietoti Gul’dan 78366 un Teron’gor 76759, bet 77579 ir kaujas SmartAI bez sākotnējās publikācijas. Vēl jāpārbauda portāli, nāve, 176096 un Tuulani atlīdzība. [Horde ainas secība](https://warcraft.wiki.gg/wiki/Destination%3A_Unknown_%28Horde%29) |
| 34634 | Creating the Ink | 79393 → 79393, 80193 | priekšmets 111322 × 30 | **Līdz atlīdzībai.** Horde. Savākti 30 priekšmeti 111322 no darba laupījuma un nodoti Magister Krelas pēc 34814. [Horde Talador ceļvedis](https://www.wow-pro.com/horde-talador-guide-source/) |
| 34706 | Come Together | 77580 → 79612 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Horde sākums pie Liadrin 77580 un atlīdzība pie Durotan 79612. [Horde Talador ceļvedis](https://www.wow-pro.com/horde-talador-guide-source/) |
| 34874 | Next Steps | 79393 → 80965 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Pēc 34634, 34635 un 34636 pārbaudīta Krelas pieņemšana un 80965 atlīdzība. Pārvietošanās līdz nodevējam pārbaudē veikta servera pusē. [Horde Talador ceļvedis](https://www.wow-pro.com/horde-talador-guide-source/) |
| 34879 | Dropping In | 80396 → 80390 | NPC 80399 × 3, NPC 80413 × 1, NPC 80418 × 1 | **Atvērts.** Mērķim jāatrod īstā mijiedarbība, ainas ieskaite vai izsauktais aktieris. 26972 ieskaites burvestības 162384 → 80413, 162394 → 80418, 162792 → 80418. Jāizpilda SmartAI ieskaites rindas 80396/0, 80396/1, 80396/2, 80607/0, 80607/1, 80607/2 un citas. |
| 34913 | Dropping In | 80607 → 80608 | NPC 80399 × 3, NPC 80612 × 1, NPC 80418 × 1 | **Atvērts.** Mērķim jāatrod īstā mijiedarbība, ainas ieskaite vai izsauktais aktieris. 26972 ieskaites burvestības 162394 → 80418, 162791 → 80612, 162792 → 80418. Jāizpilda SmartAI ieskaites rindas 80396/0, 80396/1, 80396/2, 80607/0, 80607/1, 80607/2 un citas. |
| 34947 | Shredder Manual | 75874 → obj. 225726 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Thaelin pēc 34090, atlīdzība pie 225726 un turpinājums 34091. [Frakciju labojums](shredder-manual-factions-2026-12-13.md) |

## 2. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 34948 | Shredder Manual | 75924 → obj. 225726 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Gazlowe pēc 33721, atlīdzība pie 225726 un turpinājums 33720. [Frakciju labojums](shredder-manual-factions-2026-12-13.md) |
| 35226 | Old Friends, New Enemies | 75806 → 75958 | NPC 81733 × 1, NPC 81704 × 1, NPC 81699 × 1 | **Atvērts.** Mērķim jāatrod īstā mijiedarbība, ainas ieskaite vai izsauktais aktieris. 26972 ieskaites burvestības 164522 → 81733, 164517 → 81699. Jāizpilda SmartAI ieskaites rindas 8173300/0, 8169801/0, 8169800/7. |
| 35554 | News from Spires of Arak | 79618 → 81492 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Iepriekš apstiprināta Icia pieņemšana un atlīdzība pie Bodrick 81492/351725 Lunarfall 1158. [Iepriekšējās pārbaudes rezultāts](draenor-news-from-spires-factions-2026-12-11.md) |
| 36353 | For Old Times' Sake | 85080 → 85080 | Bez skaitāma mērķa | **Atvērts.** Jāsasaista sākuma aktiera 85080 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 85080 izsaukšana ar kvestu. |
| 36518 | The True Path | 79978 → 79978 | Bez skaitāma mērķa | **Atvērts.** Jāsasaista sākuma aktiera 79978 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 79978 izsaukšana ar kvestu. |
| 36519 | The True Path | 79979 → 79979 | Bez skaitāma mērķa | **Atvērts.** Jāsasaista sākuma aktiera 79979 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 79979 izsaukšana ar kvestu. |
| 36522 | Solidarity in Death | 85777 → 85777 | Bez skaitāma mērķa | **Atvērts.** Jāsasaista sākuma aktiera 85777 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 85777 izsaukšana ar kvestu. |
| 39570 | Secrets of the Shadow Council | 90974 → 90974 | priekšmets 128432 × 20 | **Līdz atlīdzībai.** Alliance dienas kvests. Pēc eļļas atlīdzības 37891 un pareizajā rotācijas dienā Krethos 90974/299512 Tanaan kartē 1464, 20 priekšmeti no oriģinālajām radībām un dienas atlīdzība vienreiz. |
| 39571 | Disarming Sha'naar | 90974 → 90974 | priekšmets 128433 × 8 | **Līdz atlīdzībai.** Alliance dienas kvests. Pareizajā rotācijas dienā pēc 37891 pieņemts pie Krethos 90974/299512, savākti astoņi 128433 no oriģinālajiem 243794 ar slēdzeni 1691 un saņemta dienas atlīdzība vienreiz. |
| 39573 | Harnessing Their Power | 90974 → 90974 | priekšmets 128434 × 1 | **Līdz atlīdzībai.** Alliance dienas kvests. Pēc eļļas atlīdzības 37891 un pareizajā rotācijas dienā Krethos 90974/299512 Tanaan kartē 1464, 128434 no 90585, dienas atlīdzība vienreiz. |

## 3. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 33078 | The Dark that Blinds Us | 74121 → 74121 | NPC 73473 × 1, NPC 75106 × 1, NPC 75108 × 1, NPC 75107 × 1 | **Līdz atlīdzībai.** Alliance. Heidii 74121/313706 piedāvājums, četri oriģinālie 224705/119304, 224706/119337, 224707/119306 un 224708/119325 akmeņi un viena atlīdzība pie Heidii. |
| 33111 | Bounty: Twisted Ancient | obj. 232397, obj. 232400 → 77209 | priekšmets 112334 × 1 | **Līdz atlīdzībai.** Alliance. Lunarfall dēlis 232397/131952, 112334 no Twisted Ancient 72785/307693 un atlīdzība pie Baros 77209/351727. |
| 33788 | Cooking With Unstable Herbs | 76204 → 76204 | NPC 76256 × 1, NPC 76995 × 1, saruna 80862 × 1, NPC 76265 × 5 | **Līdz atlīdzībai.** Alliance. Pēc 33787/33808 Fiona 76204/314581 pieņēma kvestu un ar 16242/0 izsauca personīgo 76265. Oriģinālie trauki deva piecas ieskaites secībā 225941, 226002, 225941, 225942, 225943. Pēc īstā eliksīra ieskaites Gidwin 80862/314583 klikšķis pabeidza kvestu, un Fiona deva atlīdzību. Agrīnā zondē starp atkārtotajiem klikšķiem vajadzēja atjaunināt spēles pulksteni. [Sastāvdaļas un eliksīra lietošana](https://www.wow-pro.com/alliance-shadowmoon-valley-draenor-source-code/) |
| 33813 | In Need of a Hero | 71502 → 71502 | NPC 80187 × 1, NPC 76345 × 1, NPC 80186 × 1 | **Līdz atlīdzībai.** Alliance. Iepriekš 33070 pārbaudē pieņemts 33813, savākts 111908, nodzēstas visas trīs ugunis un no 33813 nodošanas saņemta 71502 ieskaite. [Iepriekšējā pārbaude](draenor-open61-followup-2026-12-12.md) |
| 33814 | Fast Expansion | 81152, 81153 → 77209, 88223 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Lunarfall 1158 pārbaudīts 81152/351734 piedāvājums un 77209/351727 atlīdzība ar sagatavotu 33076/33081 vēsturi. |
| 33833 | Wanted: Kuu'rat's Tusks | obj. 237016 → 76447 | priekšmets 108481 × 1 | **Līdz atlīdzībai.** Alliance. Sākums pie 237016/118716, 108481 no Kuu’rat 75484, atlīdzība pie 76447/314148. |
| 33834 | Wanted: Kliaa's Stinger | obj. 237021 → 81292 | priekšmets 108484 × 1 | **Līdz atlīdzībai.** Alliance. Sākums pie 237021/118308, 108484 no Kliaa 76438, atlīdzība pie 81292/310150. |
| 33836 | Wanted: Maa'run's Hoof | obj. 232405 → 82227 | priekšmets 108490 × 1 | **Līdz atlīdzībai.** Alliance. Sākums pie 232405/119127, 108490 no Maa’run 76442, atlīdzība pie 82227/312108. |
| 34575 | Step Three: Prophet! | — → 79206 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Automātiskais piedāvājums 7760 un atlīdzība pie Velen 79206/351586. |
| 34676 | The Critical Path | obj. 232397, obj. 232400 → 79133 | NPC 81488 × 1 | **Līdz atlīdzībai.** Alliance. No Lunarfall 1158 dēļa 232397/131952 līdz 79133/377171 atlīdzībai ar servera kartes kontrolpunktu. Dungar izvēles lidojumam 164244 sākas, ja zondē tieši sagatavo 16597 izvēlni, bet parastā saruna opciju neatver. Pat pēc starta gatavam kvestam 81488 palika 0. |

## 4. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 34997 | Slumberbloom | 80707 → — | NPC 80720 × 8 | **Līdz atlīdzībai.** Alliance. Astoņas 80642 ieskaites ar 112332 un 163085. Atlīdzība no kvesta žurnāla. |
| 35006 | Poison Paralysis | 76204 → 76204 | NPC 80894 × 1, NPC 80903 × 1, NPC 80906 × 1 | **Līdz atlīdzībai.** Alliance. Pēc sagatavota 33788 Fiona 76204/314581 pieņēma kvestu. Trīs oriģinālie 163531 klikšķi uz 80894/354287, 80903/354375 un 80906/354395 deva pa vienai ieskaitei. Fiona izmaksāja atlīdzību. |
| 35032 | Into Anguish | 77282 → 77282 | NPC 80741 × 1, NPC 80742 × 1, NPC 80743 × 1, NPC 80873 × 1 | **Līdz atlīdzībai.** Alliance. Pēc 34043 Akama 77282/356978 piedāvājums, oriģinālie trīs Mark klikšķi 163144/163163/163346 un priekšmeta 112386 lietošanas pakete izpildīja ceturto mērķi ar 163381 → 163516. Serverī pārbaudīts durvju 231726/132931 atvērtais stāvoklis un Akama atlīdzība. Klienta pāriešana pa durvīm vēl jāpārbauda. [Kvesta secība](https://warcraft.wiki.gg/wiki/Into_Anguish) |
| 35459 | The Southern Wilds | obj. 232397, obj. 232400 → 76200 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Pārbaudīta pieņemšana no 232397/131952 Lunarfall 1158 un atlīdzība pie 76200/312116 kartē 1116 atsevišķā servera kontrolpunktā. |
| 32791 | Let the Hunt Begin! | 70909 → 70878, 74000 | NPC 71846 × 1, NPC 71765 × 1, NPC 70909 × 1, NPC 70878 × 1 | **Atvērts.** Mērķim jāatrod īstā mijiedarbība, ainas ieskaite vai izsauktais aktieris. Jāizpilda SmartAI ieskaites rindas 7087802/1, 7087802/5, 7087801/6, 7087800/0. |
| 32796 | To the Garrison | 70941 → 74163 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Ga'nar 70941/338287 pēc 32795 un atlīdzība pie Durotan 74163/338288 Frostwall kartē. |
| 32994 | Enfilade | 73097 → 73097 | objekts 222870 × 5 | **Līdz atlīdzībai.** Horde. Pēc 33785/33826 un sagatavotiem 32993 mērķiem 32993 atlīdzība palaida 146777 → 146766 un personīgo 73097. Pieci 222870 klikšķi (124757, 124763, 125270, 125281, 125283) ieskaitījās secīgi un 73097 deva atlīdzību. |
| 33010 | The Iron Wolf | 74163 → 76720 | NPC 74225 × 1 | **Līdz atlīdzībai.** Horde. Durotan pēc 37291, pavadoņa pēdējais sitiens 74225/348809 un atlīdzība pie 76720/348835. |
| 33493 | Return to the Pack | 72940 → 74163 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Pieņemšana no 72940/1000013 pēc 33828 un atlīdzība pie Durotan 74163/338288 Frostwall kartē. |
| 33657 | Moving In | 75188 → 70860 | NPC 75560 × 1 | **Līdz atlīdzībai.** Horde. Pēc labojuma tuvuma objekts 231004 izsauca Durotan arī pēc 33527 atlīdzības. Oriģinālais Howler klikšķis, uzkāpšana, 75560 ieskaite, maršruts, izkāpšana un 70860 atlīdzība pārbaudīti serverī. [Labojums un diagnostika](frostfire-moving-in-durotan-2026-12-13.md) |

## 5. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 33868 | The Home of the Frostwolves | — → 76411 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Automātiskais piedāvājums 7765 un atlīdzība pie Drek’Thar 76411/344671. |
| 33918 | Wanted: Grondo's Bounty | obj. 232416, obj. 233291, obj. 237022 → 78487 | NPC 76848 × 1 | **Līdz atlīdzībai.** Horde. Frostwall dēlis 233291/129543, Grondo 76848/334614 pavadoņa pēdējais sitiens un atlīdzība pie 78487/344921. |
| 33919 | Wanted: Gutsmash the Destroyer | obj. 226961 → 76746 | NPC 76846 × 1 | **Līdz atlīdzībai.** Horde. Pieņemšana no 226961/125794, pavadoņa pēdējais sitiens Gutsmash 76846/336606 un atlīdzība pie 76746/346086 ar 33657 vēsturi. |
| 34067 | A Collection of Coils | 109121 → 77210 | priekšmets 109055 × 5 | **Līdz atlīdzībai.** Horde. 109121 no 77106/333340 sāka kvestu. Oriģinālie laupījuma avoti deva piecus 109055, atlīdzība pie 77210/333405. |
| 34073 | Burn Them Down | 77210 → 77210 | NPC 77539 × 1, NPC 77702 × 1, NPC 77703 × 1 | **Līdz atlīdzībai.** Horde. 109164 ieskaitīja visus trīs būrus un Scout Ruk’Gan izsniedza atlīdzību. Būru attēlojums jāpārbauda klientā. [Labojums](frostfire-incubator-tarbomb-2026-12-13.md) |
| 34293 | Eliminate the Shadow Council | 73480 → 72836 | NPC 73899 × 12 | **Atvērts.** Jāsasaista sākuma aktiera 73480 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 72836 izsaukšana ar kvestu. |
| 34380 | Rally the Frostwolves | 70860 → 76557 | saruna 78971 × 1 | **Līdz atlīdzībai.** Horde. Pēc 34379 Durotan 70860/345437 piedāvāja kvestu, Draka 78971/345502 klikšķis 157965 ieskaitījās, un 74808/336475 izsauca personīgo nodevēju 76557 ar 154500. Atlīdzība pārbaudīta pie 76557. [Kvesta norise](https://warcraft.wiki.gg/wiki/Rally_the_Frostwolves) |
| 34733 | Services of Dagg | 79492 → 79492, 79607 | Bez skaitāma mērķa | **Atvērts.** Jāsasaista sākuma aktiera 79492 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 79492, 79607 izsaukšana ar kvestu. |
| 34960 | The Land Provides | obj. 231100 → 78466 | priekšmets 112266 × 30 | **Līdz atlīdzībai.** Horde. Atjaunota savākšana no oriģinālajiem Icevine augiem un pārbaudīta atlīdzība pie Gazlowe 78466/344774. [Mērķa un laupījuma labojums](icevine-frozen-plant-matter-2026-12-13.md) |
| 35883 | The Fists of Vaandaam | — → 79337 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Vaandaam 79337/343633 pēc 34703 piedāvāja kvestu un piešķīra sekotāju. [Labojums un video](gorgrond-vaandaam-recruitment-2026-12-13.md) |

## 6. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 33660 | The Sacking of the Saberon | obj. 234474 → 82222, 82225 | priekšmets 115442 × 8 | **Līdz atlīdzībai.** Horde. Pie 234474/117891 sāka kvestu, no slēgtajām 232311 glabātavām savāca astoņus 115442 un nodeva pie Rakthoth 82222/1000018. |
| 34699 | Getting Gladiators | 79322 → 77014 | objekts 233308 × 1, objekts 233317 × 1, objekts 233284 × 1 | **Līdz atlīdzībai.** Alliance, Horde. Oriģinālie trīs slēdzeņu 43 objekti ar 6478 dod mērķus. Pārbaudīti gan Akaani Alliance, gan Horde priekšnoteikumi un atlīdzība pie Bruto. Atbrīvoto aktieru ainas paliek klienta pārbaude. [Kvesta norise](https://www.wowhead.com/quest%3D34699/getting-gladiators) |
| 34867 | The Secrets of Gorgrond | 76484 → 74594 | Bez skaitāma mērķa | **Atvērts.** Sākuma aktiera 76484 abi izvietojumi 348987 un 349040 ir kartē 1203. Durotan 74594/369393 ir kartē 1116. Vēl jāpārbauda sasniedzamība pēc 34124 un faktiskā kartes pāreja. |
| 35021 | Mysterious Pod | 112378 → 80757 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Sarkanais priekšmets 112378 no 80714/300912, atlīdzība pie Grulkor 80757/11752505 fāzē 3912. [Abu frakciju laupījuma labojums](gorgrond-pod-factions-2026-12-13.md) |
| 35036 | Is This One of Yours? | 83569 → 84743 | NPC 83569 × 1 | **Līdz atlīdzībai.** Horde. 81674/343643 tuvums izsauca 83569. Saruna 16988 ieskaitījās ar 167575 un kvests nodots pie Bony Xuk 84743/343652. |
| 35041 | Xuk It! | 84743 → 80856 | NPC 81646 × 1, NPC 81647 × 1, NPC 81648 × 1, priekšmets 114963 × 1, NPC 88151 × 1, NPC 86022 × 1 | **Atvērts.** Mērķim jāatrod īstā mijiedarbība, ainas ieskaite vai izsauktais aktieris. 26972 ieskaites burvestības 171988 → 86022, 164361 → 88151. Jāizpilda SmartAI ieskaites rindas 8149300/0, 8160700/0, 8160800/0, 11496300/1. |
| 35218 | Iron Horde Orders | 80856 → obj. 233391 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Abas frakcijas. Rexxar 80856 pieejams fāzē 3856 pēc 36508 vai fāzē 3866 pēc 35036. Pēc sagatavota 35037 un 35934 stāvokļa oriģinālais objekts 233391/117684 izmaksāja atlīdzību vienreiz. |
| 35536 | Secrets of the Botani | 82274 → 82228 | Bez skaitāma mērķa | **Atvērts.** 36482 īstā pieņemšana uzlika 170816, kuras efekts 428 atsaucas uz 165496. Tas izsauc 82274 ar īpašībām 3224 un izmanto esošu burvestības galamērķi (mērķa tips 142). Darba DB nav noteiktas mērķa koordinātas, un pārbaudītajā punktā spēlētājam piesaistītais 82274 neparādījās. [Kvesta gaita](https://warcraft.wiki.gg/wiki/Secrets_of_the_Botani) |
| 35557 | The Secrets of Gorgrond | obj. 232416, obj. 233291, obj. 237022 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Pārbaudīta pieņemšana no 233291/129543 Frostwall 1152 un atlīdzība pie Durotan 74594/369393 kartē 1116 atsevišķā servera kontrolpunktā. |
| 35642 | Mysterious Pod | 113260 → 82476 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Priekšmets `113260` no `80714/300912` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |

## 7. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 35807 | Trophy of Glory: Erosian | 113444 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Priekšmets `113444` no `81540/304513` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35808 | Trophy of Glory: Erosian | 113445 → 75127 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Priekšmets `113445` no `81540/304513` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35809 | Trophy of Glory: Dessicus | 113446 → 75127 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Priekšmets `113446` no `81529/301507` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35810 | Trophy of Glory: Dessicus | 113447 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Priekšmets `113447` no `81529/301507` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35811 | Trophy of Glory: Crater Lord Igneous | 113448 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Priekšmets `113448` no `81528/301593` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35812 | Trophy of Glory: Crater Lord Igneous | 113449 → 75127 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Priekšmets `113449` no `81528/301593` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35814 | Trophy of Glory: Fungal Praetorian | 113454 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Priekšmets `113454` no `80785/300853` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35815 | Trophy of Glory: Charl Doomwing | 113456 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Priekšmets `113456` no `81548/300823` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35817 | Trophy of Glory: Roardan the Sky Terror | 113458 → 75127 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Priekšmets `113458` no `77093/300852` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35818 | Trophy of Glory: Roardan the Sky Terror | 113459 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Priekšmets `113459` no `77093/300852` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |

## 8. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 35819 | Trophy of Glory: Khargax the Devourer | 113460 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. Priekšmets `113460` no `81537/302885` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35820 | Trophy of Glory: Khargax the Devourer | 113461 → 75127 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Priekšmets `113461` no `81537/302885` ar darba krišanas iespēju, pēc tam oriģinālais nodevējs. |
| 35828 | I Drew Aggro...culture | 80874 → 75136 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Aggressive Growth 84451/303932 nāve izsauca Thaelin 80874. Pēc sarunas varēja pieņemt kvestu un nodot 75136/343587. [Labojums](gorgrond-aggroculture-thaelin-2026-12-13.md) |
| 36037 | A Centurion Without a Cause | — → 83820 | Bez skaitāma mērķa | **Atvērts.** High Centurion Tormmok 83820 ir divi izvietojumi vienās koordinātēs. Trūkst 7.3.5 aizsardzības viļņu secības un Woodfist notikuma, kas atver piedāvājumu. |
| 36209 | What's Under There? | 82610 → 82610 | NPC 81646 × 1, NPC 86022 × 1, NPC 81648 × 1, priekšmets 114963 × 1, NPC 88151 × 1, NPC 81647 × 1 | **Atvērts.** Mērķim jāatrod īstā mijiedarbība, ainas ieskaite vai izsauktais aktieris. 26972 ieskaites burvestības 171988 → 86022, 164361 → 88151. Jāizpilda SmartAI ieskaites rindas 8149300/0, 8160800/0, 11496300/1, 8160700/0. |
| 36495 | News from Talador | 75127 → 81492 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Pēc 36576 pārbaudīta pieņemšana pie 75127/303888 un atlīdzība pie Bodrick 81492/351725 Lunarfall 1158. Servera zondē izmantoti divi kartes kontrolpunkti. |
| 36832 | Get the Xuk Outta Here! | 85980 → 85980 | Bez skaitāma mērķa | **Atvērts.** Jāsasaista sākuma aktiera 85980 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 85980 izsaukšana ar kvestu. |
| 36833 | May I Be of Service? | 85278 → 85278 | Bez skaitāma mērķa | **Atvērts.** Jāsasaista sākuma aktiera 85278 izsaukšana ar kvestu. Jāsasaista nodošanas aktiera 85278 izsaukšana ar kvestu. |
| 35001 | Gaze of the Raven God | 80758 → obj. 231183 | NPC 86435 × 4 | **Līdz atlīdzībai.** Abas frakcijas. 117396 un 172665 ieskaitīja četras ligzdas, atlīdzība pie 231183/122640. |
| 35003 | Ritual Severance | 80648, 86355 → 86355 | NPC 80817 × 1, NPC 81033 × 1, NPC 81034 × 1 | **Līdz atlīdzībai.** Abas frakcijas. 80648/343499 piedāvājums, trīs apļu tuvuma ieskaite un atlīdzība pie 86355/343501. |

## 9. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 35257 | Power Unearthed | 85598 → 80157 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance, Horde. Pēc 34882, 34883 un iepriekšējās fāzes prasības pārbaudīta pieņemšana pie Raastok 85598 un nodošana pie 80157. Eliksīra ceļš pārbaudīts citā auditā, šeit izmantota sagatavota priekšvēsture. [Kvesta norise](https://www.wowhead.com/quest%3D35257/power-unearthed) |
| 36316 | Victory is Within Reach | 81770 → 81770 | NPC 75964 × 1, NPC 76141 × 1, NPC 76143 × 1, NPC 76266 × 1 | **Līdz atlīdzībai.** Abas frakcijas. Pēc 35704 un 35668 pieņemts pie Reshad 81770/343366 fāzē 3367. Oriģinālo priekšnieku 1209 instancē nāves no aizbildņa pēdējā sitiena deva četras ieskaites un Reshad atlīdzību. Izmantoti atsevišķi bosu kontrolpunkti. Ieeja instancē, pilnas kaujas mehānikas un pārvietošanās starp bosiem paliek klienta pārbaude. |
| 36601 | News from Nagrand | 80153 → 81492 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Pieņemšana pie 80153/343368 fāzē 3440 un atlīdzība pie Bodrick 81492/351725 Lunarfall 1158. Servera zondē izmantoti divi kartes kontrolpunkti. |
| 36606 | News from Nagrand | 81929 → 81492 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. Pieņemšana pie 81929/343394 un atlīdzība pie Bodrick 81492/351725 Lunarfall 1158. Servera zondē izmantoti divi kartes kontrolpunkti. |
| 36951 | Arakkoa Exodus | obj. 232400, obj. 232416, obj. 233291, obj. 237022 → 79539 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Abas frakcijas. Alliance dēlis 232400/106600 kartē 1331 un Horde dēlis 233291/129543 kartē 1152, atlīdzība pie Azik 79539/323245. |
| 37177 | Call of the Talon King | — → 84122 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Abas frakcijas. Parasta ieeja 7036 ieslēdza 175160. Pirmais 2 sekunžu cikls izpilda 175159. Trūkstot 35896 atlīdzībai vai Exalted reputācijai, piedāvājums neparādījās. Pēc atkārtotas ieiešanas ar pilnu vēsturi un Exalted kvests sākās automātiski, un Shade of Terokk 84122/11297245 deva vienu atlīdzību. |
| 37276 | Standing United | 88179 → 88173, 88179 | Bez skaitāma mērķa | **Atvērts.** 26972 burvestība 176056 izsauc 88173. Vēl jāsasaista 88179 publikācija ar kvesta sākumu un jāpārbauda abu aktieru nodošanas ceļi. |
| 37281 | Standing United | 88195 → 88193, 88195 | Bez skaitāma mērķa | **Atvērts.** 26972 burvestība 176095 izsauc 88193. Vēl jāsasaista 88195 publikācija ar kvesta sākumu un jāpārbauda abu aktieru nodošanas ceļi. |
| 38428 | A Fel Puppy Of My Own | — → 90426 | Bez skaitāma mērķa | **Atvērts.** Vēsturiskajā gaitā pēc Ceraxas 90434 parādās Abandoned Fel Pup 90426. Darba datos Ceraxas ir, bet trūkst pierādīta 7.3.5 kucēna izsaukuma. |
| 38577 | The Battle for the West | 90481 → 90553 | saruna 90550 × 1, saruna 90553 × 1 | **Līdz atlīdzībai.** Horde. Pēc 37935 pieņemts no 90481/299610. Gargash 90550/299593 saruna 18214/0 palaida lidojumu un ieskaiti. Otrā saruna un atlīdzība pārbaudītas pie Durotan 90553/297987 ierašanās kontrolpunktā. Pilns lidojums vēl jāpārbauda klientā. |

## 10. grupa

| ID | Kvests | Sākums → nodošana | Mērķi | Rezultāts |
|---|---|---|---|---|
| 39432 | Unknowable Power | 95424 → 95424 | priekšmets 128346 × 1 | **Līdz atlīdzībai.** Alliance, Horde. Oriģinālais 128346 laupījums un atlīdzība pie 95424. |
| 39433 | Unseen Influence | 95424 → 95424 | priekšmets 128346 × 10 | **Līdz atlīdzībai.** Alliance, Horde. Desmit 128346 no oriģinālā laupījuma un atlīdzība pie 95424. |
| 33928 | A Wrong of Earth and Fire | 113080 → 80593 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Abas frakcijas. Magmire 80586/319564 laupījums 113080 sāka kvestu, un 80593/319758 piešķīra atlīdzību. [Pieejamības labojums](nagrand-molten-core-admission-2026-12-13.md) |
| 34674 | Taking the Fight to Nagrand | obj. 232400 → 79263 | NPC 81525 × 1 | **Līdz atlīdzībai.** Alliance. Atjaunota autentiskā 2. līmeņa dēļa 232398/106872 saite. Pēc 36601 abos Lunarfall līmeņos pieņemts un pie 79263/376903 saņemta atlīdzība. Starp kartēm izmantots kontrolpunkts. Dungar izvēles mērķis 81525 paliek atvērts. [Labojums](lunarfall-nagrand-tier-two-board-2026-12-13.md) |
| 34718 | The Others | 79743 → 79743 | NPC 79761 × 1, NPC 79758 × 1, NPC 79762 × 1 | **Līdz atlīdzībai.** Alliance. Pēc 34716 pieņēma Mo’mor 79743/376906. Pārbaudīta Khan 79761/376917 saruna 16721/0 un 79766/376914 un 79762/376916 oriģinālās tuvuma darbības 7976600/7976200. Mo’mor izsniedza atlīdzību. |
| 34900 | New Babies | 81955 → 81955 | NPC 80361 × 5 | **Līdz atlīdzībai.** Alliance, Horde. Piecas ieskaites iegūtas, ar klikšķi uz 78459 palaižot 165073, un atlīdzība pie Digrem. Daļai pārbaudīto klikšķu ieskaite nepieauga. Atlases nosacījumi, sekošana un atkārtota tā paša dzīvnieka lietošana vēl jāpārbauda. [Nagrand ceļvedis](https://www.wow-pro.com/alliance-nagrand-source-code/) |
| 35085 | Through the Nether | obj. 233263 → obj. 233263 | objekts 232147 × 1 | **Līdz atlīdzībai.** Alliance, Horde. Pēc 35083 un 35084 pārbaudīts Shamanstone piedāvājums, 232147 lietošana ar slēdzenes burvestību un 162427 pāreja maskā 2. Saņemta atlīdzība pie Shamanstone un atvērās 35086. [Nagrand maršruts](https://www.wow-pro.com/alliance-nagrand-source-code/) |
| 35086 | The Void March | obj. 233263 → obj. 233263 | NPC 81216 × 10, NPC 81230 × 15 | **Līdz atlīdzībai.** Alliance, Horde. Pēc Shamanstone 233263 piedāvājuma 35085 un klikšķa uz Nether Beacon 232147 pārbaudīta aura 162427 un maska 2. Pēc 35085 atlīdzības apstiprināti 10 Void Terror un 15 Void Tendril ar spēlētāja, mājdzīvnieka un aizbildņa ieskaiti. Otrs Nether Beacon 233389 pēc atlīdzības atjauno masku 1. [Nagrand maršruts](https://www.wow-pro.com/alliance-nagrand-source-code/) |
| 35356 | Someone's Missing Arrow | 113107 → 82094 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Alliance. 113107 no Breezestrider, pēc tam Rangari Laara 82094. Frakcijai piesaistīts gan laupījums, gan piedāvājums. [Alliance maršruts](https://www.wowhead.com/ptr-2/achievement%3D8927/nagrandeur) |
| 35377 | Someone's Missing Axe | 113109 → 82080 | Bez skaitāma mērķa | **Līdz atlīdzībai.** Horde. 113109 no Breezestrider, pēc tam Stalker Ogka 82080. Frakcijai piesaistīts gan laupījums, gan piedāvājums. [Horde maršruts](https://warcraft.wiki.gg/wiki/Someone%27s_Missing_Axe) |

## Labojums un diagnostika

Nagrand sākuma priekšmetu frakciju labojums `ffca55d26` publicēts atsevišķi. Abas paredzētās frakcijas zondē sasniedza atlīdzību, un otra frakcija nevarēja saņemt attiecīgo priekšmetu vai sākt kvestu. Pārbaudes tabulā krišanas iespēja bija garantēta. Darba MySQL visas sešas sākotnējās krišanas iespējas un atlīdzības tika pārlasītas pēc migrācijas. [Atsevišķais audits](nagrand-talbuk-starters-2026-12-13.md)

Gorgrond 12 *Trophy of Glory* kvestiem un 35642 pārbaudē izmantotas darba krišanas iespējas. *Getting Gladiators* apstiprināti trīs atsevišķi slēdzeņu `43` klikšķi un atlīdzība Bruto alā abām frakcijām. *New Babies* pārbaudē daļa klikšķu palika bez ieskaites. Abas frakcijas sasniedza atlīdzību, lietojot vairākus atšķirīgus dzīvos 78459.

Pirmā zonde nolasīja SmartAI 76265 bez tā esošā ceļa. Pēc ceļa iekļaušanas zondes atlasē kļūda vairs neatkārtojās. Sākotnējā Nether zondē objektu saites ielādējās pirms kvestiem un testā trūka maskas 2 radījumu. Pēc šo zondes ielādes soļu sakārtošanas `35085 → 35086` pārbaude sasniedza abas atlīdzības un iziešanu bez jaunām kļūdām.

Kanoniskie `worldserver` un `bnetserver` ar darba migrāciju sasniedza gatavību un noslēdzās ar kodu 0. Darba MySQL palika ieslēgts. Izolētais MariaDB pēc sintētisko testa ierakstu tīrīšanas beidza darbu ar kodu 0. Gala pārbaudēs nebija jaunu vai mainītu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu. Kanoniskajā `Crashes` mapē bija 0 failu.

`build-extractors/bin/Release/fixed/2026-12-13-draenor-next10x10-rotation4/manifest.json` reģistrē 199 diagnostikas failus ar pārbaudītām kontrolsummām. `cleanup.json` uzskaita 6 noņemtus pagaidu būves failus, kopā 205 244 786 baitus. Pārbaudes avoti un atvērto gadījumu izvade palika `.codex/draenor-next10x10-rotation4-2026-12-13/`. Pēc tīrīšanas kanonisko izpildfailu un konfigurācijas kontrolsummas sakrita ar pārbaudītajām.
