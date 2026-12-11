# Draenor 90.–100. līmeņa kvesti, desmit turpinājuma grupas

Atlasīti 100 kvesti no iepriekšējo auditu atvērtajām rindām. Serverī atlīdzību saņēma **78 kvestos pa 91 frakciju ceļiem**, tostarp 13 kvestos abām frakcijām. Pārējiem **22** ierakstīti atlikušie soļi. Tabulā norādīti arī gadījumi, kad abām frakcijām bija dažādi rezultāti.

Pārējo 22 kvestu atkārtotā pārbaude un darba datu labojumi ir aprakstīti [turpinājuma auditā](draenor-open22-remediation-2026-12-11.md).

Priekšroku devu ierakstiem ar redzamiem aktieriem un pārbaudāmu ieskaites avotu. Darba MySQL pasaules dati lasīti bez pastāvīgiem ierakstiem. Testa tēli un atlīdzības izmantoja privāto MariaDB. Vajadzīgie agrākie stāsta kvesti tika ielādēti kā priekšvēsture. Zonde lietoja servera pieņemšanas un atlīdzības paketes, oriģinālos radījumus un laupījuma iespējas. Klienta pārvietošanās, attēls un audio paliek atsevišķa pārbaude.

Ar TDB 735.00 sakrita 204 darba sākšanas un nodošanas saites. Ar TDB 12.1.0.26091 sakrita 204. Arhīvu saites palīdz identificēt aktierus un objektus. Fāzes un ieskaites pārbaudītas pret darba 7.3.5 datiem.

## Diagnostika

Gala pārbaude `retained-route-pass` atkārtoja visus 91 ceļu ar servera kaujas, sarunu, ierašanās un nodošanas apstrādi. Kaujas zonde pirms sitiena pārbaudīja, vai mērķim var uzbrukt. Iekļauti spēlētāja, mājdzīvnieka un aizbildņa nāvējošie sitieni. Pirmajās pārbaudēs zonde atrada atvērtos gadījumus un ierakstīja, kur pārtrūka katrs ceļš. Gala pārbaude un abi kanoniskie serveri beidza darbu ar kodu 0 bez jauniem servera brīdinājumiem, kļūdām vai avāriju ziņojumiem. `DBErrors.log` palika 15 054 baiti. Privātā MariaDB korekti izslēdzās, un testa priekšmetu un atlīdzību ierakstu atlikums bija nulle.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-11-draenor-tenth-followup/` ir 124 pārbaudītas diagnostikas kopijas. Izdzēsti četri atjaunojami zondes būves faili, kopā 194 487 485 baiti. Pēc tīrīšanas pārbaudītas kanonisko būvējumu, konfigurācijas, bibliotēku un žurnāla summas. Zondes avots un atkārtojamā 91 ceļa atlase saglabāti `.codex/draenor-tenth-followup-2026-12-11/`. Darba spēles kods un kvestu dati šajā kārtā netika mainīti. `manifest.json` SHA-256 ir `D6B381B02387F3850EDF4DD8268FE8C0CB246005D498D16A8A569FD318EBD41B`. `cleanup.json` SHA-256 ir `ACEE725CB2AF476DD008311C98997E8CECA5488A2B749E0F07A1C3004E86FB28`.

## Servera pārbaudes rezultāti

- *The Purge of Veil Shadar* 33580 abām frakcijām sasniedza astoņas evakuācijas ieskaites, runājot ar sākotnējiem Outcasts. SmartAI 7533600 piešķīra 75336 ieskaiti, pēc tam kvestu varēja nodot pie Shadow-Sage Iskar.
- *One of Our Own* 35272 Horde pusē pārbaudīts no Darkspear Shaman piedāvājuma līdz atlīdzībai. Iskar izvēlnes 16640 atbilde 0 piešķīra vienu 80153 ieskaiti.
- *The High Ravenspeaker* 35010 abām frakcijām saņēma ieskaiti no Krikka periodiskās SmartAI darbības. *A Heavy Helping Hand* 35225 Alliance pusē saņēma ieskaiti no Thaelin sarunas. Abos gadījumos tas pats aktieris pieņēma nodošanu.
- *Blades in the Dark* 34882 paliek atvērts abām frakcijām. Pēc *Behind the Veil* pieņemšanas un Major Elixir 112099 lietošanas 162565 ieskaitīja 80507 un saistītā 162563 uzlika ekrāna efektu. Zellek pieņēma *Behind the Veil* un izsniedza atlīdzību, bet spēlētāja fāzes maska palika 1. Malrok izvietojumam 343461 ir maska 2. Jāatrod atbilstošā pāreja un jāpārbauda Malrok ieskaite un atlīdzība klientā. [Vēsturiskais maršruts](https://www.wow-pro.com/neutral-spires-of-arak-guide-source/)

## 1. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 33578 | Pyrophobia | 75311 → 75311 | NPC 75302 × 1 | **Līdz atlīdzībai** Alliance, Horde. |
| 33580 | The Purge of Veil Shadar | 75288 → 75288 | NPC 75336 × 8 | **Līdz atlīdzībai** Alliance, Horde. |
| 33724 | Vol. X Pages ? | 75924 → 75941 | priekšmets 107843 × 20 | **Līdz atlīdzībai** Horde. |
| 33872 | Dust of the Dead | 76665 → 76665 | priekšmets 108645 × 7 | **Līdz atlīdzībai** Alliance, Horde. |
| 34103 | Wanted: Kil'uun | 80854 → 80854 | priekšmets 112380 × 1 | **Līdz atlīdzībai** Alliance. |
| 34104 | Wanted: Hilaani | 80854 → 80854 | priekšmets 112381 × 1 | **Līdz atlīdzībai** Alliance. |
| 34105 | Wanted: Ra'tok the Hammer | 80854 → 80854 | NPC 77684 × 1 | **Līdz atlīdzībai** Alliance. |
| 34106 | Wanted: Ra'tok the Hammer | 80833 → 80833 | NPC 77684 × 1 | **Līdz atlīdzībai** Horde. |
| 34107 | Wanted: Hilaani | 80833 → 80833 | priekšmets 112381 × 1 | **Līdz atlīdzībai** Horde. |
| 34108 | Wanted: Kil'uun | 80833 → 80833 | priekšmets 112380 × 1 | **Līdz atlīdzībai** Horde. |

## 2. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 34157 | Into the Heart of Madness | 75392 → 77582 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance, Horde. |
| 34399 | Trouble In The Mine | 78534 → 78538 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance, Horde. |
| 34401 | Arcane Essence | 78515 → 78515 | priekšmets 110390 × 6 | **Līdz atlīdzībai** Horde. |
| 34414 | An'dure The Giant | 78515 → 78515 | priekšmets 110418 × 1 | **Līdz atlīdzībai** Horde. |
| 34458 | Powering the Defenses | 81789 → 77737 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34569 | The Quarry Quandary | 79176 → 79210 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 34632 | An Audience With The Archmage | 79176 → 80142 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 34683 | One Step Ahead | 79627 → 75806 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 34709 | Every Bit Counts | 79689 → 78534 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34710 | Every Bit Counts | 79696 → 78534 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |

## 3. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 34837 | Going to the Gordunni | 79356 → 80229 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 34875 | Next Steps | 79392, 80260 → 80966 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34878 | The Foot of the Fortress | 80965 → 80396 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 34908 | The Foot of the Fortress | 80966 → 80607 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34962 | Khadgar's Plan | 75959 → 75805 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 34963 | Khadgar's Plan | 75803 → 75805 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 35045 | In Ared's Memory | 79159 → 79329 | NPC 79329 × 1 | **Atvērts** Alliance. Miall 79329 tuvumā izsauc 7932900 ar 79329 ieskaiti. Jāapstiprina darbība fāzē 4201 un nodošana. |
| 35249 | Powering the Defenses | 78577 → 77737 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35537 | News from Spires of Arak | 79627 → 78487 | Bez skaitāma mērķa | **Atvērts** Alliance. Pieņemšanas pieprasījums pie izvēlētā aktiera neatvēra paredzēto kvesta stāvokli. Jāpārbauda aktiera piedāvājums un priekšnoteikumi. **Atvērts** Horde. Darba nodevēja izvietojums palika citā fāzē. Jāpārbauda fāzes pāreja pēc mērķiem. |
| 33083 | On the Offensive | 81176 → 77282 | NPC 74373 × 15 | **Līdz atlīdzībai** Alliance. |

## 4. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 33084 | The Big Haul | 74233 → 74233 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 33905 | Closing the Door | 74343 → 74043 | NPC 80181 × 3 | **Līdz atlīdzībai** Alliance. |
| 34043 | Darkest Night | 75884 → 77282 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34783 | Naielle, The Rangari | 80076 → 80079 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 32783 | Ga'nar's Vengeance | 70860 → 70909 | Bez skaitāma mērķa | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 32929 | They Rely on Numbers | 74222 → 74223 | NPC 71647 × 15 | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 32981 | Only the Winner | 79229 → 79229 | priekšmets 113101 × 1 | **Līdz atlīdzībai** Horde. |
| 32989 | Securing the South | 70860 → 72274 | Bez skaitāma mērķa | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 32993 | The Strength of Our Bonds | 72274 → 72373 | NPC 72373 × 1 | **Atvērts** Horde. Karg 72373 tuvumā izsauc 7237300, kura otrā darbība piešķir ieskaiti. Jāpierāda ierašanās fāzē 3396 un atlīdzība. |
| 33412 | Mopping Up | 81678 → 74635 | Bez skaitāma mērķa | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |

## 5. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 33467 | The Fall of the Warlord | 74635 → 81678 | NPC 73763 × 1 | **Atvērts** Horde. Jāapstiprina Warlord 73763 izsaukums un kauja pie 1000015. Kredīta veidnes rinda viena pati nepierāda ierašanos. |
| 33469 | The Farseer | 74651 → 74272 | NPC 74653 × 1 | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 33622 | To the Slaughter | 75186 → 75177 | NPC 73469 × 10 | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 34072 | Tar Get of Opportunity | 77210 → 77210 | priekšmets 109080 × 5 | **Līdz atlīdzībai** Horde. |
| 34123 | To Thunder Pass | 76720 → 76487 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 34344 | Lurkers | 78208 → 78208 | priekšmets 110226 × 8 | **Līdz atlīdzībai** Horde. |
| 34346 | Frosted Fury | 78209 → 78209 | priekšmets 110228 × 3 | **Līdz atlīdzībai** Horde. |
| 34736 | We Be Needin' Supplies | 78487 → 78208 | Bez skaitāma mērķa | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 33633 | Rooter the Ravenous | 75593 → 75593 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance, Horde. |
| 33661 | Steamscar "Reagents" | 82222 → 82225 | priekšmets 115443 × 10 | **Līdz atlīdzībai** Horde. |

## 6. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 33694 | Reagents from Rakthoth | 82732 → 81731, 85089 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 33695 | Taking the Death Bloom | 82225 → 82302 | priekšmets 113187 × 1 | **Līdz atlīdzībai** Horde. |
| 34012 | Need More Teeth | 75008 → 75008 | priekšmets 108898 × 30 | **Līdz atlīdzībai** Alliance, Horde. |
| 35017 | Skulltaker's Revenge | 81185 → 80757 | NPC 80714 × 7 | **Līdz atlīdzībai** Horde. **Atvērts** Alliance. Pēc mērķu ieskaites izvēlētais aktieris neizsniedza pilnu gaidīto atlīdzību. Jāpārbauda fāze, frakcija un atlīdzības izvēle. |
| 35040 | Heart of the Fen | 81241 → 82732 | NPC 86157 × 1 | **Līdz atlīdzībai** Horde. **Atvērts** Alliance. Pieņemšanas pieprasījums pie izvēlētā aktiera neatvēra paredzēto kvesta stāvokli. Jāpārbauda aktiera piedāvājums un priekšnoteikumi. |
| 35065 | A Harvester Has Come | 80921 → 75146 | NPC 84373 × 1 | **Līdz atlīdzībai** Alliance. **Atvērts** Horde. Pieņemšanas pieprasījums pie izvēlētā aktiera neatvēra paredzēto kvesta stāvokli. Jāpārbauda aktiera piedāvājums un priekšnoteikumi. |
| 35137 | The Sparring Arena | 79322 → 81076 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 35152 | The Sparring Arena | 79320 → 76688 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35208 | Dark Iron Down | 81588 → 81600, 81601 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. **Atvērts** Horde. Pieņemšanas pieprasījums pie izvēlētā aktiera neatvēra paredzēto kvesta stāvokli. Jāpārbauda aktiera piedāvājums un priekšnoteikumi. |
| 35212 | Deeproot | 75136 → 81588 | Bez skaitāma mērķa | **Atvērts** Alliance. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |

## 7. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 35225 | A Heavy Helping Hand | 81588 → 75710 | NPC 75710 × 1 | **Līdz atlīdzībai** Alliance. |
| 35235 | Iyu | 81751 → 75878 | NPC 78819 × 1 | **Atvērts** Alliance, Horde. Iyu 78819 pastāv kā fāzes aktieris. Jāpierāda, kā 164651 un kauja padara viņu sasniedzamu. |
| 35255 | Power of the Genesaur | 75878 → 75127 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. **Atvērts** Horde. Pēc mērķu ieskaites izvēlētais aktieris neizsniedza pilnu gaidīto atlīdzību. Jāpārbauda fāze, frakcija un atlīdzības izvēle. |
| 35416 | Power of the Genesaur | 82337 → 74594 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35666 | Rangari in the Red | 75146 → 80762 | Bez skaitāma mērķa | **Atvērts** Alliance, Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 35667 | Skulltakers in Crimson Fen | 82732 → 81218 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. **Atvērts** Alliance. Pēc mērķu ieskaites izvēlētais aktieris neizsniedza pilnu gaidīto atlīdzību. Jāpārbauda fāze, frakcija un atlīdzības izvēle. |
| 35686 | Rage and Wisdom | 75127 → 82610 | NPC 81074 × 1 | **Atvērts** Alliance. Rangari Rajess 81074 izvēlnes 16707 atbilde 1 izsauc 166454. Jāpārbauda lidojums uz Rangari Erdanii un tā ieskaite. |
| 35707 | Tangleheart | 85077 → 82574 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35708 | Tangleheart | 85119 → 82575 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 36108 | Trophy Hunter of Gorgrond | 76688 → 76688 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |

## 8. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 36494 | News from Talador | 74594 → 78487 | Bez skaitāma mērķa | **Atvērts** Horde. Darba nodevēja izvietojums palika citā fāzē. Jāpārbauda fāzes pāreja pēc mērķiem. |
| 36828 | Lumber, I Hardly Knew 'Er | 85119 → 85119 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34653 | Arakkoa Exodus | 78487, 81492 → 79539 | Bez skaitāma mērķa | **Atvērts** Alliance, Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 34805 | Echo Hunters | 79519, 80265 → 81770 | NPC 79895 × 10 | **Līdz atlīdzībai** Alliance, Horde. |
| 34882 | Blades in the Dark | 80508 → 80508 | NPC 80509 × 1 | **Atvērts** Alliance, Horde. Īstais eliksīrs 112099 izsauca 162565, deva 80507 ieskaiti un uzlika ekrāna auru 162563. Spēlētājam palika fāzes maska 1. Malrok 343461 ir maskā 2, un pārejas pierādījums joprojām vajadzīgs. |
| 34942 | Back from Beyond | 80508 → 80153 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance, Horde. |
| 35010 | The High Ravenspeaker | 80639 → 80481 | NPC 80481 × 1 | **Līdz atlīdzībai** Alliance, Horde. |
| 35272 | One of Our Own | 81890 → 81890 | NPC 80153 × 1 | **Līdz atlīdzībai** Horde. |
| 35295 | What's Theirs is Ours | 81959 → 81961 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35549 | Honoring a Hero | 82403 → 81929 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |

## 9. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 35550 | Surviving in a Savage Land | 82402 → 81920 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35733 | Rites of the Talonpriests | 81770 → 82813 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance, Horde. |
| 35897 | The Missing Piece | 81770 → 82813 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance, Horde. |
| 36602 | News from Nagrand | 80153 → 78487 | Bez skaitāma mērķa | **Atvērts** Horde. Darba nodevēja izvietojums palika citā fāzē. Jāpārbauda fāzes pāreja pēc mērķiem. |
| 36607 | News from Nagrand | 81920 → 78487 | Bez skaitāma mērķa | **Atvērts** Horde. Darba nodevēja izvietojums palika citā fāzē. Jāpārbauda fāzes pāreja pēc mērķiem. |
| 37330 | Not Here, Not Now | 83463 → 81920 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 37331 | Not Here, Not Now | 83463 → 81929 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34675 | The Might of the Warsong | 79263 → 79576 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34716 | Mo'mor Might Know | 79722 → 79743 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34795 | The Might of the Warsong | 80001 → 80003 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |

## 10. grupa

| ID | Kvests | Darba sākums → nodošana | Mērķi | Rezultāts |
| --- | --- | --- | --- | --- |
| 34866 | Meet Me in the Cavern | 80161 → 80319 | Bez skaitāma mērķa | **Atvērts** Horde. Piedāvātājs palika citā fāzē. Jāapstiprina ievada posms un atbilstošais izvietojums. |
| 34943 | An Old Friend | 80595 → 80434 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance, Horde. |
| 34951 | They Call Him Lantresor of the Blade | 80624 → 80161 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 34956 | Meet Me in the Cavern | 80161 → 80319 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 35059 | Along the Riverside | 79576 → 81039 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 35060 | Terms of Surrender | 81039 → 81086 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 35062 | Lok-rath is Secured | 81039 → 79576 | Bez skaitāma mērķa | **Līdz atlīdzībai** Alliance. |
| 35095 | Along the Riverside | 80003 → 81186 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35098 | Lok-rath is Secured | 81186 → 80003 | Bez skaitāma mērķa | **Līdz atlīdzībai** Horde. |
| 35151 | Your Base, Your Choice | 74594 → 74594 | NPC 74594 × 1 | **Atvērts.** Jāpārbauda Durotan izvēlnes 100005 izsauktais 164025 un abas Beastwatch priekšposteņa izvēles līdz 74594 ieskaitei un atlīdzībai. |
