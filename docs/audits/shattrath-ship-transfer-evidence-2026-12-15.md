# Khadgara pārcelšanās uz Shattrath kuģiem

*The Battle for Shattrath* 33731 un 34099 pašlaik pārceļ spēlētāju uz katru klāju pēc atbilstošās Khadgara sarunas. Ierašanos serveris ieskaita pēc tuvās pārcelšanas apstiprinājuma un galamērķa pārbaudes. Iepriekšējās zondes pārbaudīja abus ierašanās posmus un atlīdzību abām frakcijām. Violetā burbuļa lidojuma atjaunošana un pilnā klienta izspēle paliek atvērtas. [Scenārija pārbaudes](draenor-open-six-2026-12-11.md#the-battle-for-shattrath-33731-un-34099)

## Spēles ieraksts

2015. gada Alliance ierakstā apskatīti abi pārcelšanās posmi bez skaņas. Ap 3:39 Khadgars aicina runāt par braucienu. Ap 3:43 spēlētājs vēl ir piestātnē, bet ap 3:55–4:00 pārvietojas violetā burbulī pie ārējā karakuģa un pēc nolaišanās atgūst vadību. Pie otrās pārcelšanās ap 4:51–5:01 atkal redzams burbulis lidojumā gar kuģa torni un nolaišanās uz flagmaņa. Abos lidojumos portrets rāda mazu violetu burbuli. Apskatītas šo posmu daļas, tāpēc precīzie izlidošanas kadri, lidojumu ilgums un skaņa nav apstiprināti. [Pirmā pārcelšanās](https://www.youtube.com/watch?v=kM7jsK2K6NM&t=223s) · [Otrā pārcelšanās](https://www.youtube.com/watch?v=kM7jsK2K6NM&t=291s) · [Scenārija secība](https://warcraft.wiki.gg/wiki/The_Battle_for_Shattrath)

## 7.3.5 dati un WoD salīdzinājums

26972 `TaxiPathNode` kartē 1207 satur četrus ceļus. Katram `TaxiPath` sākuma un beigu taksometra mezgli ir 0, un cena ir 0. Attālumi ir no darba scenārija piestātnes līdz ceļa pirmajam punktam un no pēdējā punkta līdz klājiem.

| Ceļš | Punkti | Augstums | Piestātne līdz sākumam | Beigas līdz ārējam klājam | Beigas līdz flagmanim |
|---|---:|---|---:|---:|---:|
| 4112 | 8 | 0 | 72,4 | 259,8 | 87,0 |
| 4113 | 10 | 0 | 88,7 | 349,0 | 184,3 |
| 4114 | 8 | 11,831 | 81,3 | 214,8 | 174,9 |
| 4202 | 7 | 1,949–25,580 | 181,1 | 12,5 | 296,7 |

4202 sākas punktā `3591.970, 2877.753, 1.949` un beidzas punktā `3909.108, 2870.151, 18.162`. Khadgara piestātne ir `3598.400, 3058.710, 1.949`, un klāju ģeometrijas zondēs pārbaudītie ierašanās punkti ir `3912.000, 2858.000, 19.052` un `3696.300, 3076.920, 18.065`. 4202 var kalpot kā norāde uz lidojuma datiem pie ārējā kuģa. Vēl jāpierāda tā izmantošana un saikne ar Khadgara sarunu.

No 26972 kataloga nolasīti visi 205 `SEND_TAXI` efekti, no 19116 un 21742 attiecīgi 135 un 146. Kontroles pārbaude katrā atrada zināmo 4442 Talon Watch maršrutu. Neviens efekts neatsaucas uz četriem tabulā uzskaitītajiem ceļiem. [WoD 19116 efektu dati](https://wago.tools/api/casc/801787?download&version=6.0.3.19116) · [WoD 21742 efektu dati](https://wago.tools/api/casc/801787?download&version=6.2.4.21742)

TDB 735.00 *Flight Bubble* veidnēm 89738, 89739, 89740 un 89743 ir 46710 attēlojums, kas 26972 norāda uz neredzamu modeli (`invisiblestalker.m2`). Darba veidnēm transportlīdzekļa ID ir 0. Pārbaudītajos 26972, 19116 un 21742 burvestību datos nav izsaukšanas efekta ar šiem četriem aktieriem. Burbuļa nosaukums ir meklēšanas pavediens. Lai noteiktu lidojuma aktieri, vajadzīga piesaiste violetajam vizuālajam efektam vai pārvietošanās datiem.

Reforged atsaucē ir 1200 ms aizkave, teleportācijas vizuālais efekts un tūlītēja pozīcijas maiņa uz klāju. Vietējais pārbaudītais 69 kadru 26972 pakešu fragments neaptver šo sarunu, kustību vai ierašanos. Abu lidojumu atjaunošanai vajag attiecīgo pārcelšanās pakešu ierakstu vai maršruta un dalībnieka sasaisti ar oriģinālo ainu vai servera datiem. Šajā izpētē pārbaudīti dati un video. Darba servera būve un datubāze netika mainītas.

26972 `TaxiPath`, `TaxiPathNode` un `SpellEffect` datu SHA-256 ir attiecīgi `9ff4bb57661020abd6566e2db75e071a124bad4937f49178298c9f5b231d9e3b`, `1c03eb540d9472f076cb5043a5dbf84cbf05d46add56725b0d45beed917a0425` un `dfcb7076421e3b99fb23e769acddb9215d051069fe5e7488fc33b67770c194db`.

## Burbuļa vizuālie dati

26972 burvestību attēlojumi izsekoti no `SpellXSpellVisual` caur `SpellVisualEvent` un `SpellVisualKitModelAttach` līdz `SpellVisualEffectName.ModelFileDataID`. Modeļu nosaukumi salīdzināti ar klienta failu sarakstu. Trīs atrastie piemēri parāda, kāpēc vizuālais modelis vien neidentificē lidojuma burvestību.

| Burvestība | Klienta modelis | Spēles efekts |
|---|---|---|
| 172702 *Bubble* | Attēlojums 43221, komplekts 49631, `spells/bubble_spell.m2` | Vienīgais efekts 245515 ir kosmētiska aura. Tās krāsa un izmērs lidojumā jāsalīdzina klientā. |
| 168831 *Bubbly* | Attēlojums 41941, tas pats `spells/bubble_spell.m2` | Aura 239127 piešķir skolas imunitāti. |
| 170665 *Barrier* | Attēlojums 42536, komplekts 48617, `spells/arcaneforceshield_purple.m2` | Periodiski izsauc 170664 un izveido laukuma sprūdu 3055. Violetais modelis ir kandidāts atsevišķam attēlojumam. |

26972 `SpellEffect` sasaista Shattrath *Time Stop* 167264 ar notikumu 41623. Šī ir pārbaudāma saite ar scenārija notikumu. Pārbaudītajos efektos tāda saite ar iekāpšanu vai ierašanos uz otra kuģa netika atrasta. Šo modeļu pārbaude precizē attēlojuma iespējas, savukārt abu lidojumu kustības un ierašanās posmiem joprojām vajadzīgs atbilstošs maršruts. Šajā solī pārbaudīti dati. Klienta izspēle un izmaiņas darba serverī netika veiktas.
