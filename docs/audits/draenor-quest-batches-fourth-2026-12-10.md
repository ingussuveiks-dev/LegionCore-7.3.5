# Draenor 90.–100. līmeņa kvesti, nākamās desmit grupas

Atlasīti vēl 100 Draenor kvesti desmit grupās ar minimālo līmeni 90–100. Izslēgti iepriekšējo 10 × 10 tabulu kvestu ID un agrāk auditētās ķēdes. Līdz atlīdzībai serverī pārbaudīti 24 kvesti, kopā 26 piedāvājuma ceļi. Pārējiem 76 tabulā norādīti avoti un vajadzīgās pārbaudes. Darba dati nolasīti tikai lasāmā MySQL sesijā.

Katram ID salīdzinātas sākšanas un nodošanas saites ar abu vietējo TrinityCore arhīvu rindām. TDB 735.00 un 12.1.0.26091 atlasītajiem kvestiem satur vienādas 201 sākšanas un nodošanas saites. Skaitlis pie aktiera vai objekta norāda tā statisko izvietojumu skaitu 1116 kartē. Nulle atstāj atvērtu izsaukšanas, instances vai aizstājēja ceļu. Fāzētām, izsauktām un instancēs esošām lomām vajadzīgs atbilstošais stāsta solis. Mērķu saraksti un priekšmetu tiešie laupījuma avoti nolasīti no darba MySQL. Norādītajiem laupījuma kandidātiem vēl jāpārbauda īstā paņemšana, nosacījumi un iespējamie stāsta aizvietotāji. Pārbaude līdz atlīdzībai norādīta tikai rindās, kur servera zonde izpildīja pieņemšanu, visus mērķus un nodošanu.

## 1. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 34717 Operation: Just Arrowhead | 79722 (1 v.) → 79576 (1 v.) | NPC 79744 × 15 (30 v.) caur 79753 (9 v.), 79755 (4 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 34682. Rangari Ogir piedāvājums, 15 Telaar ieskaites un atlīdzība pie Rangari D’kaan. [Kvesta audits](nagrand-operation-just-arrowhead-2026-12-10.md) |
| 34720 Operation: Just Arrowhead | 79576 (1 v.) → 79576 (1 v.) | NPC 79744 × 15 (30 v.) caur 79753 (9 v.), 79755 (4 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 34682. Garnizona alternatīva, 15 Telaar ieskaites un atlīdzība pie Rangari D’kaan. [Kvesta audits](nagrand-operation-just-arrowhead-2026-12-10.md) |
| 33689 Plant Pruning | 81731 (1 v.) → 85089 (1 v.) | NPC 81721 × 12 (28 v.) caur 81769 (12 v.) | Pārbaudītas visas 12 ieskaites no Dionor Seedpriest un Primal Growth. Kvests paliek nepabeigts ar aktīvu notikuma prasību. Legion 7.3.5 burvestība 152565 norāda uz 33689, bet darba datos tās sākotnējais izraisītājs nav atrasts. [Kvesta mērķi](https://www.wowhead.com/quest%3D33689/plant-pruning) |
| 33722 Too Many Irons in the Fire | 75806 (1 v.) → 75958 (1 v.) | NPC 75752 × 15 (19 v.) caur 75815 (43 v.), 75747 (25 v.), 75749 (21 v.), 75753 (20 v.), 80303 (19 v.), 80313 (12 v.), 75745 (7 v.), 77024 (3 v.), 77023 (2 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 33754 ieskaitīja 15 Iron Horde pretiniekus un nodeva pie Durotan. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34122 Ogre Diplomacy | 75389 (1 v.) → 75389 (1 v.), 77580 (1 v.) | NPC 77352 × 10 (16 v.) caur 77402 (16 v.), 77362 (8 v.), 77351 (1 v.), 77350 (1 v.), 77349 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 34326 ieskaitīja 10 Ango’rosh un saņēma atlīdzību pie Liadrin. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34144 Retribution for the Light | 75389 (1 v.) → 75389 (1 v.), 77580 (1 v.) | NPC 77489 × 15 (0 v.) caur 79110 (18 v.), 77548 (17 v.), 77541 (17 v.), 79125 (16 v.), 79187 (10 v.), 77490 (10 v.), 79127 (4 v.), 88961 (4 v.), 77563 (3 v.), 77528 (2 v.), 77574 (2 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 34092 ieskaitīja 15 Gul’rok dēmonus un saņēma atlīdzību pie Liadrin. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34407 Holding the Line | 75119 (1 v.) → 75119 (1 v.) | NPC 76883 × 15 (12 v.) caur 78457 (24 v.), 78455 (17 v.), 78432 (10 v.), 78202 (8 v.), 78458 (6 v.), 78433 (3 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance atsevišķi pārbaudīti abi 34981 un 34711 atzari līdz 15 dēmonu ieskaitei un atlīdzībai. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34418 Holding the Line | 75121 (1 v.) → 75121 (1 v.) | NPC 76883 × 15 (12 v.) caur 78457 (24 v.), 78455 (17 v.), 78432 (10 v.), 78202 (8 v.), 78458 (6 v.), 78433 (3 v.) | **Pārbaudīts līdz atlīdzībai.** Horde nepieciešams 34696 un viens no 34971 vai 34712. Abi atzari izgāja līdz atlīdzībai pie Liadrin. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34572 Obliterating Ogres | 79282 (1 v.) → 81144 (1 v.) | NPC 79023 × 15 (19 v.) caur 79070 (23 v.), 79022 (9 v.), 79650 (6 v.), 79107 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 35148 ieskaitīja 15 ogres un saņēma izvēlēto atlīdzību pie Mirana. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34803 Send Them Running | 79921 (1 v.) → 79921 (1 v.) | NPC 80053 × 1 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 34766 uzveica Vicegnaw un saņēma izvēlēto atlīdzību. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |

## 2. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 34804 Not In Your House | 79963 (1 v.) → 79963 (1 v.) | NPC 80058 × 1 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 34773 uzveica Ripgut 80058, sākotnējais izvietojums 1000017, un saņēma izvēlēto atlīdzību. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34826 The Friend of My Enemy | 80003 (1 v.) → 80003 (1 v.) | NPC 80191 × 15 (27 v.) caur 80205 (16 v.), 80197 (10 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 34818 ieskaitīja 15 Burning Blade pretiniekus pie Hallvalor. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34915 I Help Ya Kill Dem | 80429 (1 v.) → 80429 (1 v.) | NPC 79744 × 12 (30 v.) caur 79753 (9 v.), 79755 (4 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 34914 ieskaitīja 12 Warsong spēkus pie Telaar. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34950 Dreadpiston | 75958 (1 v.) → 75959 (2 v.) | NPC 80576 × 1 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 33722 un 35226 uzveica Dreadpiston un saņēma atlīdzību pie Durotan. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34952 The Friend o' My Enemy | 79954 (1 v.) → 79954 (1 v.) | NPC 80191 × 15 (27 v.) caur 80205 (16 v.), 80197 (10 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 34769 ieskaitīja 15 Burning Blade pretiniekus un nodeva pie Hansel Heavyhands. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34995 Botani Beatdown | 80865 (1 v.) → 80865 (1 v.) | NPC 80606 × 5 (45 v.) caur 80766 (6 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 33788 ieskaitīja piecus Botani un nodeva pie Tarenar Sunstrike. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34996 Rotting Riverbeasts | 80859 (1 v.) → 80859 (1 v.) | NPC 80752 × 5 (84 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance ieskaitīja piecus Blooming Mandragora un saņēma izvēlēto atlīdzību pie Rangari Duula. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 35155 Obliterating Ogres | 79281 (1 v.) → 81361 (1 v.) | NPC 79023 × 15 (19 v.) caur 79070 (23 v.), 79022 (9 v.), 79650 (6 v.), 79107 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 35150 ieskaitīja 15 ogres un saņēma izvēlēto atlīdzību pie Dalgorsh. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 35227 Ogre Diplomacy | 75392 (1 v.) → 75392 (1 v.), 77581 (1 v.) | NPC 77352 × 10 (16 v.) caur 77402 (16 v.), 77362 (8 v.), 77351 (1 v.), 77350 (1 v.), 77349 (1 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 34508 ieskaitīja 10 Ango’rosh un saņēma atlīdzību pie Maladaar. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 35254 Retribution for the Light | 75392 (1 v.) → 75392 (1 v.), 77581 (1 v.) | NPC 77489 × 15 (0 v.) caur 79110 (18 v.), 77548 (17 v.), 77541 (17 v.), 79125 (16 v.), 79187 (10 v.), 77490 (10 v.), 79127 (4 v.), 88961 (4 v.), 77563 (3 v.), 77528 (2 v.), 77574 (2 v.) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 34092 ieskaitīja 15 Gul’rok dēmonus un saņēma atlīdzību pie Maladaar. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |

## 3. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 35400 The Infested | 74593 (3 v.) → 74593 (3 v.) | NPC 81617 × 6 (25 v.) caur 82841 (7 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 36474 ieskaitīja sešus oriģinālos Infested Orc vai Infested Behemoth. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 35879 Safety Measures | 82713 (1 v.) → 82713 (1 v.) | NPC 82722 × 15 (5 v.) caur 82728 (20 v.), 83444 (13 v.), 82726 (9 v.), 83436 (5 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pārbaudīja 15 ieskaites no piecām purva pretinieku veidnēm un nodeva pie Mixxy Weldblast. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 37296 A Lack of Wasps | 83463 (1 v.) → 83463 (1 v.) | NPC 84866 × 8 (11 v.) caur 84865 (14 v.) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 37326 ieskaitīja astoņas Widow Wasp un nodeva pie Dusk-Seer Irizzar. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 33730 Engineering Her Demise | 75941 (1 v.), 75968 (0 v.) → 75959 (2 v.) | NPC 75986 × 1 (1 v., tikai fāzēti) | **Pārbaudīts līdz atlīdzībai.** Horde pēc 33729. Pārbaudīta Ketya fāze 4231, nāve un atlīdzība pie Durotan. Shredder pāreja jāizspēlē klientā. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 34098 Engineering Her Demise | 75874 (1 v.), 75968 (0 v.) → 75803 (2 v.) | NPC 75986 × 1 (1 v., tikai fāzēti) | **Pārbaudīts līdz atlīdzībai.** Alliance pēc 34097. Pārbaudīta Ketya fāze 4231, nāve un atlīdzība pie Maraad. Shredder pāreja jāizspēlē klientā. [Kvesta audits](draenor-campaign-combat-2026-12-10.md) |
| 35797 The Ebon Hunter | 82786 (1 v.) → 82786 (1 v.) | priekšmets 113441 × 1 | Darba laupījuma kandidāti priekšmetam 113441 no NPC 82933. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 35878 Safety Measures | 82759 (0 v.) → 82759 (0 v.) | NPC 82722 × 15 (5 v.) caur 82728 (20 v.), 83444 (13 v.), 82726 (9 v.), 83436 (5 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 35883 The Fists of Vaandaam | Jāizseko saite → 79337 (3 v., fāzēts) | Saruna vai stāsta notikums | Jāizseko faktiska piedāvājuma aktivizēšana. |
| 36037 A Centurion Without a Cause | Jāizseko saite → 83820 (2 v.) | Saruna vai stāsta notikums | Jāizseko faktiska piedāvājuma aktivizēšana. |
| 36183 Admiral Taylor | 82278 (1 v., fāzēts), 82293 (0 v.) → 82375 (0 v.) | NPC 82379 × 1 (0 v.), NPC 82314 × 1 (0 v.), NPC 82320 × 1 (1 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Darba pieņemšanas nosacījumi 8/35407, 8/35408. |

## 4. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 36353 For Old Times' Sake | 85080 (0 v.) → 85080 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36443 Laying Dionor to Rest | 82302 (1 v.) → 82302 (1 v.) | NPC 82384 × 1 (0 v.) | Birchus 82302 saites un izvietojums ir datos. `82384` ieskaitei nav atrasta saite uz rituāla izpildi. Jāapstiprina rituāla sākums, faktiskā norise un nodošana. |
| 36518 The True Path | 79978 (0 v.) → 79978 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36519 The True Path | 79979 (0 v.) → 79979 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36522 Solidarity in Death | 85777 (0 v.) → 85777 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36564 Tangleheart | Jāizseko saite → Jāizseko saite | NPC 82322 × 15 (22 v.), objekts 235903 × 10 (0 v.), NPC 82372 × 1 (1 v.) | Jāizseko mērķa darbība 82322, 235903, 82372. |
| 36566 Stonemaul Arena | Jāizseko saite → Jāizseko saite | NPC 75819 × 20 (28 v.) caur 75835 (19 v.), NPC 79623 × 1 (1 v.), NPC 79621 × 1 (1 v.), NPC 79626 × 1 (1 v.), objekts 235916 × 15 (27 v.) | Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 36632 The Secrets of Gorgrond | 86088 (1 v.) → 80978 (4 v.) | saruna 84507 × 1 (0 v.) | Jāizseko mērķa darbība 84507. |
| 36711 Abu'gar | 82746 (1 v.) → 82746 (1 v.) | priekšmets 114245 × 1, priekšmets 114243 × 1, priekšmets 114242 × 1 | Darba laupījuma kandidāti priekšmetam 114245 no objekta 233642. Darba laupījuma kandidāti priekšmetam 114243 no objekta 233506. Darba laupījuma kandidāti priekšmetam 114242 no objekta 233157. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 36813 Subversive Infestation | 84889 (0 v.) → 84889 (0 v.) | priekšmets 117436 × 3, priekšmets 117434 × 1, priekšmets 117435 × 1 | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |

## 5. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 36832 Get the Xuk Outta Here! | 85980 (0 v.) → 85980 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36833 May I Be of Service? | 85278 (0 v.) → 85278 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36861 Pinchwhistle Gearworks | 86589 (0 v.) → 81109 (1 v., fāzēts) | NPC 85577 × 1 (0 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 36862 Pinchwhistle Gearworks | 86614 (0 v.) → 81109 (1 v., fāzēts) | NPC 85577 × 1 (0 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 37125 A Rare Find | 87393 (1 v.) → 87393 (1 v.) | priekšmets 118100 × 1 | Darba laupījuma kandidāti priekšmetam 118100 no NPC 86731, NPC 86748, NPC 86768 un vēl 13. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 37276 Standing United | 88179 (0 v.) → 88173 (0 v.), 88179 (0 v.) | Saruna vai stāsta notikums | Darba papildu saites creature_questender 88173. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 37281 Standing United | 88195 (0 v.) → 88193 (0 v.), 88195 (0 v.) | Saruna vai stāsta notikums | Darba papildu saites creature_questender 88193. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 37287 Cleaning House | 84291 (0 v.) → 84291 (0 v.) | NPC 88229 × 1 (1 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 37292 Not In Your Army | 84292 (0 v.) → 84292 (0 v.) | NPC 88234 × 1 (1 v.) | Jāpārbauda trūkstošā aktiera izsaukums vai fāze. |
| 37293 Clearing the Mist | 88240 (1 v.) → 88240 (1 v.) | NPC 84425 × 8 (12 v.), priekšmets 118943 × 1 | Darba laupījuma kandidāti priekšmetam 118943 no NPC 84403. Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |

## 6. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 37332 Fungal Bundle | Jāizseko saite → 81324 (1 v.) | priekšmets 119317 × 1 | Darba laupījuma kandidāti priekšmetam 119317 no NPC 82318. |
| 38428 A Fel Puppy Of My Own | Jāizseko saite → 90426 (0 v.) | Saruna vai stāsta notikums | TDB papildu saites creature_queststarter 90426. Jāpārbauda trūkstošā aktiera izsaukums vai fāze. Jāizseko faktiska piedāvājuma aktivizēšana. |
| 39432 Unknowable Power | 95424 (0 v.) → 95424 (0 v.) | priekšmets 128346 × 1 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 39433 Unseen Influence | 95424 (0 v.) → 95424 (0 v.) | priekšmets 128346 × 10 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 39523 Continue the Domination | Jāizseko saite → 82909 (0 v.) | kritērijs 46095 × 1, NPC 95099 × 4 (0 v.) | Jāizseko mērķa darbība 46095, 95099. |
| 39570 Secrets of the Shadow Council | 90974 (0 v.) → 90974 (0 v.) | priekšmets 128432 × 20 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 39571 Disarming Sha'naar | 90974 (0 v.) → 90974 (0 v.) | priekšmets 128433 × 8 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. Jāpārbauda objekta lietošana attiecīgajā fāzē. |
| 39573 Harnessing Their Power | 90974 (0 v.) → 90974 (0 v.) | priekšmets 128434 × 1 | Jāpārbauda paņemšana, atmešana un atkārtota pieņemšana. |
| 32783 Ga'nar's Vengeance | 70860 (3 v., fāzēts) → 70909 (1 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 32794 Wrath of Gronn | 70910 (1 v., fāzēts) → 70941 (2 v., fāzēts) | NPC 74162 × 3 (0 v.) | Jāatrod mērķa 74162 izsaukums vai ieskaites avots 1116 kartē. |

## 7. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 32795 The Eldest | 70941 (2 v., fāzēts) → 70941 (2 v., fāzēts) | NPC 70863 × 1 (1 v., tikai fāzēti), NPC 74006 × 1 (0 v.), NPC 70941 × 1 (2 v., tikai fāzēti) | Jāatrod mērķa 74006 izsaukums vai ieskaites avots 1116 kartē. |
| 32796 To the Garrison | 70941 (2 v., fāzēts) → 74163 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 32929 They Rely on Numbers | 74222 (3 v., fāzēts) → 74223 (1 v., fāzēts) | NPC 71647 × 15 (54 v.) caur 74154 (45 v.), 74160 (40 v.), 70898 (11 v.), 74205 (8 v.), 78665 (3 v.), 71669 (1 v.), 78662 (1 v.), 78688 (1 v.), 78700 (1 v.), 74944 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 32989 Securing the South | 70860 (3 v., fāzēts) → 72274 (3 v., fāzēts) | Saruna vai stāsta notikums | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 32990 They Who Held Fast | 72274 (3 v., fāzēts) → 72274 (3 v., fāzēts) | NPC 72380 × 1 (1 v.), NPC 72383 × 1 (1 v.), NPC 72381 × 1 (1 v.), NPC 72449 × 1 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 32991 Into the Boneslag | 72274 (3 v., fāzēts) → 72274 (3 v., fāzēts) | NPC 72400 × 1 (1 v.), NPC 72399 × 1 (1 v., tikai fāzēti), NPC 72494 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 32992 Moving Target | 72274 (3 v., fāzēts) → 72274 (3 v., fāzēts) | NPC 72865 × 1 (0 v.) | Jāatrod mērķa 72865 izsaukums vai ieskaites avots 1116 kartē. |
| 32993 The Strength of Our Bonds | 72274 (3 v., fāzēts) → 72373 (1 v., fāzēts) | NPC 72373 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33010 The Iron Wolf | 74163 (0 v.) → 76720 (1 v.) | NPC 74225 × 1 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33059 The Fate of Karabor | 79043 (3 v., fāzēts) → 79043 (3 v., fāzēts) | NPC 79802 × 1 (0 v.), NPC 79803 × 1 (0 v.) | Jāatrod mērķa 79802 izsaukums vai ieskaites avots 1116 kartē. Jāatrod mērķa 79803 izsaukums vai ieskaites avots 1116 kartē. |

## 8. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33070 Think of the Children! | 80196 (2 v., fāzēts) → 74043 (1 v., fāzēts) | NPC 62769 × 1 (1 v., tikai fāzēti), NPC 64224 × 1 (1 v., tikai fāzēti), NPC 71502 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33077 A Grandmother's Remedy | 71641 (1 v.) → 71641 (1 v.) | priekšmets 110723 × 6 | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33078 The Dark that Blinds Us | 74121 (1 v.) → 74121 (1 v.) | NPC 73473 × 1 (0 v.), NPC 75106 × 1 (0 v.), NPC 75108 × 1 (0 v.), NPC 75107 × 1 (0 v.) | 7.3.5 burvestības 147737, 147738, 147742 un 147743 dod četru klinšu ieskaites. Jāpārbauda katras ieskaites ierosināšana no tās oriģinālā akmens un atbilstošās redzamības. |
| 33080 Going Undercover | 73425 (1 v.) → 74877 (1 v., fāzēts) | NPC 73747 × 1 (0 v.), NPC 73750 × 1 (0 v.), NPC 73861 × 1 (0 v.), NPC 79325 × 1 (0 v.), NPC 73106 × 1 (1 v.) | Jāatrod mērķa 73747 izsaukums vai ieskaites avots 1116 kartē. Jāatrod mērķa 73750 izsaukums vai ieskaites avots 1116 kartē. Jāatrod mērķa 73861 izsaukums vai ieskaites avots 1116 kartē. Jāatrod mērķa 79325 izsaukums vai ieskaites avots 1116 kartē. |
| 33081 Escape From Shaz'gul | 74877 (1 v., fāzēts) → 76067 (1 v., fāzēts) | NPC 73412 × 1 (0 v.), NPC 73986 × 1 (0 v.) | Jāatrod mērķa 73412 izsaukums vai ieskaites avots 1116 kartē. Jāatrod mērķa 73986 izsaukums vai ieskaites avots 1116 kartē. |
| 33083 On the Offensive | 81176 (1 v., fāzēts) → 77282 (2 v., fāzēts) | NPC 74373 × 15 (29 v.) caur 80788 (12 v.), 80787 (10 v.), 74374 (7 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33084 The Big Haul | 74233 (1 v.) → 74233 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33119 Slavery and Strife | 78222 (1 v., fāzēts) → 72890 (1 v.) | NPC 72830 × 5 (13 v., tikai fāzēti), NPC 72890 × 1 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33145 Grimfrost Hill | Jāizseko saite → Jāizseko saite | NPC 73284 × 3 (11 v.), NPC 72953 × 8 (11 v.) caur 72955 (22 v.), 72987 (4 v.), 75235 (1 v.), 73032 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33255 The Righteous March | 75145 (2 v., fāzēts), 77312 (0 v.) → 72413 (1 v., fāzēts) | NPC 72458 × 1 (0 v.) | Jāatrod mērķa 72458 izsaukums vai ieskaites avots 1116 kartē. |

## 9. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33271 Game of Thorns | 73877 (1 v., fāzēts) → 76748 (1 v., fāzēts) | NPC 73888 × 1 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33344 Armed and Dangerous | 75186 (3 v., fāzēts) → 75177 (2 v., fāzēts) | NPC 76238 × 10 (5 v., tikai fāzēti) caur 76547 (8 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33408 Great Balls of Fire! | 75177 (2 v., fāzēts) → 75186 (3 v., fāzēts) | NPC 73994 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33410 The Butcher of Bladespire | 75186 (3 v., fāzēts) → 75186 (3 v., fāzēts) | NPC 74254 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33412 Mopping Up | 81678 (1 v., fāzēts) → 74635 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33467 The Fall of the Warlord | 74635 (1 v.) → 81678 (1 v., fāzēts) | NPC 73763 × 1 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33468 Save Wolf Home | 70860 (3 v., fāzēts) → 74651 (1 v., fāzēts) | NPC 81666 × 1 (0 v.), NPC 74700 × 1 (2 v., tikai fāzēti), NPC 74708 × 1 (2 v.), NPC 74702 × 1 (2 v., tikai fāzēti), NPC 74329 × 15 (88 v., tikai fāzēti) caur 76289 (23 v.), 74514 (13 v.), 78304 (10 v.), 78365 (8 v.), 78073 (6 v.) | Jāatrod mērķa 81666 izsaukums vai ieskaites avots 1116 kartē. |
| 33469 The Farseer | 74651 (1 v., fāzēts) → 74272 (1 v., fāzēts) | NPC 74653 × 1 (1 v., tikai fāzēti) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. Darba pieņemšanas nosacījumi 8/33468, 8/33807. |
| 33470 Pool of Visions | 74272 (1 v., fāzēts) → 74272 (1 v., fāzēts) | NPC 76207 × 1 (0 v.) | Jāatrod mērķa 76207 izsaukums vai ieskaites avots 1116 kartē. |
| 33473 Back to Bladespire Citadel | 74272 (1 v., fāzēts) → 70860 (3 v., fāzēts) | NPC 24378 × 1 (0 v.) | Jāatrod mērķa 24378 izsaukums vai ieskaites avots 1116 kartē. |

## 10. grupa

| Kvests | Darba sākums → nodošana | Darba mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 33493 Return to the Pack | 72940 (1 v.) → 74163 (0 v.) | Saruna vai stāsta notikums | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33526 These Colors Don't Run | 70860 (3 v., fāzēts), 76240 (2 v., fāzēts) → 74273 (1 v., fāzēts) | NPC 75098 × 8 (0 v.) | Jāatrod mērķa 75098 izsaukums vai ieskaites avots 1116 kartē. |
| 33527 Last Steps | 75177 (2 v., fāzēts) → 75188 (0 v.) | NPC 75101 × 1 (0 v.), NPC 74105 × 1 (1 v., tikai fāzēti) | TDB papildu saites creature_questender 70860. |
| 33530 Nightmare in the Tomb | 76790 (1 v.) → 75119 (1 v.), 75121 (1 v.) | NPC 75112 × 1 (0 v.), NPC 76745 × 1 (1 v.) | Tagar 76745 izvietojums un burvestību 154933 un 158793 ieskaites 75112 saite ir datos. Jāpārbauda īstā rituāla izraisīšana un aina pirms Tagar sakaušanas un kvesta nodošanas. |
| 33533 The Secrets of Gorgrond | 73395 (5 v., fāzēts) → 80978 (4 v.) | saruna 81103 × 1 (0 v.) | Jāatrod mērķa 81103 izsaukums vai ieskaites avots 1116 kartē. |
| 33548 We Die Laughing! | 76987 (1 v., fāzēts) → 74606 (2 v., fāzēts) | priekšmets 107338 × 5 | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33580 The Purge of Veil Shadar | 75288 (1 v.) → 75288 (1 v.) | NPC 75336 × 8 (8 v.) caur 75337 (8 v.) | SmartAI darbību saraksts 7533600 dod 75336 ieskaiti. Jāpārbauda visi astoņi izsaukumi, privātā evakuācija un nodošana pie Shadow-Sage Iskar. |
| 33593 A Flare for the Dramatic | 74594 (4 v.) → 74594 (4 v.) | NPC 85147 × 1 (1 v., tikai fāzēti) | Penny’s Flare Gun 115534 norādīta pieņemšanas datos, un 170555 efekts dod 85147. Jāpārbauda signālraķetes lietošana Deadgrin, signāla norise un atgriešanās pie Durotan. |
| 33622 To the Slaughter | 75186 (3 v., fāzēts) → 75177 (2 v., fāzēts) | NPC 73469 × 10 (22 v.) caur 75240 (23 v.), 74746 (18 v.), 74697 (18 v.), 72833 (15 v.), 73371 (15 v.), 73698 (12 v.), 75057 (12 v.), 76706 (11 v.), 73373 (10 v.), 73470 (7 v.), 72752 (6 v.), 73472 (5 v.), 75500 (4 v.), 73490 (3 v.), 73555 (2 v.), 72873 (1 v.), 80948 (1 v.), 80949 (1 v.), 74704 (1 v.), 74707 (1 v.), 73676 (1 v.), 74706 (1 v.), 74986 (1 v.), 74254 (1 v.), 74105 (1 v.), 73763 (1 v.) | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |
| 33633 Rooter the Ravenous | 75593 (1 v.) → 75593 (1 v.) | Saruna vai stāsta notikums | Jāpārbauda mērķu faktiskā ieskaite un atlīdzība. |

## Serveri un diagnostika

Pēc *Operation: Just Arrowhead* migrācijas abi kanoniskie serveri sasniedza gatavību un tika korekti izslēgti ar izejas kodu 0. Darba MySQL apstiprināja migrāciju `2026_12_10_21_operation_just_arrowhead.sql`. Abi izpildfaili saglabāja sākotnējo SHA-256. `Crashes` palika tukšs un `DBErrors.log` garums palika 14 337 baiti. Izolētā MariaDB sesija arī korekti izslēdzās bez brīdinājumiem.

Diagnostika un izdzēsto artefaktu saraksts ar SHA-256 glabājas ignorētajā `build-extractors/bin/Release/fixed/2026-12-10-draenor-quest-batches-fourth/`. Dzēsti četri pabeigtās zondes būvējuma faili, atbrīvojot 192 706 362 baitus. Pēc tīrīšanas vēlreiz pārbaudīti kanoniskie faili. [Kaujas un fāžu pārbaudes](draenor-campaign-combat-2026-12-10.md)
