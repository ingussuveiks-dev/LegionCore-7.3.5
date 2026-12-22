# Sešas Stormwind apsargu patruļas

Stormwind Guard 68 sešiem izvietojumiem jau bija Waypoint kustības veids, bet nebija `creature_addon` ceļa. TDB 735.00 world arhīvā katram ir tā pati 7.3.5 sākuma pozīcija un piesaistīts četru punktu maršruts ar divām pieturvietām.

| Apsarga GUID | Apgabals | TDB ceļš | Pauzes sekundēs |
|---|---:|---:|---:|
| 265245 | 5148 | 3140480 | 38 / 38 |
| 265335 | 5151 | 3137580 | 38 / 38 |
| 265759 | 5150 | 3146300 | 38 / 0 |
| 265787 | 5150 | 3144210 | 38 / 0 |
| 266033 | 5390 | 3141190 | 38 / 0 |
| 266160 | 5151 | 3140690 | 38 / 38 |

`2026_12_22_08_stormwind_outer_guard_rounds.sql` atjauno 24 vēsturiskos punktus un piesaista tos sešiem parastās Stormwind fāzes aktieriem. Esošs ceļš tiek saglabāts, atšķirīgi punkti liedz piesaisti, un apsargs ar tukšu ceļu saglabā savu addon rekvizītus. Blakus esošo 265903 un 265950 ceļu rekvizīti tika salīdzināti pirms un pēc.

## Serveris

Divkārtēja migrācijas izpilde MySQL pagaidu tabulās atstāja sešas piesaistes, 24 punktus un deviņas 38 sekunžu pauzes. Native 7.3.5 pārbaudē pirms labojuma visi seši apsargi stāvēja sākumpunktā. Pēc labojuma katram pārbaudīta grīda 21 posma punktā, redzamības līnija VMAP ģeometrijā, abu pieturu sasniegšana un atgriešanās. Novērotie gaidīšanas logi bija ap 38–39 sekundēm plānotajās pieturās un zem vienas sekundes punktos bez pauzes. Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0. Darba DB ieraksts ir `RELEASED` un atbilst SQL SHA-1.

Pārbaudēs neradās avārijas, brīdinājumi, assert vai jauni DBErrors ieraksti. Pierādījumi un SHA-256 saraksts ir `build-extractors/bin/Release/fixed/2026-12-22-stormwind-outer-guard-rounds/`. Dzēstas trīs atjaunojamas testbūves datnes, kopā 88 158 171 baits. Pārbaudītas 193 saglabāto datņu kontrolsummas.

## Klients

Atvērta visu sešu patruļu vizuālā pārbaude uz vietas un atkārtota aktieru parādīšanās pēc klienta atkārtotas pieslēgšanās.
