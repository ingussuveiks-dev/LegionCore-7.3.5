# Legion pasaules kvestu pārbaude 10 × 10

Pārbaudīti 100 līdz šim nekonfigurēti Legion 110. līmeņa uzdevumi no kopējā audita rotāciju atzara. Katram salīdzināta 2017. gada 14. aprīļa rotācijas rinda, 7.3.5.26972 klienta stāvokļa izteiksme un darba MySQL mērķu dati. Atliktajiem gadījumiem tabula norāda konkrētos avotus, kas jāatrod vai jāizpilda serverī.

Izlasē ir 109 trūkstošas rotācijas ar saskanīgu 109. tipu. Šajās desmit grupās atlikti četri ieraksti bez darba zonas un visi pieci Barrels o’ Fun varianti. Darba izvietojumu skaits ir nefāzētie izvietojumi 1220 kartē uzdevuma klienta apgabalos. NPC skaitļos ietvertas arī abu KillCredit lauku atbilstības. Priekšmetiem skaitīti tiešie pozitīvās iespējas radījumu laupījuma avoti. Pārbaudītajā 735.00 pamatizlaidumā 1220 kartes creature un gameobject izvietojumu rindas nebija pieejamas. Burvestības uzrādītas ar 26972 efekta numuru. Šie skaitļi palīdz atrast nākamo pārbaudes soli. Ieskaiti, īpašo mijiedarbību vai atlīdzību apliecina tikai izpildītie testi.

2017. gada rotāciju arhīva SHA-256 ir `C626014370D83E951613F5E0CF6B4BB7F78C6111D4EE9F57F20EC2A1D96E164F`. Tabulā rotācijas stāvoklis norādīts kā selektora ID un vērtība ar ilgumu stundās.

## 1. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 41980 Temple Defense | 11517 = 1, 24 h | NPC 94204 × 12, NPC 92794 × 3, NPC 110896 × 1 | **Pārbaudīts līdz atlīdzībai.** 12 uzbrucēju, 3 Terrorfiend Bat un Ancient Annihilator. Abu frakciju atlīdzības. Druīdu atbrīvošanas un loka ceļš paliek atvērts. [Kvesta audits](temple-defense-2026-12-10.md) |
| 42123 Reclaiming Llothien | 11603 = 1, 24 h | NPC 90313 × 10, NPC 90901 × 1 | **Pārbaudīts līdz atlīdzībai.** 10 Llothien Prowler un Pridelord Meowl. Abu frakciju atlīdzības. [Kvesta audits](reclaiming-llothien-2026-12-10.md) |
| 42624 Heads of the Fleet | 11765 = 1, 24 h | NPC 108137 × 1, NPC 108212 × 1, NPC 108174 × 1, NPC 108186 × 1 | **Pārbaudīts līdz atlīdzībai.** Četri kuģu apkalpju vadītāji. Abu frakciju atlīdzības. [Kvesta audits](heads-of-the-fleet-2026-12-10.md) |
| 43738 Coastal Gloom | 12307 = 1, 24 h | NPC 111383 × 8, NPC 111384 × 24 | Izolētā pārbaudē ar rotāciju 111384 nenokārtoja parasto spēlētāja uzbrukuma mērķa pārbaudi. Darba veidnē 111384 ir frakcija 7. Jāizseko 7.3.5 olu bojāšanas ceļš. [Avots](https://www.wowhead.com/quest%3D43738/coastal-gloom) |
| 42172 Leyhollow Infestation | 11650 = 1, 24 h | NPC 106625 × 4, NPC 106630 × 10, NPC 106665 × 1 | Mērķis 106625 ir imūns pret spēlētāja uzbrukumu. Jāpārbauda īstā tuneļa aizvēršana un pēc tās Ualair parādīšanās. [Avots](https://www.wow-petopia.com/look.php?id=ringwormred) |
| 42177 Reclaiming Morheim | 11653 = 1, 24 h | NPC 113896 × 8, NPC 113897 × 3, objekts 244935 × 2 | Darba datos ir visi trīs avoti, tostarp astoņi Dry Timber 244935. Jāpārbauda 193981 mijiedarbība un laupīto ieroču ieskaite ar sākotnējiem aktieriem. |
| 42274 Won't Anyone Think of the Whelps? | 11702 = 1, 24 h | NPC 107171 × 10, NPC 107216 × 1 | 107171 ir glābšanas mērķis. Atrodami pieci jailer izvietojumi, bet jāpierāda būra klikšķa saite ar 107171 ieskaiti. [Avots](https://warcraft.wiki.gg/wiki/Won%27t_Anyone_Think_of_the_Whelps%3F) |
| 42275 Not On My Watch | 11703 = 1, 24 h | NPC 107375 × 12, objekts 250375 × 4 | **Pārbaudīts līdz atlīdzībai.** Četri enkuri un 12 Eredar abām frakcijām. Tuvuma un aktīvā kvesta pārbaudes labojums. [Kvesta audits](not-on-my-watch-2026-12-10.md) |
| 43786 Pesty Nests | 12302 = 2, 24 h | objekts 252690 × 5 | Haustvald ir desmit Raven Nest 252690 ar klikšķa burvestību 222281. Jāpārbauda Stormforged Grapple Launcher sasniedzamība un piecas īstās ligzdu ieskaites. [Avots](https://www.wowhead.com/quest%3D43786/pesty-nests) |
| 42173 Electrosnack | 11651 = 1, 24 h | NPC 106620 × 20 | 211475 izsauc pūķēnu. 211515 trigerim 2105 nav servera veidnes vai darbību. Trūkst 20 barošanas ieskaišu ceļa. [Avots](https://www.wowhead.com/quest%3D42173/electrosnack) |

## 2. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 42026 Faronaar in Ruin | 11542 = 1, 24 h | objekts 249416 × 8, NPC 106007 × 8, NPC 97832 × 10 | Jāizseko 249416, 106007 avoti. |
| 42112 The Withered Return | 11586 = 1, 24 h | NPC 106295 × 8, NPC 90379 × 10 | Jāizseko 106295 avots. |
| 42119 A Cleansing Cocktail | 11596 = 1, 24 h | priekšmets 136860 × 7, priekšmets 136859 × 5 | Jāizseko 136860 avots. |
| 42276 Disgusting, but Useful | 11704 = 1, 24 h | priekšmets 137330 × 50, priekšmets 137335 × 10 | Darba apgabalā ir 137330 (33), 137335 (64). Jāpārbauda visas darbības un atlīdzība. |
| 42277 Interlopers! | 11705 = 1, 24 h | josla, NPC 107384 × 34 (3 p.), NPC 107383 × 13 (8 p.), NPC 107381 × 9 (12 p.), NPC 107382 × 7 (16 p.) | Jāizseko 107382 avots. Izvietoto avotu teorētiskā summa 314/100 p. |
| 42506 Tomes of Yore | 11730 = 1, 24 h | objekts 250591 × 1, objekts 250592 × 1, objekts 250593 × 1 | Jāizseko 250591, 250592, 250593 avoti. |
| 42623 Piracy Doesn't Pay | 11764 = 1, 24 h | NPC 108019 × 5, NPC 108021 × 12 | Jāizseko 108019 (burvestība/efekts 214117/134) avots. |
| 42636 WANTED: Arcanist Shal'iman | 11772 = 1, 24 h | NPC 107657 × 1 | Kopīgs darba stāvoklis ar 43605:3. Trūkst apgabalu grupas. Jāizseko 107657 (1 zonā) avots. |
| 42711 The Eternal Mages | 11885 = 1, 24 h | josla, NPC 108462 × 13 (8 p.), NPC 108463 × 17 (6 p.) | Jāizseko 108462 (ir fāzēti), 108463 (ir fāzēti) avoti. Izvietoto avotu teorētiskā summa 0/100 p. |
| 43325 Ley Race | 12463 = 1, 72 h | NPC 109958 × 1, saruna 110903 × 1 | Jāizseko 109958 (burvestība/efekts 218847/134), 110903 avoti. |

## 3. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 43327 The Magic of Flight | 12464 = 1, 72 h | NPC 110004 × 1 | Jāizseko 110004 avots. |
| 43427 WANTED: Infernal Lord | 12115 = 1, 24 h | NPC 90803 × 1 | Trūkst apgabalu grupas. Jāizseko 90803 avots. |
| 43428 WANTED: Doomlord Kazrok | 12118 = 1, 24 h | NPC 91579 × 1 | Trūkst apgabalu grupas. Jāizseko 91579 (1 zonā) avots. |
| 43429 WANTED: Syphonus | 12120 = 1, 24 h | NPC 90505 × 1 | Kopīgs darba stāvoklis ar 43613:3. Trūkst apgabalu grupas. Jāizseko 90505 (1 zonā) avots. |
| 43430 WANTED: Captain Volo'ren | 12123 = 1, 24 h | NPC 89846 × 1 | Trūkst apgabalu grupas. Jāizseko 89846 (1 zonā) avots. |
| 43431 WANTED: Warbringer Mox'na | 12124 = 1, 24 h | NPC 90164 × 1 | Kopīgs darba stāvoklis ar 43615:3. Trūkst apgabalu grupas. Jāizseko 90164 (1 zonā) avots. |
| 43432 WANTED: Normantis the Deposed | 12125 = 1, 24 h | NPC 90217 × 1 | Kopīgs darba stāvoklis ar 43612:3. Trūkst apgabalu grupas. Jāizseko 90217 (1 zonā) avots. |
| 44784 Advanced Wanding | 12699 = 1, 24 h | NPC 117780 × 6 | Darba apgabalā ir 117780 (6). Jāpārbauda visas darbības un atlīdzība. |
| 44786 Midterm: Rune Aptitude | 12700 = 1, 24 h | NPC 89655 × 1, NPC 89656 × 1, NPC 89657 × 1 | Jāizseko 89655, 89656, 89657 avoti. |
| 44788 Work Study: Bestiaries of Azsuna | 12701 = 1, 24 h | priekšmets 142238 × 1, NPC 107354 × 1, NPC 115460 × 1, priekšmets 142239 × 1, NPC 107355 × 1, NPC 115461 × 1, priekšmets 142240 × 1, NPC 107356 × 1, NPC 115462 × 1 | Jāizseko 142238, 107354 (burvestība/efekts 212912/90), 115460, 142239, 107355 (burvestība/efekts 212913/90), 115461, 142240, 107356 (burvestība/efekts 212914/90), 115462 avoti. |

## 4. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 44847 Straight From the Source | 12723 = 1, 24 h | NPC 115729 × 1, NPC 115726 × 1, NPC 115728 × 1, NPC 115727 × 1, NPC 100386 × 1, NPC 90616 × 4 | Jāizseko 115729, 115726, 115728, 115727, 100386 avoti. |
| 45046 Like the Wind | 12767 = 1, 72 h | NPC 115907 × 1, saruna 115906 × 1 | Jāizseko 115907 (burvestība/efekts 230336/90), 115906 avoti. |
| 39462 Primal Payback | 10924 = 1, 24 h | NPC 101997 × 10, saruna 101957 × 1 | Arhīvā kopīgs selektors ar 41057=3, 41055=2. Darba apgabalā ir 101997 (14), 101957 (1). Jāpārbauda visas darbības un atlīdzība. |
| 40925 Bitestone Burglary | 11266 = 1, 24 h | NPC 102366 × 1, josla, NPC 102406 × 50 (2 p.), priekšmets 127271 × 20 (5 p.), NPC 102407 × 7 (15 p.), priekšmets 133874 × 10 (10 p.), priekšmets 134015 × 20 (5 p.), priekšmets 134016 × 10 (10 p.) | Kopīgs darba stāvoklis ar 40920:2. Jāizseko 102366 (burvestība/efekts 202129/90), 127271, 102407, 133874, 134015, 134016 avoti. Izvietoto avotu teorētiskā summa 2/100 p. |
| 40951 Bitestone Bazaar | 11266 = 3, 24 h | NPC 98653 × 15 (7 p.), josla, objekts 246865 × 20 (5 p.), objekts 246874 × 10 (10 p.), NPC 102827 × 15 (7 p.) | Kopīgs darba stāvoklis ar 40920:2. Jāizseko 246865, 246874, 102827 avoti. Izvietoto avotu teorētiskā summa 105/100 p. |
| 40978 Bears Behaving Badly | 11078 = 2, 24 h | josla, NPC 96146 × 10 (10 p.), objekts 246685 × 13 (8 p.), NPC 97449 × 10 (10 p.) | Kopīgs darba stāvoklis ar 40980:3. Jāizseko 246685, 97449 (1 zonā) avoti. Izvietoto avotu teorētiskā summa 100/100 p. |
| 40985 Rimescale Naga Incursion: Highmountain | 11270 = 1, 24 h | josla, NPC 102542 × 25 (4 p.), objekts 246389 × 17 (6 p.), objekts 246399 × 17 (6 p.), NPC 102214 × 7 (15 p.) | Jāizseko 102542, 246389, 246399, 102214 avoti. Izvietoto avotu teorētiskā summa 0/100 p. |
| 41055 Primal Payback | 10924 = 2, 24 h | NPC 102929 × 20, saruna 101957 × 1 | Arhīvā kopīgs selektors ar 41057=3, 39462=1. Jāizseko 102929 avots. |
| 41057 Primal Payback | 10924 = 3, 24 h | saruna 101957 × 1, NPC 102993 × 10 | Arhīvā kopīgs selektors ar 41055=2, 39462=1. Jāizseko 102993 avots. |
| 41076 Munitions Testing | 11096 = 1, 24 h | saruna 99468 × 1, NPC 103103 × 10, objekts 246975 × 1 | Arhīvā kopīgs selektors ar 41078=3, 41077=2. Darba apgabalā ir 99468 (1), 103103 (13), 246975 (1). Jāpārbauda visas darbības un atlīdzība. |

## 5. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 41077 Munitions Testing | 11096 = 2, 24 h | saruna 99468 × 1, NPC 103103 × 15, objekts 246975 × 1 | Arhīvā kopīgs selektors ar 41078=3, 41076=1. Darba apgabalā ir 99468 (1), 103103 (13), 246975 (1). Jāpārbauda visas darbības un atlīdzība. |
| 41078 Munitions Testing | 11096 = 3, 24 h | saruna 99468 × 1, NPC 97976 × 5, objekts 246975 × 1, NPC 97957 × 5 | Arhīvā kopīgs selektors ar 41077=2, 41076=1. Jāizseko 97957 (ir fāzēti) avots. |
| 41127 Gunksnout Infestation | 11365 = 2, 24 h | josla, NPC 103177 × 50 (2 p.), NPC 103196 × 50 (2 p.), priekšmets 134056 × 100 (1 p.), NPC 103234 × 10 (10 p.), NPC 103227 × 20 (5 p.), NPC 103178 × 17 (6 p.), NPC 104690 × 7 (15 p.), NPC 102633 × 20 (5 p.), NPC 102634 × 13 (8 p.), NPC 104691 × 7 (15 p.) | Kopīgs darba stāvoklis ar 41122:1. Jāizseko 103177, 103196, 134056, 103234, 103227, 103178, 104690, 102633, 102634, 104691 (burvestība/efekts 207159/28) avoti. Izvietoto avotu teorētiskā summa 0/100 p. |
| 41308 Border Reinforcements | 10976 = 1, 24 h | josla, NPC 103837 × 20 (5 p.), NPC 103851 × 7 (15 p.), objekts 247610 × 10 (10 p.) | Jāizseko 103837, 247610 avoti. Izvietoto avotu teorētiskā summa 105/100 p. |
| 41623 Champions of Highmountain | 11273 = 1, 24 h | josla, NPC 97796 × 13 (8 p.), NPC 97808 × 1, NPC 98757 × 1, saruna 104518 × 1 | Jāizseko 97796, 97808, 98757, 104518 avoti. Izvietoto avotu teorētiskā summa 0/100 p. |
| 41701 Gettin' Tuffer | 11351 = 3, 24 h | NPC 104598 × 5, NPC 104597 × 1, NPC 104599 × 5 | Kopīgs darba stāvoklis ar 41699:2, 41706:1. Darba apgabalā ir 104598 (9), 104597 (1), 104599 (9). Jāpārbauda visas darbības un atlīdzība. |
| 42086 The Feltotem | 11575 = 1, 24 h | NPC 106077 × 1, NPC 106074 × 1, NPC 106082 × 1, NPC 101794 × 12 | Jāizseko 106077, 106074, 106082 avoti. |
| 43764 Ley Race | 12466 = 1, 72 h | NPC 109958 × 1, saruna 110903 × 1 | Jāizseko 109958 (burvestība/efekts 218847/134), 110903 avoti. |
| 43767 Enigmatic | 12468 = 1, 72 h | NPC 110005 × 1, NPC 113364 × 3 | Trūkst apgabalu grupas. Jāizseko 110005, 113364 avoti. |
| 44823 Thunder Totem Cleanup Detail | 12715 = 1, 24 h | priekšmets 138199 × 13 (8 p.), priekšmets 138198 × 17 (6 p.), priekšmets 138197 × 25 (4 p.), josla, NPC 116315 × 7 (16 p.) | Jāizseko 138199, 138198, 138197, 116315 (burvestība/efekts 214333/134, 231608/134) avoti. Izvietoto avotu teorētiskā summa 0/100 p. |

## 6. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 45048 Like the Wind | 12769 = 1, 72 h | NPC 115907 × 1, saruna 115906 × 1 | Jāizseko 115907 (burvestība/efekts 230336/90), 115906 avoti. |
| 41950 Cry More Thunder! | 11483 = 1, 24 h | saruna 105490 × 1, NPC 92360 × 150, NPC 91768 × 1 | Jāizseko 105490, 92360, 91768 avoti. |
| 42004 Ghostship | 11523 = 1, 24 h | josla, NPC 105718 × 20 (5 p.), objekts 249002 × 1 | Jāizseko 105718 (ir fāzēti), 249002 (ir fāzēti) avoti. Izvietoto avotu teorētiskā summa 0/100 p. |
| 42176 Rise of Skovald | 11637 = 1, 24 h | NPC 106587 × 1, NPC 106568 × 10 | Jāizseko 106587 (burvestība/efekts 221574/134), 106568 avoti. |
| 42178 Shock Absorber | 11654 = 1, 24 h | NPC 90866 × 1, NPC 90903 × 100 | Darba apgabalā ir 90866 (1), 90903 (16). Jāpārbauda visas darbības un atlīdzība. |
| 42182 To Battle! | 11658 = 1, 24 h | NPC 94614 × 10 | Ordas ieraksts. Abiem To Battle! variantiem kopīgs 11658 = 1. Arhīva izvietojumos jāizseko Greywatch ieskaišu veidi un frakciju rotācija. [Avots](https://www.wowhead.com/ptr/quest%3D42182/to-battle) |
| 42183 To Battle! | 11658 = 1, 24 h | NPC 94338 × 10 | Alianses ieraksts. Abiem To Battle! variantiem kopīgs 11658 = 1. Jāpārbauda frakciju atlase un abi varianti līdz atlīdzībai. [Avots](https://warcraft.wiki.gg/wiki/To_Battle%21_%28quest%29) |
| 43437 WANTED: Thane Irglov | 12179 = 1, 24 h | NPC 91892 × 1 | Trūkst apgabalu grupas. Jāizseko 91892 avots. |
| 43438 WANTED: Nameless King | 12180 = 1, 24 h | NPC 92763 × 1 | Trūkst apgabalu grupas. Jāizseko 92763 avots. |
| 43450 WANTED: Tiptog the Lost | 12184 = 1, 24 h | NPC 93166 × 1 | Kopīgs darba stāvoklis ar 43627:3. Trūkst apgabalu grupas. Jāizseko 93166 (1 zonā) avots. |

## 7. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 43451 WANTED: Urgev the Flayer | 12186 = 1, 24 h | NPC 93401 × 1 | Kopīgs darba stāvoklis ar 43628:3. Trūkst apgabalu grupas. Jāizseko 93401 (1 zonā) avots. |
| 43453 WANTED: Hannval the Butcher | 12188 = 1, 24 h | NPC 107926 × 1 | Kopīgs darba stāvoklis ar 43623:3. Trūkst apgabalu grupas. Jāizseko 107926 (1 zonā) avots. |
| 43710 Dark Runes | 12302 = 1, 24 h | objekts 252394 × 12 | Arhīvā kopīgs selektors ar 43786=2. Jāizseko 252394 avots. |
| 43751 Oh, Ship! | 12320 = 1, 24 h | NPC 111448 × 1, NPC 111603 × 1, NPC 111760 × 1 | Trūkst apgabalu grupas. Jāizseko 111448 (burvestība/efekts 222056/90), 111603, 111760 avoti. |
| 43752 Oh, Ship! | 12320 = 1, 24 h | NPC 111449 × 1, NPC 111455 × 1, NPC 111603 × 1 | Trūkst apgabalu grupas. Jāizseko 111449 (burvestība/efekts 222056/90), 111455, 111603 avoti. |
| 43769 Ley Race | 12469 = 1, 72 h | NPC 109958 × 1, saruna 110903 × 1 | Jāizseko 109958 (burvestība/efekts 218847/134), 110903 avoti. |
| 43771 The Magic of Flight | 12470 = 1, 72 h | NPC 110004 × 1 | Jāizseko 110004 avots. |
| 43772 Enigmatic | 12471 = 1, 72 h | NPC 110005 × 1, NPC 113364 × 6 | Trūkst apgabalu grupas. Jāizseko 110005, 113364 avoti. |
| 43827 Stormwing the Portals | 11452 = 2, 24 h | NPC 97983 × 1, NPC 97984 × 1, NPC 97985 × 1, NPC 98186 × 3 | Kopīgs darba stāvoklis ar 41930:1. Darba apgabalā ir 97983 (1), 97984 (1), 97985 (1), 98186 (3). Jāpārbauda visas darbības un atlīdzība. |
| 43951 An Overdue Debt | 11122 = 2, 24 h | NPC 104365 × 6 | Kopīgs darba stāvoklis ar 41451:1. Jāizseko 104365 avots. |

## 8. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 43964 A Jarl's Feast | 12398 = 1, 24 h | josla, NPC 112134 × 100 (1 p.), NPC 112135 × 20 (5 p.), NPC 112136 × 10 (10 p.), NPC 112137 × 5 (20 p.), objekts 253119 × 20 (5 p.), NPC 112225 × 1 | Kopīgs darba stāvoklis ar 41794:1. Trūkst apgabalu grupas. Jāizseko 112134, 112135, 112136, 112137, 253119, 112225 avoti. Izvietoto avotu teorētiskā summa 0/100 p. |
| 45049 Like the Wind | 12770 = 1, 72 h | NPC 115907 × 1, saruna 115906 × 1 | Jāizseko 115907 (burvestība/efekts 230336/90), 115906 avoti. |
| 45559 Behind Enemy Portals | 12905 = 4, 24 h | NPC 117100 × 1, NPC 117304 × 1 | Jāizseko 117100 (burvestība/efekts 233153/90), 117304 avoti. |
| 41339 Supplies Needed: Stonehide Leather | 10997 = 1, 24 h | priekšmets 124113 × 40 | Darba apgabalā ir 124113 (1). Jāpārbauda visas darbības un atlīdzība. |
| 42077 Waking Nightmares | 11568 = 1, 24 h | NPC 91044 × 12, NPC 105960 × 8, NPC 105973 × 1 | Jāizseko 105960, 105973 avoti. |
| 42080 Bastion of Bradensbrook | 11570 = 1, 24 h | NPC 93999 × 6, NPC 93966 × 8, NPC 106012 × 4 | Jāizseko 93999, 106012 (burvestība/efekts 210113/28) avoti. |
| 42087 Green Horror | 11574 = 1, 24 h | josla, NPC 105823 × 50 (2 p.), NPC 105826 × 25 (4 p.), NPC 106067 × 100 (1 p.) | Trūkst apgabalu grupas. Jāizseko 105823, 105826, 106067 (burvestība/efekts 209880/90) avoti. Izvietoto avotu teorētiskā summa 0/100 p. |
| 42124 Hags and Hexes | 11604 = 1, 24 h | NPC 106372 × 5, NPC 106369 × 7, NPC 106384 × 1 | Jāizseko 106372, 106369, 106384 avoti. |
| 42145 Out of the Woodwork | 11615 = 1, 24 h | josla, NPC 106419 × 13 (8 p.), NPC 106467 × 100000 (-5 p.) | Jāizseko 106419 avots. Izvietoto avotu teorētiskā summa 0/100 p. |
| 42174 Champions of Elune | 11636 = 1, 24 h | josla, NPC 97796 × 50 (2 p.), NPC 97808 × 17 (6 p.), NPC 98757 × 9 (12 p.), saruna 106638 × 1 | Jāizseko 97796, 97808, 98757, 106638 avoti. Izvietoto avotu teorētiskā summa 0/100 p. |

## 9. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 43336 Purge of the Nightmare | 12173 = 1, 24 h | josla, NPC 92383 × 17 (6 p.), NPC 95951 × 17 (6 p.), NPC 106842 × 67 (1.5 p.), objekts 251766 × 13 (8 p.), NPC 110423 × 5 (24 p.) | Darba apgabalā ir 92383 (12), 95951 (19), 106842 (8), 251766 (21), 110423 (1). Jāpārbauda visas darbības un atlīdzība. Izvietoto avotu teorētiskā summa 314/100 p. |
| 43457 WANTED: Theryssia | 12152 = 1, 24 h | NPC 92423 × 1 | Trūkst apgabalu grupas. Jāizseko 92423 avots. |
| 43753 Ley Race | 12475 = 1, 72 h | NPC 109958 × 1, saruna 110903 × 1 | Jāizseko 109958 (burvestība/efekts 218847/134), 110903 avoti. |
| 43755 The Magic of Flight | 12476 = 1, 72 h | NPC 110004 × 1 | Jāizseko 110004 avots. |
| 43756 Enigmatic | 12477 = 1, 72 h | NPC 110005 × 1, NPC 113364 × 6 | Trūkst apgabalu grupas. Jāizseko 110005, 113364 avoti. |
| 43784 What a Nightmare | 11521 = 2, 24 h | NPC 109932 × 50, NPC 111359 × 1 | Kopīgs darba stāvoklis ar 41996:1. Jāizseko 111359 (1 zonā) avots. |
| 44011 Lost Wisp | 12414 = 1, 24 h | NPC 112247 × 10 | Jāizseko 112247 avots. |
| 44298 WANTED: Dreadbog | 12506 = 1, 24 h | NPC 97517 × 1 | Kopīgs darba stāvoklis ar 44303:3. Trūkst apgabalu grupas. Jāizseko 97517 (1 zonā) avots. |
| 44301 WANTED: Bahagar | 12510 = 1, 24 h | NPC 110562 × 1 | Kopīgs darba stāvoklis ar 44305:3. Trūkst apgabalu grupas. Jāizseko 110562 (1 zonā) avots. |
| 45047 Like the Wind | 12768 = 1, 72 h | NPC 115907 × 1, saruna 115906 × 1 | Jāizseko 115907 (burvestība/efekts 230336/90), 115906 avoti. |

## 10. grupa

| Kvests | Stāvoklis un ilgums | Mērķi | Pārbaudes rezultāts |
| --- | --- | --- | --- |
| 42082 The Shattered Locus | 11573 = 1, 24 h | josla, NPC 105554 × 13 (8 p.), NPC 105585 × 25 (4 p.), NPC 105613 × 15 (7 p.), objekts 249405 × 13 (8 p.), objekts 249413 × 13 (8 p.), objekts 249414 × 13 (8 p.) | Jāizseko 105585, 249405, 249413, 249414 avoti. Izvietoto avotu teorētiskā summa 195/100 p. |
| 43774 Ley Race | 12472 = 1, 72 h | NPC 109958 × 1, saruna 110903 × 1 | Jāizseko 109958 (burvestība/efekts 218847/134), 110903 avoti. |
| 43777 The Magic of Flight | 12473 = 1, 72 h | NPC 110004 × 1 | Jāizseko 110004 avots. |
| 43807 Withered Wrangling: Ambervale | 12333 = 1, 24 h | NPC 112801 × 10 | Jāizseko 112801 avots. |
| 44017 WANTED: Apothecary Faldren | 12393 = 1, 24 h | NPC 110870 × 1 | Trūkst apgabalu grupas. Jāizseko 110870 (1 zonā) avots. |
| 44018 WANTED: Magister Phaedris | 12394 = 1, 18 h | NPC 109954 × 1 | Kopīgs darba stāvoklis ar 44027:3. Trūkst apgabalu grupas. Jāizseko 109954 (1 zonā) avots. |
| 44157 Withered Wrangling: Tel'anor | 12450 = 1, 24 h | NPC 112801 × 10 | Jāizseko 112801 avots. |
| 44158 Withered Wrangling: Falanaar | 12451 = 1, 24 h | NPC 112801 × 10 | Jāizseko 112801 avots. |
| 45032 Like the Wind | 12761 = 1, 72 h | NPC 115907 × 1, saruna 115906 × 1 | Jāizseko 115907 (burvestība/efekts 230336/90), 115906 avoti. |
| 43445 Air Superiority | 12209 = 1, 24 h | NPC 114298 × 100 | Jāizseko 114298 avots. |

## Darba serveri un pierādījumi

Četri atsevišķie labojumi ir 6a6ae88c6, 0fccfd1e2, 68a7e56d2 un c140ac4a7. Visiem četriem darba MySQL apstiprināja migrāciju statusu RELEASED. Abos darba kontrolstartos bnetserver un worldserver sasniedza gatavību un noslēdzās ar kodu 0. Avāriju mapē bija 0 failu, un DBErrors.log saglabāja 14 337 baitus. Izolētā MariaDB noslēdzās ar kodu 0. No šīs pārbaudes tēliem noņemti divi priekšmeti un divi valūtas ieraksti.

Arhīvā fixed/2026-12-10-quest-ten-by-ten/ saglabātas 213 diagnostikas kopijas ar pārbaudītu SHA-256. Manifesta SHA-256 ir CC81909A5E2C2CB7904CA9B0153A3BD327C706DE6D7F437F565764F12FAC109A. Izdzēsti 13 pagaidu būves faili, atbrīvojot 993 338 884 baitus. Dzēšanas manifesta SHA-256 ir D24A0B07FB7B12E235C47165A3A9406BF9C703A3024AF5C6A1906A8487DBEE42. Saglabāta tūlītējā atkopšanas kopija pirms enkuru labojuma un pārbaudītas darba bināro failu, konfigurāciju un bibliotēku kontrolsummas.

Coastal Gloom nepabeigtās pārbaudes stdout, stderr un diagnostika saglabāti lokāli .codex/quest-audit-ten-by-ten-2026-12-10/43738-fixed/. Pārbaudītā kandidāta migrācija palika testa mapē.
