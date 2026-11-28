# 3. 10×10 SmartAI pāreju audits

2026. gada 28. novembrī padziļināti pārbaudītas 100 pārejas 38 agrīno zonu tēliem. No atlases izslēgti 67 tēli no pirmajām divām partijām. No 556 atlikušajām kandidātpārejām visām bija strukturāli derīga saite. Atlasīto pāreju darbībās konstatētas divas atsevišķas progresa problēmas. [Pirmais audits](early-smartai-ten-by-ten-2026-11-28.md), [otrais audits](early-smartai-ten-by-ten-02-2026-11-28.md)

## Konstatētās problēmas

- **The Wolf and The Kodo (25205), ieskaites un teleporta saņēmējs.** Shin Stonepillar (`39380`) sarunas izvēlne `11209/0` liek sarunas dalībniekam izpildīt `73840`, kas ir atrodama 26972 burvestību katalogā. Dzīvajos datos šai opcijai un tās SmartAI notikumam nav kvesta nosacījuma. The Kodo (`39365`) ieskaites notikums `6→7` un piecas sekundes vēlāk sekojošais teleporta notikums `8→9` katrs no jauna izsauc `SMART_TARGET_CLOSEST_PLAYER` (`21`, 20 jardi). Abās rindās trūkst saites ar sākotnējo sarunas dalībnieku vai konkrētu kvesta mēģinājumu. Ja tuvākais spēlētājs mainās, kvestu var ieskaitīt vienam un teleportēt otru. Teleporta darbība pirms pārcelšanas nepārbauda kvesta statusu. Ja sākotnējais dalībnieks vairs nav diapazonā un neviena cita tur nav, abām darbībām trūkst mērķa. Tuvākā spēlētāja izvēle apstiprināta faktiskajā `SmartScript::GetTargets` un `Creature::SelectNearestPlayer` ceļā.
- Kodo ainā ir divi statiski novietojumi. `146730818` izmanto šablona ķēdi, savukārt `146730816` ir atsevišķs GUID skripts. SmartAI šo GUID skriptu ielādē šablona vietā. Pāreja `4→5` uzliek `29266` tieši tēlam `146730816`, bet beigās `8→9` auru noņem tuvākajam `39365`. Auras noņemšanas mērķis tādēļ jāpārbauda kopā ar abiem novietojumiem. Kvesta īpašnieka piesaiste, atkārtota sarunas izvēle, pilns ainas maršruts un divu spēlētāju pārbaude klientā paliek atvērta.
- **Protecting the Shipment (309), Huldar (`2057`).** Pieņemšanas replika iedarbina divus `1981` uzbrucējus. Savukārt `3→4` izsauc ieskaiti no `EVADE` visiem spēlētājiem 15 jardos ar kvestu žurnālā un tad atskaņo uzvaras repliku. `EVADE` iestājas arī tad, kad cīņa beidzas bez uzbrucēju nāves. Šai pārejai nav uzbrucēju nāves, konkrētā mēģinājuma vai grupas pārbaudes. `309` dzīvajos datos ir notikuma karogs `2` un nav atsevišķu mērķa rindu, tāpēc šo rezultātu nosaka tieši `AreaExploredOrEventHappens`. Tā izsauc arī `Deprecated function AreaExploredOrEventHappens called for quest` diagnostiku, kad mērķa spēlētājam kvests ir žurnālā. Atsevišķās `273` un `13639` ierašanās pārejas ar `AREATRIGGER` mērķiem netika pieskaitītas šai atradnei. Abu uzbrucēju iznākums, pavadoņa pēdējais sitiens, pārtraukts mēģinājums un grupas ieskaite klientā vēl jāpārbauda.

## Papildu pārbaudes

- **Kodo labojums uzstādīts.** Ieskaite un pārcelšana izpildās tikai īstajam vilkā iekāpušajam spēlētājam. Pārbaudīta atkārtota izkāpšana un startēšana, cita spēlētāja klātbūtne un vietējā teleporta apstiprinājums. [Labojums un pārbaudes](wolf-kodo-fable-2026-11-28.md)
- **Huldar ķēde paliek atvērta.** Salīdzinājumam pārskatīts viss 1:46 jaunāka klienta ieraksts ik pēc piecām sekundēm. Tajā redzama Miran aiziešana, pirmais divu uzbrucēju vilnis, otrais vilnis ar Saean un uzvaras replika pēc pēdējās cīņas. Dzīvais skripts izsauc tikai pirmos divus uzbrucējus. Kaitīgās `EVADE` ieskaites nomaiņai jāņem vērā arī trūkstošais otrais vilnis. Jaunāka klienta ieraksts viens pats neapstiprina 26972 laika parametrus vai mērķu ID. [Huldar spēles ieraksts](https://www.youtube.com/watch?v=PlAPDu9A3iM)

- **Forced to Watch from Afar (313).** Sarunu izvēlnes `11455/11456/11457` rāda opciju `0` ar aktīvu `313`. Katrs no trim kalniešiem runā, dod savu atšķirīgo mērķi sarunas dalībniekam un aizver viņa izvēlni. Visiem trim mērķiem vajadzīgs viens punkts.
- **Loss Reduction (25179) un Do the Right Thing (28189).** Pārbaudītas klikšķa burvestības `73705` un `89095`, kā arī SmartAI notikumu aktīvā kvesta nosacījumi. Pirmajā ķēdē grunts pieceļas, dod ieskaiti un seko izraisītājam. Otrajā ķēdē NPC sāk kustību pie klikšķinātāja, dod ieskaiti un pēc 3,5 sekundēm pazūd.
- **Pushing Forward (25792) un The Public Servant (433).** `77314` mērķa nosacījums norāda uz totemu `41202`, kura trāpījuma ķēde dod ieskaiti un izsauc paša totema nāvi. `77819` mērķa nosacījums norāda uz iesprūdušo kalnraci `41671`. Ieskaitei seko runa, `77820` un pazušana pēc divām sekundēm. Vienlaicīgs trāpījums un parastās nāves ieskaite atsevišķi netika vingrināti.
- **An Ounce of Prevention (13925).** `2071`, `2165` un `2237` izmanto jau pārbaudīto `65188` mērķa atlasi un `34373` ieskaiti no īstā priekšmeta lietotāja. Pēc ieskaites seko uzbrukuma mēģinājums un 20 sekunžu aizvākšana. Pāreju komentāros minētas 10 sekundes. [Lifebringer labojums](lifebringer-sapling-2026-11-22.md)
- **Stifled Pride (29524).** `54586` veselības robežas loģika padod īsto dalībnieku `DATA_SET(29524, 1)` ķēdei. Draudzīgā frakcija, teksts un ieskaite ir tie paši soļi, kas pārbaudīti iepriekš spēlētāja, mājdzīvnieka un aizbildņa gadījumos. [Wandering Isle pārbaude](wandering-isle-sparring-2026-11-25.md)

## Pārbaudes tvērums un diagnostika

- Avots ir dzīvas MariaDB 11.4.9 lasīšanas transakcijas, projekta versijas SmartAI kods un LegionCore 26972 DB2 lasītājs. Atlasīti pozitīvi `source_type=0` SmartAI šabloni ar minimālo līmeni līdz 20 un statisku novietojumu kartēs 0, 1, 654, 648, 860 vai 1116. Priekšroka dota tēliem, kas ir tiešs 1.–20. līmeņa vai dinamiski mērogojama kvesta mērķis. Tabulas kolonna rāda tiešos mērķus. Huldar kvesta ieskaite nāk no notikuma, tāpēc pie viņa nav tiešā mērķa ID.
- Struktūras pārbaude izmantoja `WORLD_SEL_SMART_SCRIPTS` kārtošanu, `FindLinkedEvent` pirmo atbilstošo ID un izlaides būves filtrus atklātās pasaules grūtībai 0. No 100 pārbaudēm 35 sākās ķēdes vidū. Visām 31 fāzē ierobežotajām pārejām atrasta saderīga sākuma fāze. Faktiskā fāzes sasniegšana paliek klienta pārbaude.
- Salīdzināti 164 atšķirīgi skripta rindas un izpildītāja pāri, 26 burvestību atsauces pret 26972 `Spell.db2`, 17 tēlu atsauces, 16 kredīta mērķi un 14 teksta grupas. Šīm atsaucēm atrasti atbilstoši ieraksti. Atlasītajās ķēdēs nebija darbību sarakstu vai maršruta izsaukumu. Divi papildu SQL pieprasījumi sākumā izmantoja neatbilstošus šīs shēmas kolonnu nosaukumus. Koriģētās versijas pabeidzās bez SQL kļūdām.
- Kataloga pārbaudē un atkārtotajā atlases pārbaudē nebija jaunu vai mainītu avāriju failu, jaunu servera brīdinājumu, kļūdu, assert vai `DBErrors.log` papildinājumu. `worldserver` un `bnetserver` netika palaisti. Šajā partijā mainīts tikai audita dokuments. Abu kvestu labojumi un spēles klienta pārbaude paliek atvērti.
- Izdzēsti divi pagaidu kataloga būvējuma faili `EarlySpellCatalog.exe` un `EarlySpellCatalog.obj`, kopā 228 577 baiti. Kanonisko serveru EXE un konfigurācijas SHA-256 pirms un pēc tīrīšanas sakrita. Vietējie nolasījumi, diagnostika un dzēšanas uzskaite saglabāta ignorētajā `.codex/ten-ten-03-20261128` mapē.

## 100 pāreju saraksts

### Partija 1

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 39270 Injured Razor Hill Grunt | 0:4922,1:14 | 25179 | 0 → 1 → 2 → 3 → 4 | Saite derīga |
| 39270 Injured Razor Hill Grunt | 0:4922,1:14 | 25179 | 1 → 2 → 3 → 4 | Saite derīga |
| 39270 Injured Razor Hill Grunt | 0:4922,1:14 | 25179 | 2 → 3 → 4 | Saite derīga |
| 39270 Injured Razor Hill Grunt | 0:4922,1:14 | 25179 | 3 → 4 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 0 → 1 → 2 → 3 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 1 → 2 → 3 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 2 → 3 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 4 → 5 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 6 → 7 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 8 → 9 → 10 | Saite derīga |

### Partija 2

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 9 → 10 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 11 → 12 → 13 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 12 → 13 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 14 → 15 | Saite derīga |
| 39317 Northwatch Scout | 1:14,1:6451 | 25172 | 18 → 5 | Saite derīga |
| 39365 The Kodo | 1:14 | 25205 | 1 → 2 | Saite derīga |
| 39365 The Kodo | 1:14 | 25205 | 4 → 5 | Saite derīga |
| 39365 The Kodo | 1:14 | 25205 | 6 → 7 | Ieskaiti nosaka pēc tuvuma |
| 39365 The Kodo | 1:14 | 25205 | 8 → 9 | Teleportu nosaka pēc tuvuma |
| 40991 Mountaineer Dunstan | 0:1 | 313 | 0 → 1 → 2 | Saite derīga |

### Partija 3

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 40991 Mountaineer Dunstan | 0:1 | 313 | 1 → 2 | Saite derīga |
| 40994 Mountaineer Lewin | 0:1 | 313 | 0 → 1 → 2 | Saite derīga |
| 40994 Mountaineer Lewin | 0:1 | 313 | 1 → 2 | Saite derīga |
| 41056 Mountaineer Valgrum | 0:1 | 313 | 0 → 1 → 2 | Saite derīga |
| 41056 Mountaineer Valgrum | 0:1 | 313 | 1 → 2 | Saite derīga |
| 41202 Constriction Totem | 0:1 | 25792 | 0 → 1 | Saite derīga |
| 41671 Trapped Miner | 0:1 | 433 | 0 → 1 → 2 → 3 | Saite derīga |
| 41671 Trapped Miner | 0:1 | 433 | 1 → 2 → 3 | Saite derīga |
| 41671 Trapped Miner | 0:1 | 433 | 2 → 3 | Saite derīga |
| 42046 Burning Bomber Credit | 0:1,0:40,1:406 | 26078 | 0 → 1 | Saite derīga |

### Partija 4

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 42224 Repaired Mechano-Tank | 0:6457 | 26333 | 0 → 1 | Saite derīga |
| 45196 Orc Sea Dog | 0:130 | 27226 | 2 → 3 | Saite derīga |
| 45883 7th Legion Scout | 0:130 | 27548 | 2 → 3 | Saite derīga |
| 46268 Survivor | 0:1 | 27671 | 0 → 1 | Saite derīga |
| 47872 Human Seedling | 0:267 | 28189 | 0 → 1 → 2 → 3 | Saite derīga |
| 47872 Human Seedling | 0:267 | 28189 | 1 → 2 → 3 | Saite derīga |
| 47872 Human Seedling | 0:267 | 28189 | 2 → 3 | Saite derīga |
| 49230 Marshal Redpath | 0:6454 | 24960 | 0 → 1 | Saite derīga |
| 49231 Valdred Moray | 0:6454 | 24960 | 0 → 1 | Saite derīga |
| 49424 Marshal Redpath | 0:6454 | 24971 | 0 → 1 | Saite derīga |

### Partija 5

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 54586 Huojin Trainee | 860:5736 | 29524 | 1 → 2 → 3 | Saite derīga |
| 54586 Huojin Trainee | 860:5736 | 29524 | 2 → 3 | Saite derīga |
| 1512 Duskbat | 0:6454 | — | 1 → 2 | Saite derīga |
| 1539 Scarlet Neophyte | 0:85 | — | 0 → 1 | Saite derīga |
| 1540 Scarlet Vanguard | 0:85 | — | 0 → 1 | Saite derīga |
| 1548 Cursed Darkhound | 0:85 | — | 1 → 2 | Saite derīga |
| 1549 Ravenous Darkhound | 0:85 | — | 1 → 2 | Saite derīga |
| 1549 Ravenous Darkhound | 0:85 | — | 3 → 4 | Saite derīga |
| 1553 Greater Duskbat | 0:85 | — | 1 → 2 | Saite derīga |
| 1554 Vampiric Duskbat | 0:85 | — | 1 → 2 | Saite derīga |

### Partija 6

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 1931 Captured Scarlet Zealot | 0:85 | — | 0 → 1 | Saite derīga |
| 1931 Captured Scarlet Zealot | 0:85 | — | 2 → 3 | Saite derīga |
| 2057 Huldar | 0:38 | — | 3 → 4 | Ieskaiti var iedarbināt kaujas pārtraukšana |
| 2071 Moonstalker Matriarch | 1:148 | — | 2 → 3 → 4 → 5 | Saite derīga |
| 2071 Moonstalker Matriarch | 1:148 | — | 3 → 4 → 5 | Saite derīga |
| 2071 Moonstalker Matriarch | 1:148 | — | 4 → 5 | Saite derīga |
| 2165 Grizzled Thistle Bear | 1:148 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 2165 Grizzled Thistle Bear | 1:148 | — | 1 → 2 → 3 | Saite derīga |
| 2165 Grizzled Thistle Bear | 1:148 | — | 2 → 3 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 0 → 1 → 2 → 3 | Saite derīga |

### Partija 7

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 2184 Lady Moongazer | 1:148 | — | 1 → 2 → 3 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 2 → 3 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 4 → 5 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 6 → 7 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 8 → 9 → 10 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 9 → 10 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 11 → 12 → 13 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 12 → 13 | Saite derīga |
| 2184 Lady Moongazer | 1:148 | — | 14 → 15 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 0 → 1 → 2 → 3 | Saite derīga |

### Partija 8

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 2206 Greymist Hunter | 1:148 | — | 1 → 2 → 3 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 2 → 3 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 4 → 5 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 6 → 7 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 8 → 9 → 10 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 9 → 10 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 11 → 12 → 13 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 12 → 13 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 14 → 15 | Saite derīga |
| 2206 Greymist Hunter | 1:148 | — | 18 → 19 | Saite derīga |

### Partija 9

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 2211 Captured Mountaineer | 0:85 | — | 0 → 1 | Saite derīga |
| 2211 Captured Mountaineer | 0:85 | — | 2 → 3 | Saite derīga |
| 2237 Moonstalker Sire | 1:148 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 2237 Moonstalker Sire | 1:148 | — | 1 → 2 → 3 | Saite derīga |
| 2237 Moonstalker Sire | 1:148 | — | 2 → 3 | Saite derīga |
| 2270 Hillsbrad Sentry | 0:267 | — | 0 → 1 → 2 | Saite derīga |
| 2270 Hillsbrad Sentry | 0:267 | — | 1 → 2 | Saite derīga |
| 2958 Prairie Wolf | 1:215 | — | 0 → 1 | Saite derīga |
| 2960 Prairie Wolf Alpha | 1:215,1:1638 | — | 0 → 1 | Saite derīga |
| 3271 Razormane Mystic | 1:17 | — | 4 → 5 → 6 | Saite derīga |

### Partija 10

| Tēls | Karte un zona | Tiešie kvestu mērķi | Notikumu ID | Rezultāts |
| --- | --- | --- | --- | --- | --- |
| 3271 Razormane Mystic | 1:17 | — | 5 → 6 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 0 → 1 → 2 → 3 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 1 → 2 → 3 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 2 → 3 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 4 → 5 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 6 → 7 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 8 → 9 → 10 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 9 → 10 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 11 → 12 → 13 | Saite derīga |
| 3273 Kolkar Stormer | 1:17 | — | 12 → 13 | Saite derīga |
