# Draenor 90.–100. līmeņa kvesti — 92 šķēršļu turpinājums

Pārskatīti visi 92 atvērtie kvesti. Serverī līdz atlīdzībai apstiprināti **31 kvesti pa 42 frakciju maršrutiem**. **61 kvestiem** tabulā ierakstīts konkrētais atlikušais solis. [Iepriekšējā atlase](draenor-quest-batches-next-rotation3-2026-12-12.md)

## Pārbaudes un avoti

Pārbaudīti darba pasaules dati, atbilstošie 26972 klienta DB2 efekti, vietējais TrinityCore un TDB 735.00 un 12.1 arhīvi. Abos vēsturiskajos arhīvos atrastas 152 šo 92 kvestu mērķu rindas. Vietējā pakešu materiālā šīs kārtas atlikušajiem soļiem jauns 7.3.5 ieraksts netika atrasts. Ceļvežu 2018. gada redakcijā katram kvestam atrasts vismaz viens atbilstošs maršruta ieraksts. Apraksti palīdz pārbaudīt darbību secību, bet daudzi tajos nosauktie notikumi un aktieri vēl jāsasaista ar 7.3.5 avotu. [WoD ceļvežu redakcija](https://github.com/Ludovicus-Maior/WoW-Pro-Guides/tree/1e9444b9f3bda33388c38692e76fdeab76b1f3e4/WoWPro_Leveling)

Atlīdzība ieskaitīta tabulā, kad servera izolētā pārbaudē izdevās pieņemšana, īstās mērķa darbības un atlīdzības izvēle caur parasto kvestu apstrādi. Iepriekšējo kvestu atlīdzības stāvoklis izmantots, lai atsevišķi pārbaudītu konkrēto kvestu. Klienta attēlojums, ainas un faktiskā pārvietošanās vēl jāpārbauda spēlē.

- *A Flare for the Dramatic* pārbaudītajos video kadros no 0:00 līdz 0:30 redzama pieiešana pie Deadgrin vārtiem, raķete un sekojošā Durotana saruna. Ārpus apgabala serveris paredzēti noraidīja raķeti. Apgabalā 6877 abas frakcijas sasniedza atlīdzību. [Izspēles ieraksts](https://www.youtube.com/watch?v=bhtGFgjYBak)
- *Curing With Force* zondē pēc mērķa stāvokļa atjaunināšanas dabiskais serums darbojās uz sešiem mērķiem ar 20% veselības. Abas frakcijas saņēma atlīdzību. Agrīnā zondē mērķa aura nebija atjaunota, un serveris pamatoti noraidīja lietošanu. [Kvesta teksts](https://warcraft.wiki.gg/wiki/Curing_With_Force)
- Pirmajos mijiedarbības mēģinājumos zondē trūka 80265 ceļa ielādes un bija lieks Lidojuma vadības klikšķa filtrs. Tīrajā atkārtotajā pārbaudē ielādēti īstie ceļi un izmantots 231657 slēdzis. Paroļu sarunām Skettis salīdzināta ceļveža secība. [Spires of Arak ceļvedis](https://www.wow-pro.com/neutral-spires-of-arak-guide-source/)
- *Ambassador to the Ancient* dialoga labojums publicēts atsevišķi ar kommitu bf8d408f4. Pēdējās atbildes ieskaite pārbaudīta arī 36437, kas neietilpst šajos 92. [Atsevišķais audits](birchus-ambassador-2026-12-12.md)

## 1. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 33721 | Gazlowe's Solution | **Līdz atlīdzībai.** Horde | Stāvot pie krājuma, piestātnes un smēdes un ievērojot 107899 atdzišanu, 152958 izsauca 75880 un deva visas trīs ieskaites. Pārbaudīta nodošana pie Gazlowe. [Horde Talador ceļvedis](https://www.wow-pro.com/horde-talador-guide-source/) |
| 34814 | Making Acquaintances | **Atvērts.** | Khadgar 80142 pieņemot izsauc personīgo 80182. Atrasti abi ceļa posmi 80182/8018200 un 161751 portāla solis. 230872 deva 80166, taču tas ir Ley Portal lidojums, un šajā zondē nebija atlīdzības. Jāpabeidz 80182 maršruts un jālieto tā izsauktais portāls. |
| 34840 | Dropping Bombs | **Atvērts.** | 112091 ar zemes mērķi izsauca 162334 → 162333 → 162332 pie 80237. Zondē triecienam sekoja 0 bojājumu, un 177457 ieskaite neparādījās. WoD video kadros 0:17, 0:35 un 0:48 redzamas visas trīs ieskaites kopā ar trieciena paziņojumu, 1:00–1:23 redzama Horde virve labajā pusē un Morketh otrā pusē. Jāpiesaista 177457/177468/177469 faktiskajai darbībai. [Izspēles ieraksts](https://www.youtube.com/watch?v=fsY23sDWyC0) |
| 35102 | Unleashed Steel | **Atvērts.** | Pieņemšanai jāizsauc personīgais 79968 ar 161420. Atrasts piecu punktu maršruts un ieskaite pēdējā punktā. Zondei 79968 pēc pieņemšanas nebija spēlētāja izsaukumu sarakstā. |
| 33059 | The Fate of Karabor | **Atvērts.** | 111591/161135 dod iedzeršanas ieskaiti 79802. Pēc Velen un Yrel pārejām, Krull kaujas un fināla jānotiek 161144 ieskaitei 79803. Vajadzīga īstā scenārija pāreja un fināla ainas saite. |

## 2. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 33070 | Think of the Children! | **Atvērts.** | Hakaam un Rastaak jāsatiek degošajās būdās. Ariaana ceļam saistīts In Need of a Hero. Jāpārbauda visi trīs atsevišķie glābšanas notikumi un atgriešanās pie 74043. |
| 33080 | Going Undercover | **Atvērts.** | Sylene jādod maskējums pirms četrām spridzināšanas vietām. 150459 atrasts četru vietējo aktieru SmartAI. Jāpārbauda maskējuma 73106, sprāgstvielu objektu un atkārtotas maskēšanās virkne. |
| 33081 | Escape From Shaz'gul | **Atvērts.** | Yrel vispirms jāiedrošina ar divām sarunas izvēlēm. Jāpārbauda 73412, pavadīšana ārā no Shaz'gul, uzbrukumu viļņi un 73986. |
| 33255 | The Righteous March | **Atvērts.** | Pirmais solis ir Maraad saruna. Jāpārbauda Naaru's Retribution transporta spēja uz Iron Horde mērķiem un 72458 ieskaite pie Karabor. |
| 33263 | Gloomshade Grove | **Atvērts.** | Zobens 224229 un vairogs 223720 ir izvietoti. Phlox 74681/74687/74686 trūkst sarunu darbību. Jāpiesaista pieturas, 74193 mūlis un Jarrod izsauktais 74244 alā. |
| 33837 | Darkness Falls | **Atvērts.** | Vispirms jāienāk Waning Crescent, tad jāatrod Ner'zhul. Jāpārbauda 82283, atrastā 76450 un fāzētā 76172 kauja pēc četriem priekšnoteikumiem. |
| 34054 | The Dark Side of the Moon | **Atvērts.** | Terases ierašanās 73313 jāseko Velen/Yrel sarunai un Arkeddon kaujai 74632. Vajadzīgs īstais pārejas ierosinātājs un dzīvais kaujas aktieris. |
| 34582 | Finding a Foothold | **Atvērts.** | Pieņemšanas 160856 ir vairāku burvestību un Velen gājiena ķēde. Jāpārbauda tā no 79206 līdz Lunarfall Ruins un 79697. |
| 34583 | For the Alliance! | **Atvērts.** | Banneris 230280/131831 un divi SmartAI ieskaites avoti ir datos. Zondē karoga klikšķis neizdeva pilnu 84778/79433 secību. Jāpārbauda karoga stāvoklis pēc 34582 un portāla atvēršana. |

## 3. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 34847 | Forbidden Love | **Atvērts.** | Kral'za atrašanās vietas 80252 jāseko Dol'mak 80250 kaujai un viņa nāvē izsauktajai 76295. Jāpārbauda alas ierašanās un vēlākais izsaukums. |
| 35014 | Blademoon Bloom | **Līdz atlīdzībai.** Alliance | Rangari Arepheon 80635 sākotnējam sveicienam seko 80781 ieskaite un atlīdzība. |
| 35070 | Shut 'er Down | **Līdz atlīdzībai.** Alliance | Override Lever 231657 izvietojuma 118898 lietošana deva 81506 un ļāva nodot pie Hataaru. |
| 35093 | The Dark Side of the Moon | **Atvērts.** | Tas pats Arkeddon ceļš kā 34054. Atsevišķi jāpārbauda 35093 uzņemšana, fāze un abas ieskaites. |
| 32794 | Wrath of Gronn | **Atvērts.** | Jāatbrīvo trīs Captive Gronn. Darba 71646 tuvuma rinda jau dod 74162, bet jāatrod tā sasaiste ar faktiskajām trim vajadzīgajām atbrīvošanām. |
| 32795 | The Eldest | **Atvērts.** | Pēc Ga'nar/ Hatock ievada jāpārbauda 70863/74006/70941 pārejas un 164566 izpildītājs. Iepriekšējai zondei sākuma aktieris nebija redzams šajā fāzē. |
| 32992 | Moving Target | **Atvērts.** | Pieņemšanā 146114 izsauc 72818. Pašai Lokra 72865 paredzēti 146258 un 76468 ceļa noslēguma darbība. Jāpierāda pāreja starp izsaukumiem, nevis 72865 nāve. |
| 33119 | Slavery and Strife | **Līdz atlīdzībai.** Horde | Īstās 221674/221686 važas un 146292 atbrīvoja piecus 72830. Mulverick 72890 ierašanās deva sesto ieskaiti un atlīdzību. |
| 33344 | Armed and Dangerous | **Līdz atlīdzībai.** Horde | Pēc 33526 fāzes desmit 154485 klikšķi deva 10/10. Pēc apbruņošanas 75177 izvietojums 346073 fāzē 3352 pieņēma nodošanu. |

## 4. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 33408 | Great Balls of Fire! | **Atvērts.** | Ceļvedis norāda uz rampas sasniegšanu. 149632 dod 73994. Jāpārbauda īstais rampas aktivizētājs pēc 33546. |
| 33470 | Pool of Visions | **Līdz atlīdzībai.** Horde | Farseer Drek'Thar izvēle 16240 izsauca rituāla ainu 150581 un 76207 ieskaiti. Atlīdzība saņemta pie viņa. |
| 33473 | Back to Bladespire Citadel | **Atvērts.** | Paredzētais lidojums uz Bladespire ir 150340/4038 ar 24378 ieskaiti. Jāatrod pēc 33470 pieejamā Wor'gol transporta darbība. |
| 33526 | These Colors Don't Run | **Līdz atlīdzībai.** Horde | Ar 107279/151088 izmantoti astoņi īstie 89313/89314 līķu mērķi. Ievērota burvestības atdzišana un saņemta atlīdzība. |
| 33807 | Free Our Brothers and Sisters | **Līdz atlīdzībai.** Horde | Gan 74339 ciema iedzīvotāji, gan 74544 vilki deva kopējo sešu ieskaiti ar sākotnējo atbrīvošanas klikšķi. |
| 33815 | A Song of Frost and Fire | **Atvērts.** | Jāiziet Durotan 78272 iepazīstināšanas notikums pēc 33868. Viņa atrašana viena pati neiedeva ieskaiti. |
| 33816 | Honor Has Its Rewards | **Atvērts.** | Frostwolf Shamanstone un Drek'Thar personīgais 76616 ir dokumentēti. Jāsaista īstā akmens darbība ar 154253/155347 un 76411. |
| 34364 | For the Horde! | **Atvērts.** | 229057/25678035 ar 169421→169422 deva 84768. Gazlowe 344774 pēc tam zondei nebija redzams. Pārbaudāma garrison pāreja un nodošanas fāze. |
| 34379 | Den of Wolves | **Atvērts.** | Frostwolf Rylak 78320 paredzēta 158062 spellclick un pasažiera ieskaite. Jāapstiprina izsaukums, iekāpšana un pārcelšana uz Wor'gol. |
| 34681 | It's a Matter of Strategy | **Atvērts.** | No Rokhan 344921 Frostwall 1152 līdz Bron 42010/1 palaists 164201 ceļš 4263 uz mezglu 1463. Mērķis 81426 ir izvēles, un zondē tā skaits tūlīt pēc izlidošanas palika 0. Jāpārbauda starpkaršu ierašanās un nodošana Grobash. |

## 5. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 33533 | The Secrets of Gorgrond | **Atvērts.** | Dungar 81103 sarunai ir 16597 un 171974/179777. Jāizvēlas pareizais Lunarfall lidojuma aktieris un variants pēc 33256. |
| 33548 | We Die Laughing! | **Līdz atlīdzībai.** Horde | 151271 ar paredzēto klikšķi uz pieciem Dead Laughing Skull 75164 iedeva piecas maskas 107338. Kaz pieņēma nodošanu. |
| 33593 | A Flare for the Dramatic | **Līdz atlīdzībai.** Alliance, Horde | 115534 tika noraidīta pie ārpus zonas izvēlētā aktiera. Deadgrin apgabalā 6877 170555 deva ieskaiti un abi tēli saņēma atlīdzību. |
| 33663 | Shredder vs. Saberon | **Atvērts.** | Rakthoth norāda lietot īsto shredder spēju uz vīnogulāju barjeras. Jāsasaista 170025 ar 82369 un jāiziet barjeras pārvarēšana. |
| 33685 | Ambassador to the Ancient | **Līdz atlīdzībai.** Horde | Atjaunotas 16662 → 16664 → 16665 sarunas, 81723 ieskaite un Horde nodošana pie Rakthoth. [Birchus audits](birchus-ambassador-2026-12-12.md) |
| 34702 | Krav'ogra | **Atvērts.** | Jāatrod pareizais Challenge Gong, kas secīgi izsauc Kigli'ak, Stribit, Jabberback un Ok'mok. 75864 četras SmartAI darbību virknes pašas nepierāda zvana piesaisti. |
| 35025 | We Have Company | **Atvērts.** | Jāpārbauda Iron Horde nometnes 81056 ar 163729/164138 un 164085 izsauktais 81356 līdz viņa darbību virknes finišam. |
| 35033 | Welcome to Gorgrond | **Atvērts.** | Pēc Naielle's Watch izlūkošanas 75218 jātiek līdz 80921 sarunai. Jāpārbauda 151883/163354 ierosināšana ceļā un 8092100 noslēgums. |
| 35055 | Lost Mole Machines | **Līdz atlīdzībai.** Alliance | Glirin 84766 sveiciens iedarbināja sarunas ieskaiti un 8476600 aizkavēto Thaelin ierašanos. Abas ieskaites pārbaudītas pirms nodošanas. |
| 35063 | We Need An Outpost | **Atvērts.** | Teksts un ceļvedis prasa Highpass Drafting Table un vienu no divām izvēlēm. Jāatrod tieši 35063 galda izvietojums un 81119 ieskaite ar abiem izvēles rezultātiem. |

## 6. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 35139 | Eye in the Sky | **Atvērts.** | Jārunā ar Nisha un jāizlūko no gaisa. Atrasta 168597 ieskaite 83933, vēl jāpierāda konkrētā izjāde un Nisha iedarbināšana. |
| 35665 | We Have Company | **Atvērts.** | Alliance nometnes ceļam atrasti tie paši divi 81056 burvestību avoti un 164085/81356. Jāpārbauda 35664 fāze un pareizais atgriešanās aktieris. |
| 36443 | Laying Dionor to Rest | **Atvērts.** | Birchus pie Dionor 82302 stāv sākumā un beigās. Rituāla 82384 ierosinātājs un posmi jāatgūst, pirms iespējams pārbaudīt atlīdzību. |
| 36576 | Strike While the Iron is Hot | **Atvērts.** | Rajess 81074 paredzēta 171589→171598 lidojuma secība. LFG878 izmanto 1402/723, bet zonai nav gatavas ieejas un vēl jāatjauno 42412–42416 ierosinātāji. |
| 36595 | He Drew Aggro...culture | **Atvērts.** | Ceļvedis vispirms prasa izvilkt Thaelin no Aggressive Growth, tad saruna. Darba 80874 nav pastāvīga izvietojuma, tāpēc jāsasaista ieslodzījums ar izsaukumu. |
| 36632 | The Secrets of Gorgrond | **Atvērts.** | Šis variants vēsturiski lieto Rangari Yaval 84507. Darba datos tas nav pastāvīgi izvietots. Jāpārbauda Bastion Rise vai garrison lidojuma atzars. |
| 34655 | The Shadows of Skettis | **Līdz atlīdzībai.** Alliance, Horde | Reshad 16575 paroles izvēle izmantoja esošo 79519 kredītu. Pārbaudīta nodošana abām frakcijām. |
| 34659 | The Crone | **Līdz atlīdzībai.** Alliance, Horde | Ornekka 16476 parole palaida 7989000, deva 79890 un ļāva nodot abām frakcijām. |
| 34827 | Last of the Talonpriests | **Līdz atlīdzībai.** Alliance, Horde | Atbilstošais Iskar izvietojums 343442 un 112100/162358 lietošana pie Ishaal deva ieskaiti. Atlīdzība abām frakcijām. |
| 34838 | Ikky's Egg | **Līdz atlīdzībai.** Alliance, Horde | Pēc īstā 80470 olas piedāvājuma fāzē parādījās Ikky 80469, deva 80477 un izsniedza atlīdzību abām frakcijām. |

## 7. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 34884 | The Kaliri Whisperer | **Līdz atlīdzībai.** Alliance, Horde | Skizzik 16502 saruna uz īstā 325890 izvietojuma iedeva 115482, ko pieņēma Reshad. Abas frakcijas. |
| 35009 | Call of the Raven Mother | **Atvērts.** | Jāpārbauda Krikka saruna, 83564 rituāla noslēgums un 167580 izsauktais Ka'alu 83710 tādā secībā. |
| 35012 | Sethe, the Dead God | **Atvērts.** | Sethe 80644 ieskaiti vada viņa nāves SmartAI. Nepieciešams īstais Anzu pavadīšanas un Sethe izsaukšanas brīdis pirms cīņas. |
| 35080 | The Mother Lode | **Līdz atlīdzībai.** Alliance, Horde | Kimzee 343408 tuvums pēc 35077, 35079 un 36179 atvēra ievadu 8177300, deva 81773 un ļāva nodot. |
| 35082 | Getting the Crew Back Together | **Līdz atlīdzībai.** Alliance, Horde | Sešu īsto 81131/89209 apkalpes locekļu 163792 klikšķi deva sešas atdzīvināšanas ieskaites pie Kimzee. |
| 35260 | Hardly Working | **Līdz atlīdzībai.** Alliance, Horde | 113084/165110 →165026 uz desmit esošiem 81873 aizstāja ieslodzītos ar mānekļiem un ļāva nodot abām frakcijām. |
| 35298 | Flame On | **Līdz atlīdzībai.** Horde | 231910/140604 detonatora parastā lietošana deva 82186. 81567/166065 lidaparāta klikšķis un tā sekojošā darbība deva otru ieskaiti līdz atlīdzībai. |
| 35619 | Pinchwhistle Gearworks | **Līdz atlīdzībai.** Alliance | Pēc mezgla iepazīšanas Firn 16762/1 atvēra 170911 lidojumu. 85577 ieskaite un atlīdzība pie Kimzee pārbaudītas. |
| 35620 | Pinchwhistle Gearworks | **Līdz atlīdzībai.** Horde | Pēc mezgla iepazīšanas Hutou 16760/1 atvēra 170912 lidojumu. 85577 ieskaite un atlīdzība pie Kimzee pārbaudītas. |

## 8. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 35671 | A Gathering of Shadows | **Atvērts.** | Reshad 82704 izsauc 166521. Jāiziet ceļš ar spēlētāju līdz 6. punktam un jāsaņem 82704, pirms pārbaudīt abas nodošanas saites. |
| 35704 | When All Is Aligned | **Atvērts.** | Jāizmanto īstais Ka'alu pakaļdzīšanās lidojums un jāsavāc 80 82806 ieskaites. Atrasts Ka'alu 16703 dialogs, vēl jāpārbauda cīņa gaisā un maršruta beigas. |
| 35895 | Terokk's Fall | **Atvērts.** | Terokk effigy ievada atsevišķo atmiņu. Jāpārbauda Lithic, pieci 83647 sargi, 20 83600 pretinieki un 233382 Eye of Anzu. 167522 ir sargu darbības saite. |
| 35896 | The Avatar of Terokk | **Atvērts.** | Shade of Terokk spējas jāsaņem pirms cīņas. Jāpārbauda 25 84120 un četri 84058, pēc tam 8405300 Kargath fināls. |
| 35907 | Attempted Murder | **Līdz atlīdzībai.** Horde | Pēc mezgla iepazīšanas Hutou 16760/2 atvēra 167328 lidojumu. 83551 ieskaite un atlīdzība pie Shadow's Vigil pārbaudītas. |
| 35915 | Attempted Murder | **Līdz atlīdzībai.** Alliance | Pēc mezgla iepazīšanas Firn 16762/2 atvēra 167360 lidojumu. 83551 ieskaite un atlīdzība pie Shadow's Vigil pārbaudītas. |
| 35947 | The Power of Poison | **Atvērts.** | 113587 →167569→167565→167566 ir indes ceļš. Jāpierāda desmit derīgie Shattered Hand pratināšanas mērķi un 167577 informācijas ieskaite. |
| 35959 | The Power of Poison | **Atvērts.** | Tā pati pratināšanas ķēde jāpārbauda ar pareizo Alliance devēju 83773 un tās mērķiem līdz atlīdzībai. |
| 36085 | On Ebon Wings | **Atvērts.** | Vispirms jānogalina astoņi 84111 un Koreyx 84001. Pēc tam Ka'alu 16703/166450 dialogs un lidaparāts līdz Windswept Terrace. |
| 36428 | Curing With Force | **Līdz atlīdzībai.** Alliance, Horde | 115533 uz sešiem novājinātiem 81184/85325 palaida 170554→170553 un deva sešas 85421 ieskaites. Atlīdzība abām frakcijām. |

## 9. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 34596 | Reglakk's Research | **Atvērts.** | Darba 79927 Bulgorg nav pastāvīgi izvietots. Jāatrod Reglakk kaujas ierosinātājs pēc 34593 un jāapstiprina Bulgorg izsaukšana un credit. |
| 34794 | Taking the Fight to Nagrand | **Atvērts.** | No Rokhan 344921 Frostwall 1152 līdz Bron 42010/3 palaists 164317 ceļš 4270 uz mezglu 1466. Mērķis 81563 ir izvēles, un zondē tā skaits tūlīt pēc izlidošanas palika 0. Jāpārbauda starpkaršu ierašanās un atlīdzība pie Brox 318152. [WoD ceļvedis](https://www.wow-pro.com/h-99-100-nagrand-draenor/) |
| 34868 | Challenge of the Masters | **Atvērts.** | 230948/139534 ar 162272 ir zobena darbība. Pēc 80327 kaujas jāpārbauda arī 230946/139535 lāde ar 112020 un Horde nodošana. |
| 34899 | A Choice to Make | **Atvērts.** | Horde Drafting Table 230977/139536 lieto 161683 un 54. izvēli. Jāpārbauda abi izvēles rezultāti līdz 80143 un atlīdzībai. |
| 34932 | Guise of the Deceiver | **Atvērts.** | Challe 16494 izvēle sāk 8048300 un dod 80478. Pēc pārveidošanās jāapstiprina 80479 kaujas ieskaite un nodošana pie Gar'rok. |
| 34941 | The Debt We Share | **Atvērts.** | Gar'rok 16492 dod 80540 un 162645. Jāpārbauda sižeta ainas noslēguma 162990/80658 un nodošana pie Kalandrios. |
| 34957 | Challenge of the Masters | **Atvērts.** | Alliance zobena avots 162725 dod 80584. Pēc tā jāpārbauda pilnā 80327 kaujas secība un Alliance nodošanas fāze. |
| 35067 | Silence the War Machines | **Līdz atlīdzībai.** Alliance | Alliance trīs 81050 izvietojumu 163795 klikšķi sasniedza 3/3 un atlīdzību. |
| 35099 | Silence the War Machines | **Līdz atlīdzībai.** Horde | Horde trīs 81051 izvietojumu 165724 klikšķi sasniedza 3/3 un atlīdzību. |
| 35146 | The Good Doctor | **Līdz atlīdzībai.** Alliance, Horde | Dr. Hadley Ricard 84633/262391 un 16904/169852 izglābšana deva 84934, tad īstā nodošana 84861 abām frakcijām. |

## 10. grupa

| ID | Kvests | Servera rezultāts | Ieskaites avots vai atlikušais solis |
|---|---|---|---|
| 35158 | Reglakk's Research | **Atvērts.** | Horde Reglakk ceļam pēc 35157 vēl jāatgūst Bulgorg 79927 izsaukums un pareizā saite uz Thrall. |
| 35169 | And Justice for Thrall | **Atvērts.** | Yrel saruna un 164204 Garrosh notikums ir atsevišķi posmi. Jāpārbauda 81404 un 82133 ar īsto Grommashar fāzi. |
| 35171 | And Justice for Thrall | **Atvērts.** | Horde Durotan 81414 sarunai seko Garrosh 82133. Jāpārbauda sākuma 80003 izsaukums un tiesas noslēgums. |
| 35232 | The Call of Oshu'gun | **Atvērts.** | Pieņemšana paredz 166890. Gixmo un personīgais 81866 lido līdz 6. punktam, kur dod 81882. Jāpārbauda abas ieskaites un nokļūšana pie Drek'Thar. |
| 35265 | The Ritual of Binding | **Līdz atlīdzībai.** Horde | Kalandrios 80595/319404 16514 izvēle deva 82102. Horde atlīdzība pie Drek'Thar. |
| 35317 | The Dark Heart of Oshu'gun | **Atvērts.** | Pēc Sanctum ieejas 82052 Cho'gall 8182200 izsauc 85276. Jāiziet īstā Decimatus kauja un 82053 avots. |
| 35330 | The Ritual of Binding | **Līdz atlīdzībai.** Alliance | Kalandrios 80595/319404 16514 Alliance izvēle deva 82102. Atlīdzība pie Nobundo. |
| 35372 | The Call of Oshu'gun | **Atvērts.** | Pieņemšana paredz 166863. Personīgajam 81866 jāpabeidz dabīgais lidojums pie Nobundo, pārbaudot 81867 un 81882. |
| 35396 | The Dark Heart of Oshu'gun | **Atvērts.** | Alliance Cho'gall 8182201 izsauc 85315 pēc 82052. Jāpārbauda tā aktivizēšanas vieta, Decimatus nāve un 82053. |
| 34019 | Shadows Awaken | **Atvērts.** | Pēc ierašanās observatorijā Ner'zhul jāizsauc Karnoth. Atrasta 7477800 darbību virkne, jāpierāda abi 75043/76708 soļi un atlīdzība pie 74043. |

## Serveri un diagnostika

Kanoniskie worldserver un bnetserver sasniedza gatavību pēc migrācijas un korekti izslēdzās ar kodu 0. Kanoniskajā Crashes mapē nebija jaunu vai mainītu ziņojumu, un DBErrors.log nepieauga. Saglabāta arī sākotnējo negatīvo zondes mēģinājumu diagnostika. Nepabeigto ceļu izlaidumi palika zondes atsevišķajās mapēs.

Privātā MariaDB korekti izslēdzās ar kodu 0. Pēc privāto testa datu tīrīšanas palika 0 testa priekšmetu un 0 atlīdzības ierakstu. Kanoniskā DBErrors.log izmērs pēc pārbaudēm bija 15 054 baiti, un Crashes mape bija tukša.

Vietējā arhīvā uild-extractors/bin/Release/fixed/2026-12-12-draenor-open92/ saglabāta 261 diagnostikas faila kopija ar pārbaudītām SHA-256 summām. Pēc arhivēšanas dzēsti 13 atkārtoti uzbūvējami testa faili, kopā 1 132 286 966 baiti. Saraksts un summas atrodas `cleanup.json`. Saglabāta iepriekšējās kanoniskās būves atrites kopija, jauktie žurnāli ar atvērtiem jautājumiem un testa pirmkods. Kanoniskie izpildfaili, bibliotēkas, konfigurācija un žurnāla kontrolsumma pēc tīrīšanas pārbaudīti vēlreiz.

Manifest SHA-256 9E881632DB2565BDCBF0E079883578FA8A4324C34E5C279FA657EA56594665D5. Tīrīšanas saraksta SHA-256 2AC129E7F9448FD0FF2722A474A907610CE48F9F07EFD2269F95BCD395CDB652.
