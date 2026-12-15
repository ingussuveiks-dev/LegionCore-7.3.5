# Draenor 90.–100. līmeņa kvesti desmit grupās

Pārskatīti 100 atvērtie kvestu ieraksti. **14 serverī sasniedza atlīdzību**, tostarp divi iepriekš atvērti Dungara izvēles lidojumi. Pārējiem 86 tabulās norādīts, kur pietrūkst avota vai faktiskās secības pārbaudes. Dungara kampaņas varianti 37183 un 37184 veiksmīgi pārbaudīti papildus šim simtniekam.

Šīs desmit tabulas saglabā sākotnējo sadalījumu. Turpmāko labojumu, servera atlīdzību un klientā vēl pārbaudāmo posmu statuss ir [86 kvestu turpinājuma auditā](draenor-open86-progress-2026-12-13.md).

Sākuma un nodošanas saites salīdzinātas ar darba MySQL, vietējo Legion TDB 735.00 un jaunāko vietējo TrinityCore TDB 1210.26091. Katrs arhīvs uzrādīja 194 attiecības 96 no 100 kvestiem. Izvietojumi, fāzes, apgabalu uzdevumi, laupījums, mijiedarbības un ieskaites pārbaudītas pret darba datiem un atbilstošo 26972 burvestību katalogu. Tabulā svītra norāda, ka darba datos nav attiecīgās NPC vai objekta saites.

Izolētie tēli lietoja servera parasto piedāvājuma, klikšķa, kaujas, laupījuma un atlīdzības apstrādi. Iepriekšējo kvestu stāvokli sagatavoja zonde. Starpkaršu pārbaudēs pārvietošanos līdz nākamajai vietai aizstāja kontrolpunkts. Astoņas iepriekš apstiprinātas ķēdes atkārtoti izturēja pārbaudi ārpus simtnieka uzskaites. [Iepriekšējie rezultāti](draenor-open22-remediation-2026-12-11.md) · [Papildu kontroles rezultāts](draenor-five-followup-2026-12-11.md)

## 1. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 34674 Taking the Fight to Nagrand | obj. 232398 / obj. 232400 → 79263 | **Līdz atlīdzībai.** Alliance. Dungar 81103 no 1159 un 1331 sāka 4269. Izvēles mērķis 81525 kļuva 1, un Yrel 79263/376903 izsniedza atlīdzību kontrolpunktā. [Lidojuma audits](lunarfall-dungar-quest-flights-2026-12-13.md) |
| 34676 The Critical Path | obj. 232397 / obj. 232400 → 79133 | **Līdz atlīdzībai.** Alliance. Dungar 81103 no 1158 sāka 4266. Izvēles mērķis 81488 kļuva 1, un 79133/377171 izsniedza atlīdzību kontrolpunktā. [Lidojuma audits](lunarfall-dungar-quest-flights-2026-12-13.md) |
| 34867 The Secrets of Gorgrond | 76484 → 74594 | **Līdz atlīdzībai.** Horde. Pēc 34124 Durotan 76484/348987 piedāvāja kvestu kartē 1203 ar grūtību 12 (izvietojuma maska 4096). Tam pašam tēlam Durotan 74594/369393 izsniedza atlīdzību kartes 1116 kontrolpunktā. Klientā vēl jāpārbauda iziešana no 1203 un ceļš uz Gorgrond. |
| 34154 Destination: Unknown | 77582 → 79434 | **Atvērts.** Sākotnējais portāls 227675/124131 sasaistās ar 160035 → 159326 → 79171. Trūkst 77579 Mongrethod parādīšanās secības pēc pārejas uz otru pusi un tās ieskaites. |
| 34564 Destination: Unknown | 77582 → 79434 | **Atvērts.** Otra portāla 230146/105136 zars izmanto 160036 → 159720 → 79173. Jāpierāda, kurā izvēlē tam jāaktivizē 77579 un cik ilgi pieejams atpakaļceļš pie 79434. |
| 35041 Xuk It! | 84743 → 80856 | **Atvērts.** Trīs tuneļu ieskaites ir piesaistītas 8149300, 8160700 un 8160800. 234065 dod 114963. Jāapstiprina, kura 35038 pēctecība iedarbina pirmo tuneli un kā 86022 Rylak posms atgriež spēlētāju pie 80856. |
| 36209 What's Under There? | 82610 → 82610 | **Atvērts.** Mērķi daļēji pārklājas ar 35041, bet abās piedāvājuma pusēs ir 82610. Trūkst pārbaudītas sasaistes no 82610 varianta līdz tā paša tēla trim tuneļiem, 234065 un atgriešanās ieskaitei 88151. |
| 35226 Old Friends, New Enemies | 75806 → 75958 | **Atvērts.** Pēc 33754 Durotan ieskaitei 81733 atrasts 164522. Orgrim 81699 ir saistīts ar 164520 izsaukumu un 164517 ieskaiti. Jāpierāda atļautā saruna, tās izsauktais 81704 un pāreja uz 75958. |
| 34879 Dropping In | 80396 → 80390 | **Atvērts.** 162384 sasaista Krelas tikšanos ar 80413, bet 80418 var ieskaitīt gan 162394, gan 162792. Trūkst apstiprinātas secības no trim iznīcinātām katapultām līdz Horde portālam un 80390. |
| 34913 Dropping In | 80607 → 80608 | **Atvērts.** Serena 80612 atšķiras no Krelas. 162791 dod 80612, un 162394/162792 dod 80418. Jāapstiprina, kura 34908 pēctecības mijiedarbība izsauc Serena un atver portālu uz 80608. |

## 2. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 32791 Let the Hunt Begin! | 70909 → 70878 / 74000 | **Atvērts.** Grotan 70909 ir izvietots, un 74000 ir viens no saņēmējiem. Pēc 32783 vēl jāatveido Ga’nar 70878 atbilde, Kal’gor 71846 un Ligra 71765 ierašanās un nodošanai atbilstošā fāze. |
| 35536 Secrets of the Botani | 82274 → 82228 | **Atvērts.** Pieņemšana pārbauda 35487 un 36482. 82274 piedāvātājam nav darba izvietojuma, tāpēc nevar apstiprināt stāsta parādīšanos pirms 82228. [Gorgrond maršruts](https://www.wow-pro.com/horde-grogond-source-code/) |
| 33059 The Fate of Karabor | 79043 → 79043 | Serverī pārbaudīts no īstā eliksīra līdz četriem 450. scenārija posmiem un Twilight Glade atlīdzībai. [Pārbaude](shadowmoon-karabor-scenarios-2026-12-14.md) |
| 33663 Shredder vs. Saberon | 85089 → 82222 | **Pārbaudīts līdz atlīdzībai.** Horde. Īstais klikšķis, vadītāja sēdvieta, personīgās barjeras nociršana, ieiešanas ieskaite un viena Rakthoth atlīdzība. [Pārbaude](gorgrond-saberon-vines-2026-12-14.md) |
| 33731 The Battle for Shattrath | 75805 → 79604 | **Serverī pārbaudīts līdz atlīdzībai.** Horde solo un grupā izmantoja Sha’tar arku, Iron Star, abus lidojumus, klāja kauju un Talador izeju. Pārbaudītas abu lidojumu auras pakotnes. Oriģinālā trajektorija un attēlojums klientā vēl jāpārbauda. [Shattrath lidojumu audits](shattrath-ship-transfer-evidence-2026-12-15.md#735-orb-modelis-un-auras-pakotne) |
| 34099 The Battle for Shattrath | 75805 → 79608 | **Serverī pārbaudīts līdz atlīdzībai.** Alliance solo un grupā izmantoja Sha’tar arku, Iron Star, abus lidojumus, klāja kauju un Talador izeju. Pārbaudītas abu lidojumu auras pakotnes. Oriģinālā trajektorija un attēlojums klientā vēl jāpārbauda. [Shattrath lidojumu audits](shattrath-ship-transfer-evidence-2026-12-15.md#735-orb-modelis-un-auras-pakotne) |
| 34293 Eliminate the Shadow Council | 73480 → 72836 | **Atvērts.** 73899 ienaidnieku izvietojumi ir pieejami. Piedāvātājs 73480 un saņēmējs 72836 nav izvietoti darba datos, tāpēc nevar pārbaudīt faktiskās 12 ieskaites šim variantam. |
| 34447 Kaelynara Sunchaser | 78515 → 78538 | **Servera zondē līdz atlīdzībai.** Manduil privātā vairoga aina dod 78703 vēl raktuvēs. Pārbaudīta ainas atkārtošana, īstā 78501 uzvara, pārcelšana un atlīdzība pie Doruu. Jaunā aina gaida izvietošanu un klienta pārbaudi. [Jorune pārbaudes](talador-jorune-kaelynara-2026-12-14.md#raktuvju-ainas-atjauno%C5%A1ana-15-decembr%C4%AB) |
| 34733 Services of Dagg | 79492 → 79492 / 79607 | **Atvērts.** Piedāvājuma 79492 un atlīdzības 79492 vai 79607 attiecības ir abos arhīvos. Darba datos trūkst attiecīgā Dagg parādīšanās pēc atbrīvošanas un sarunas, tāpēc sekotāja saņemšana nav pārbaudīta. |
| 34890 The Final Step | 80390/377211 → 80390/377212 | **Pārbaudīts līdz atlīdzībai.** Īstā ruļļa 40876 notikums izsauca Horde papildspēkus arhīva vietās. Pārbaudīts Krelas pavadonis, Morkurk, Arcane Nexus un viena atlīdzība. [Pārbaude](talador-final-step-reward-2026-12-11.md) |

## 3. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 35005 Prepare for Battle | 78553 → 78553 | **Serverī pārbaudīts līdz atlīdzībai.** Pēc 34741 pārbaudīta pieņemšana, īstie ieroču statīvi un abu veidu strādnieku laupījums, 30 priekšmetu nodošana, viena atlīdzība un nākamā kvesta pieņemšana. Atsevišķi pārbaudīta saistītā Alliance versija 35019. Atlīdzības papildizsaukums 168172 paliek neatrisināts. [Karjera pārbaude](tanaan-prepare-for-battle-168172-2026-12-11.md#ieroču-laupījums-no-karjera-strādniekiem) |
| 35169 And Justice for Thrall | 79576 → 81412 | **Atvērts.** Alliance pēc 35062. Pieņemšana un 82133 ir piesaistīta 79576 un 80003 SmartAI. Jāpierāda Yrel 81404 parādīšanās, sastapšanās sākums un fināla nodošana 81412. |
| 35171 And Justice for Thrall | 80003 → 81415 | **Atvērts.** Horde pēc 34918. 80003 saistīts ar 81414 un 82133 ieskaitēm, saņēmējam 81415 ir 1116 un 1448 izkārtojumi. Jānosaka īstā parādīšanās un mak’gora 82133 fināla sasaite šim zaram. |
| 35172 Your Second Blacksmithing Work Order | Beta avotā 77359 → 77792 pēc 35168. Darba datos tikai 77792 / 79817 nodošanas saites. | **Izlaistās 7.3.5 versijas piedāvājums nav apstiprināts.** Ar beta sākuma saiti izolētās 7.3.5 pārbaudēs saņemta viena atlīdzība gan tajā pašā sesijā, gan pēc tūlītējas atkārtotas pieslēgšanās. Nesavākts pasūtījums atlīdzību nedeva. Ar darba pasaules saitēm abām frakcijām atkārtoti pārbaudīta pirmā kvesta atlīdzība un parastā pasūtījuma savākšana. [Kalves pārbaude](blacksmithing-work-orders-2026-12-11.md#atkārtota-pieslēgšanās-pēc-otrā-pasūtījuma) |
| 35895 Terokk's Fall | 82813 → 81770 | **Līdz atlīdzībai.** Abās frakcijās apstiprināta īstā Effigy ieeja, Lithic, pieci sargi, divdesmit Outcast nāves, Eye klikšķis un Reshad atlīdzība. Klientā vēl jāpārbauda izspēles vizuālā puse. [Atmiņas pārbaude](spires-terokk-fall-memory-2026-12-14.md) |
| 36037 A Centurion Without a Cause | — → 83820 | **Atvērts.** Darba dati sasaista atlīdzību ar 83820 bez sākuma attiecības. Jāatrod 7.3.5 piedāvājuma avots šai versijai pirms 83820 nodošanas. |
| 36353 For Old Times' Sake | 85080 → 85080 | **Atvērts.** Abos galos ir 85080, bet darba datos nav tā izvietojuma. Vajag noskaidrot, kurš stāsta notikums izsauc vai atsedz sākotnējo aktieri. |
| 36518 The True Path | 79978 → 79978 | **Atvērts.** 79978 jāparādās pēc savas 34776 versijas. Bez pierādītas 79978 parādīšanās secības nevar pārbaudīt turpinājuma piedāvājumu un nodošanu. |
| 36519 The True Path | 79979 → 79979 | **Atvērts.** 79979 jāparādās pēc 34777. Nav apstiprināts 79979 frakcijas stāsta izsaukums līdz atlīdzībai. |
| 36522 Solidarity in Death | 85777 → 85777 | **Atvērts.** 85777 ir gan piedāvātājs, gan saņēmējs. Pasaules datos nav aktiera GUID, un jāatrod atbilstošais personīgais izsaukums. |

## 4. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 36573 Strike While the Iron is Hot | 74594 → 74594 | **Pārbaudīts līdz atlīdzībai.** Horde pēc 35136. Lidojums 4577, Heart of the Magnaron un 723 kritērijs 38400. [Iron Approach pārbaude](gorgrond-iron-approach-2026-12-14.md) |
| 36574 Strike While the Iron is Hot | 74594 → 74594 | **Pārbaudīts līdz atlīdzībai.** Horde pēc 35416. Lidojums 4577, Will of the Genesaur un 723 kritērijs 38411. [Iron Approach pārbaude](gorgrond-iron-approach-2026-12-14.md) |
| 36575 Strike While the Iron is Hot | 75127 → 75127 | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35255. Lidojums 4578, Will of the Genesaur un 723 kritērijs 38396. [Iron Approach pārbaude](gorgrond-iron-approach-2026-12-14.md) |
| 36576 Strike While the Iron is Hot | 75127 → 75127 | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35702. Lidojums 4578, Heart of the Magnaron un 723 kritērijs 38398. [Iron Approach pārbaude](gorgrond-iron-approach-2026-12-14.md) |
| 36832 Get the Xuk Outta Here! | 85980 → 85980 | **Atvērts.** Pēc 35247 kvesta saite ir ar 85980. Nav izvietojuma vai apstiprināta brīža, kurā oriģinālais Xuk kļūst pieejams abām mijiedarbībām. |
| 36833 May I Be of Service? | 85278 → 85278 | **Atvērts.** 85278 saite atrodama abos galos. Trūkst 85278 parādīšanās pie attiecīgās stāsta izvēles, kas ļautu pārbaudīt atlīdzību. |
| 37276 Standing United | 88179 → 88173 / 88179 | **Atvērts.** 88179 ir piedāvātājs, un 88173/88179 pieņem nodošanu. Trūkst šo aktieru publikācijas un stāsta pārejas pierādījuma. |
| 37281 Standing United | 88195 → 88193 / 88195 | **Atvērts.** Otram variantam piedāvātājs ir 88195 un saņēmēji 88193/88195. Jāpierāda, kura fāzētā ainā tiek aktivizēti abi aktieri. |
| 38428 ??? ????????? ???????? ??????? | — → 90426 | **Atvērts.** Abi arhīvi uzrāda 90426 sākuma saiti, kuru darba dati nesatur. WoD avots sasaista pamesto kucēnu ar Ceraxas 90434. Trūkst 7.3.5 parādīšanās nosacījuma pēc Ceraxas un apstiprinājuma, ka tieši kucēns atver piedāvājumu. |
| 33013 Of Fire and Thunder | 74358 → — | **Līdz atlīdzībai.** Horde. Sākotnējais 74358/335651 piedāvāja kvestu. Abu izvietoto aplenkuma piederumu 221379/125454 un 221378/125471 lietošana deva katram vienu ieskaiti. Atlīdzība saņemta no kvesta žurnāla un atkārtota nosūtīšana to nedublēja. |

## 5. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 33112 Ominous Portents | 77184 → 77184 | **Atvērts.** 77184 piedāvā pēc 33115, un mērķis ir All-Seeing Eye 72907. Jāpārbauda tieši spēlētāja piespiestā darbība pret aci un tās ieskaite pirms atlīdzības. |
| 33135 Cleaning Up Gul'var | 77417 → 72637 | **Atvērts.** 77417 ir izlikts, bet 72637 nodošanas eksemplārs nav atrasts. No kuras Gul’var fāzes atveras nodošana pēc divdesmit 77518 ieskaitēm, vēl nav pierādīts. |
| 33145 Bonus Objective: Grimfrost Hill | — → — | **Līdz atlīdzībai.** Horde. Apgabals atvēra uzdevumu. Trīs 73284 glābšanas ar 147145 un astoņi ieskaitīti ogri deva 57 zelta atlīdzību. Otrreizēja ierašanās to neatkārtoja. [WoD mērķi](https://www.wowhead.com/quest%3D33145/grimfrost-hill) |
| 33256 The Defense of Karabor | 72413 → 73395 | Serverī pārbaudīts no 33255 lidojuma un Akama piedāvājuma līdz Vorka nāvei, 73772, Raindash lidojumam un Yrel atlīdzībai. [Pārbaude](shadowmoon-karabor-scenarios-2026-12-14.md) |
| 33269 Cleaning Up Gul'var | 72637 → 72637 | **Atvērts.** 72637 vienlaikus ir piedāvātājs un saņēmējs. Darba datos tam trūkst izvietojuma, kas sasaistītu šo aktieri ar 77518 × 20 tieši šajā variantā. |
| 33331 Captured Critters | 77270 → — | **Atvērts.** 26972 burvestība 149010 satur 33331 uzsākšanu. Jāatrod faktiskā apgabala vai 77270 darbība, kas to izsauc, un jāapstiprina piecas 73973 notveršanas. |
| 33419 A Matter of Life and Death | 70902 → 70902 | **Atvērts.** 70902 piedāvājums un nodošana saglabāta arhīvos bez darba izvietojuma. Jāatrod 70902 parādīšanās kopā ar Diaani 78889, Arekk 78890 un Zuulo 78891 glābšanas darbībām. |
| 33461 Gloomshade Game Hunter | obj. 230865 / 79966 → 80159 | **Atvērts.** 150251 satur uzsākšanas efektu. Atrasti laupījuma avoti 74169, 74175 un 74176 ar attiecīgajiem daudzumiem 5/5/3. Jāpārbauda, kurš piedāvājuma veids atver 80159 katrā garnizona līmenī. |
| 33462 Thunderlord for a Day | obj. 224306 → obj. 224305 | **Līdz atlīdzībai.** Horde. Abi sākotnējie objekti 224306/125034 un 224305/125027 atvēra pieņemšanu un nodošanu. No 221263 vai 223825 savāktas piecas ķēdes 101691, no vietējā laupījuma pieci nagi 101690. Nodošana patērēja priekšmetus un izsniedza atlīdzību vienreiz. |
| 33484 The Slavemaster's Demise | 79047 → 78222 | **Atvērts.** Pēc 33483 vajadzīgs 79047, kas darba datos nav izvietots. Atrodas 78222 saņēmējs. Vēl jāapstiprina 79047 parādīšanās pēc iepriekšējā posma. |

## 6. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 33662 Beatface vs. Boulder | 85089 → 82222 | **Atvērts.** 85089 un 82222 ir izvietoti. Jāpārbauda, kā Beatface sakauj vai sašķeļ šķērsli un dod 82368 pareizā sabiedrotā stāsta zarā. |
| 33784 Gormaul Tower | 76557 → 73886 / 76240 | **Atvērts.** 154500 izsauc 76557; 162072 vai 162117 dod ierašanos 76183. Pēc 34380 trūkst pārbaudītas izsaukuma ķēdes uz 78969 un 78970 aizsardzības notikumiem un 76208 uzvaru. |
| 33785 Karg Unchained | 73097 / 74238 → 73097 / 74238 | **Serverī pārbaudīts līdz atlīdzībai.** Pārbaudīts sākotnējais Karg izsaukums, 25 ieskaites un rezerves nodošana Hunter’s Hall pēc pavadoņa zaudēšanas. Saglabātie kvesta dati atjauno gan nepabeigtu gājienu, gan saņemto atlīdzību. 74238 parādīšanās nosacījums izlaistajā versijā vēl jāapstiprina. [Karg pārbaude](frostfire-karg-unchained-2026-12-14.md#saglabātais-mēģinājums-pēc-pavadoņa-zaudēšanas) |
| 33871 Seek Out the Seer | 79724 → 76665 | **Atvērts.** 79724 trūkst izvietojuma, un 76665 ir sasniedzams citā kartes fāzes stāvoklī. Jāpierāda piedāvātāja izsaukums šim variantam. |
| 33874 Aruumel's Rest | 76665 → 76665 | **Atvērts.** Pēc 33872 76665 ir abos galos. Jāapstiprina ar atbilstošā stāvokļa 76824 saistītā saruna vai mijiedarbība, pirms iespējams pierādīt atlīdzību. |
| 33882 Just Peachicky | 76826 → 76826 | **Atvērts.** 76826 pieņemšana un saņēmējs ir izvietoti. Vēl jāpārbauda, kā sākotnējā darbība bailīgajiem cāļiem ieskaita visas septiņas 76922 glābšanas. |
| 33898 Slaying Slavers | 76662 → 76662 | **Atvērts.** Vajadzīgi 12 72833 Sootstained Ogres. 76662 ir abos galos, bet nav tā izvietojuma, kas aktivizētu šo uzdevumu un nodrošinātu nodošanu. |
| 33988 Invasion of the Soul Eaters | obj. 227069 → — | **Atvērts.** Objekts 227069 sāk uzdevumu. 156167 un divas citas burvestības dod 77004, un 227067 dod 108886. Jāpierāda kura darbība sadedzina katru no četrām kaudzēm pa vienai un atver žurnāla atlīdzību. [WoD apraksts](https://warcraft.wiki.gg/wiki/Invasion_of_the_Soul_Eaters) |
| 34102 The Mark of Defiance | obj. 227806 → 77210 | **Atvērts.** 156223 dod 77427 līķa ieskaiti, bet 227806 sākuma objekts nav izvietots. Nepieciešams pareizās fāzes sākums un sešu atšķirīgu līķu ieskaite pirms 77210. |
| 34163 Hiding in the Shadows | obj. 227737 → — | **Līdz atlīdzībai.** Abas frakcijas. 227737/124149 piedāvāja kvestu. Austrumu, dienvidu un ziemeļu lodes 124139, 124144 un 124100 katra deva vienu ieskaiti. Atlīdzība saņemta no kvesta žurnāla. |

## 7. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 34209 Vouchsafe Our Arrival | 79252 → 72814 | **Atvērts.** WoD maršruts apstiprina Gul’dan ķēdi. Darba datos nav 79252 un 72814 izvietojumu. Jāatrod 7.3.5 izsaukums vai kampaņas fāze, kurā ir piedāvājums pēc iepriekšējās kampaņas nodaļas. [WoD maršruts](https://www.wow-pro.com/horde-grogond-source-code/) |
| 34216 Safe Passage | 72814 → 72837 | **Atvērts.** Pēc 34209 jāpāriet no 72814 līdz 72837. Abiem trūkst izvietojuma. Jāatrod Cordana sarunas notikums, kas dod 72835. |
| 34227 What Must Be Done | 72837 → 72874 | **Atvērts.** Pēc 34216 jāiegūst 89137 un jālieto apbedīšanas objekts 228029. Trūkst 72837 un 72874 publikācijas, kas nosaka, kurā posmā šīs darbības ir pieejamas. |
| 34228 A Clew of Worms | 72836 → 72837 | **Atvērts.** Ir mērķis 73227 × 15, bet nav 72836 un 72837 izvietojumu. Vēl jāpierāda uzdevuma atvēršana un kura sastapšanās dod šīs 15 ieskaites. |
| 34229 The Sleeper Has Awakened | 72837 → 72837 | **Atvērts.** Pēc 34228 vajadzīgs 70844 un sākotnējais 72837 abiem darījumiem. 72837 parādīšanās secība un 70844 īstais avots nav apstiprināti. |
| 34230 Eye Need That | 72874 → 72874 | **Atvērts.** 109700 laupījums sasaistīts ar izvietotu 73243. 72874 joprojām nav izvietots, tāpēc nevar pārbaudīt sākotnējo pieņemšanu un nodošanu. |
| 34277 Stop the Flow | 72836 → 72836 | **Atvērts.** Vajadzīgi septiņi 73372 apļi. Trūkst 72836 piedāvājuma izsaukuma un apstiprinātas darbības, kas atšķir tīrus izvietojumus no kvesta apļiem. |
| 34278 Desecration of the Dead | 72837 → 72837 | **Atvērts.** Mērķis ir 15 73320 ieskaites. 72837 nav atrodams darba izvietojumos, un jāpierāda stāsta fāze, kurā nogalināmie aktieri dod kopīgo ieskaiti. |
| 34280 All is Revealed | 72874 → 72874 | **Atvērts.** Pēc 34230 jāielūkojas Padomes ainā un jāsaņem 73832. Nav izvietots 72874, kas atvērtu šo ainu, un nav apstiprināts tās ieskaites brīdis. |
| 34291 Have a Heart | 72874 → 73480 | **Atvērts.** 110150 dod 73492 pēc 34280. 72874 un 73480 zem darba datiem nav izvietoti. Jāpierāda stāsta posms, kurā nodošanai atveras 73480. |

## 8. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 34292 Eliminate the Shadow Council | 72836 → 72836 | **Atvērts.** 73899 ir izvietoti, bet 72836 trūkst publikācijas. Vēl nevar apstiprināt 12 nogalināšanas pie īsti pieņemta 34292 vai saņēmēja parādīšanos. |
| 34294 The Fel Crystals | 73480 → 73480 | **Atvērts.** Pēc 34291 73480 ir abos galos. Nav 73480 izvietojuma vai trīs Fel Crystal 78652, 78653 un 78656 aktivizācijas secības. |
| 34295 To Capture Gul'dan | 73480 → 72874 | **Atvērts.** Pēc 34294 vajadzīga 74749 sastapšanās un 75933. Trūkst 73480/72874 parādīšanās, kā arī Gul’dan sākuma un noslēguma notikuma. [WoD maršruts](https://www.wow-pro.com/horde-grogond-source-code/) |
| 34392 Onslaught's End | — → 78558 | **Atvērts.** Darba area_queststart rāda 7025/7037; abi arhīvi rāda papildu 78558 piedāvājumu. 78558 saņēmējs ir kartē 1265 fāzē 3263. Jāpierāda īstais uzsākšanas ceļš un abu 82606/82607 smailu ieskaites. |
| 34403 Arcane Essence | 78513 → 78513 | **Atvērts.** Atrasti četri 110390 laupījuma avoti 78326, 78327, 78451 un 78452. 78513 nav izvietots. Jāatrod piedāvājuma fāze, kas atļauj sešu priekšmetu savākšanu un atlīdzību. |
| 34406 Caught In The Chaos | 78513 → 78513 | **Atvērts.** 78513 trūkst izvietojuma. Jāpārbauda šīs versijas sākums un astoņu 78442 ievainoto kalnraču ieskaites faktiskā darbība. |
| 34415 An'dure The Giant | 78513 → 78513 | **Atvērts.** 110418 avots ir izvietotais An’dure 78372. Piedāvātājam un saņēmējam 78513 trūkst darba izvietojuma, tāpēc abi kvesta galapunkti vēl nav pārbaudīti. |
| 34448 Kaelynara Sunchaser | 78513 → 78538 | **Servera zondē līdz atlīdzībai.** Elandra parādās savā fāzē. Pārbaudīti privātie aktieri, 78703 raktuvēs, īstā 78501 uzvara un atlīdzība pie Doruu. Jaunā aina gaida izvietošanu un klienta pārbaudi. [Jorune pārbaudes](talador-jorune-kaelynara-2026-12-14.md#raktuvju-ainas-atjauno%C5%A1ana-15-decembr%C4%AB) |
| 34513 WANTED: Razorpaw! | obj. 230303 → 79310 | **Līdz atlīdzībai.** Abas frakcijas. Bounty Board 230303/120958, īstais Razorpaw 79002/318585 un Pyxni 79310/318345. Aizbildņa izšķirošais sitiens ieskaitīja nogalināšanu īpašniekam, un Pyxni izsniedza atlīdzību vienreiz. |
| 34721 Seek Out the Seer | 79724 → 76665 | **Atvērts.** Abos Seer variantos saglabāti 79724 un 76665. Šeit vēl jāatrod 79724 otrā piedāvājuma publiskošanas nosacījums un saņēmēja fāze šim variantam. |

## 9. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 34723 Bonus Objective: Ironfist Harbor | — → — | **Līdz atlīdzībai.** Alliance. Apgabala piedāvājums, 30 orku, Kull’krosh 79588, Rezlorg 79651 un 12 sākotnējās 230653 kastes deva 73 zelta atlīdzību. Pārbaudīti spēlētāja un kontrolēta pavadoņa sitieni un atkārtota ieiešana. [Mērķi](https://www.wowhead.com/ptr-2/quest%3D34723/ironfist-harbor) |
| 34728 Bonus Objective: The Shimmer Moor | — → — | **Līdz atlīdzībai.** Alliance. Apgabala piedāvājums, astoņi 79658, viens 79681 un 14 priekšmeti 111559 no īstajām 230613 lādēm deva 57 zelta atlīdzību. Otrreizēja ieiešana to neatkārtoja. |
| 34732 Mulverick's Offer of Service | 79047 → 79047 | **Atvērts.** Mulverick 79047 nav izvietots. Jāatrod pēc iepriekšējās glābšanas atbilstošais ainas izsaukums, kas ļauj saņemt sekotāju. |
| 34747 The Honor of a Blademaster | 81790 → 81790 | **Atvērts.** 81790 darbojas piedāvājumā un nodošanā, bet nav izvietots. Trūkst pirmā frakcijas varianta personīgā aktiera parādīšanās pierādījuma. |
| 34761 Clear! | 79901 → 79901 | **Atvērts.** Seši 111637 ir saistīti ar izvietotu 79636 laupījumu. 79901 nav darba izvietojuma ne piedāvājumam, ne atlīdzībai. |
| 34770 The Honor of a Blademaster | 81790 → 81790 | **Atvērts.** Otram Blademaster variantam arī vajadzīgs 81790. Jāpierāda, kurš pretējās frakcijas stāsta nosacījums rāda tieši šo variantu un izraisa saņemšanas ainu. |
| 34776 Gatekeepers of Auchindoun | 79978 → 79978 | **Atvērts.** 79970 un 79977 ir prasītās uzvaras. Darba datos trūkst 79978 izvietojuma un apstiprinātas sākšanas secības šim variantam, kas atver abus dueļus. |
| 34777 Gatekeepers of Auchindoun | 79979 → 79979 | **Atvērts.** Otram variantam vajadzīgas tās pašas divas uzvaras, bet cita 79979 sasaiste. Jāpierāda 79979 parādīšanās un uzvaru ieskaite pareizajā quest log ierakstā. |
| 34806 Prune the Podlings | 74547 → — | **Atvērts.** Pēc 33263 piedāvājuma saite ir pie 74547. Jāpārbauda 15 72829 īstā ieskaite un žurnāla nodošanas pieprasījums šim variantam. |
| 34897 Rangari Roundup | 80378 → 73425 | **Atvērts.** Pieci 80387 ir slēptie Rangari. 73425 ir izvietots, bet nav 80378 piedāvātāja; jāatrod stāsta aktivizācija, kas nodrošina sākumu un šo piecu aktieru mijiedarbību. |

## 10. grupa

| Kvests | Darba piedāvājums → nodošana | Rezultāts |
|---|---|---|
| 34898 Ikky | 85320 → 85320 | **Atvērts.** 85320 ir piedāvātāja un saņēmēja saite bez darba izvietojuma. Jāpierāda, kurš iepriekšējais posms publicē šo Ikky versiju. |
| 34998 Talon Watch | 81770 → 80758 | **Atvērts.** Pēc 35611 81770 jāatver 115273 saņemšana. Vajadzīgs pierādīts priekšmeta piegādes solis un 80758 izvietojums tajā pašā stāsta progresā. |
| 35002 Sons of Sethe | 80758 → obj. 231184 | **Līdz atlīdzībai.** Abas frakcijas. Pēc 34999 un 35000 piedāvāja 80758/326363. No 80643 savākti seši 112336, un 231184/122639 tos patērēja, izsniedzot vienu atlīdzību. |
| 35013 Lithic's Gift | 86475 → 80834 | **Atvērts.** Pēc 35011 jādodas pie 80834 un jāiegūst 117493. Jāpārbauda īstā 86475 saruna, pārvietošanās ieskaite un kurā aktiera stāvoklī tiek izsniegta dāvana. |
| 35035 Seedbearers of Bad News | 81202 → 81202 | **Atvērts.** 167108 dod 82392 ieskaiti un ir paredzēta Ancient līķim. Jāpierāda 81202 izsniegtais sākums pēc 35880 un pieci atsevišķi dedzinājumi pirms atlīdzības. |
| 35083 Disrupt the Rituals | obj. 233263 → obj. 233263 | **Līdz atlīdzībai.** Abas frakcijas. Shamanstone 233263/139512 pēc 35232 vai 35372 piedāvāja kvestu. Divi katras grupas totemi 81190, 81705 un 81706 ar 163819 izsauca paredzēto SmartAI ieskaiti. Pēc sešām ieskaitēm Shamanstone izsniedza atlīdzību. |
| 35084 Silence the Call | obj. 233263 → obj. 233263 | **Līdz atlīdzībai.** Abas frakcijas. Pie tā paša Shamanstone aizbildņa izšķirošie sitieni ieskaitīja pieprasīto 81142 un desmit 83477 ieskaites no īstajiem šamaņiem. Atlīdzība saņemta pie Shamanstone. |
| 35087 The Nether Approaches | obj. 233263 → obj. 233263 | **Līdz atlīdzībai.** Abas frakcijas. Pēc 35085 pieņemts pie Shamanstone 233263/139512. Katrs no sešiem portāliem 231892/139519–139524 deva vienu ieskaiti. Saņemta viena atlīdzība. |
| 35101 Terror of Nagrand | 81195 → 81193 | **Atvērts.** 112620 avots ir izvietotais 80263, un 81193 saņēmējs ir darba datos. Trūkst 81195 piedāvājuma izvietojuma vai izsaukuma. |
| 35166 Ship Salvage | 77209 → 77209 | **Atvērts.** 77209 piedāvājums un nodošana ir trīs Lunarfall versijās. Laupījums 112696 ir pie 79205/81408 un objektos 231826/231851. Vēl vajadzīgs pārbaudīts ceļš pēc 34586 no garnizona līdz 15 priekšmetu nodošanai. |

## Darba vide un diagnostika

Dungara labojums `f5b8c7051` ielādēts darba būvē un datubāzē. Sākotnējie pretpiemēri pierādīja trūkstošo izvēli un pēc izvēles atjaunošanas trūkstošo ieskaiti. Pēc labojuma visi pieci maršruti izturēja pārbaudi. `worldserver` un `bnetserver` sasniedza gatavību un izslēdzās ar kodu 0. Darba MySQL palika ieslēgts. [Lidojumu pārbaudes](lunarfall-dungar-quest-flights-2026-12-13.md)

Sākotnējā objektu zondē nebija iekļauts 163819 iedarbības mērķu katalogs, un šaurāka ielāde izlaida daļu fāzēto 35002 laupījuma avotu. Pēc īsto mērķu un fāžu ielādes abi kvesti izturēja pārbaudi abām frakcijām. Zondes ielādes kļūda par tukšu NPC nodošanas tabulu atrisināta ar tvērumā iekļautu esošu kontroles saiti. Darba dati šajos gadījumos nebija jāmaina.

Galīgajās zondēs un darba serveru žurnālos nebija jaunu servera brīdinājumu vai kļūdu. Darba `Crashes` ir tukša, un `DBErrors.log` saglabāja 15 054 baitus. Izolētais MariaDB korekti izslēgts, un testa priekšmetu un atlīdzības ierakstu atlikums ir 0. Ar SHA-256 pārbaudīti 232 diagnostikas faili mapē `build-extractors/bin/Release/fixed/2026-12-13-draenor-open100/`. Dzēsti 13 pagaidu būves faili, atbrīvojot 816 094 164.0 baitus. Iepriekšējās darba būves atjaunošanas kopija saglabāta lokāli.
