# Legion Skinning uzdevumu rotācijas

Sešiem 26972 Skinning uzdevumiem bija priekšmetu avoti un apgabalu grupas. Darba datos trūka rotācijas ierakstu. Izmantoti esošie mērķu pasaules stāvokļi, grupas un parastais 12 stundu rotācijas ilgums. Visos gadījumos saglabāti esošie radījumi un laupījuma tabulas.

| Kvests | Zona | Pasaules stāvoklis |
| --- | --- | ---: |
| 41238 *Calcified Wormscales* | Highmountain | 10900 |
| 41322 *Unscratched Hippogryph Scale* | Azsuna | 10986 |
| 41334 *Musky Bear Hide* | Val’sharah | 10993 |
| 41336 *Bristly Musken Hide* | Stormheim | 10994 |
| 41337 *Pristine Stag Hide* | Val’sharah | 10995 |
| 41342 *Thick Bear Hide* | Stormheim | 11000 |

*Bristly Musken Hide* 41336 agrāk bija pieskaitīts Val’sharah. 26972 apgabalu grupa 4276, 45727 atslēgšanas prasība, kartes marķieru karte 1017 un darba datos esošie *Wild Plains Runehorn* izvietojumi rāda Stormheim. Rotācijas zonas klasifikācija pieskaņota faktiskajam kvestam. [Vietas apraksts](https://www.wowhead.com/ptr/quest%3D41336/bristly-musken-hide)

Izolētā sākuma pārbaudē apstiprinājās visu sešu rotāciju trūkums. Divreiz piemērojot migrāciju, serveris ielādēja tās pašas sešas rotācijas un Stormheim klasifikāciju. Pārbaudītas abas frakcijas, vietējie radījumu izvietojumi, 75 `Skinning` punktu un 41694 vai 45727 prasības, atteikums citā zonā, divpadsmit vietējās ādas un precīzs patēriņš vienā atlīdzībā. `Test-QuestObjectLootNative.ps1 -LegionSkinningWorldQuests` pārbaudīja arī sešus agrāk salabotos uzdevumus. Kopā izmantoti 17 konkrēti sākotnējo radījumu izvietojumi. Testa laupījuma ceļš sākās pie attiecīgā radījuma līķa ar piesaistītu īpašnieku. Klientā paliek pārbaudāma kauja, rotācijas marķieri un parādīšanās secība.

Darba migrācijas `RELEASED` ieraksta SHA-1 ir `F6026C4C93722968D3AD8EA2430AD6CDCA7703D6`. Darba datos pārbaudīti seši mērķi, pasaules stāvokļi un zonas. Pēcpārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju. Izolētie sākotnējie dati saglabāti un 34 sintētiskie atlīdzības ieraksti noņemti. Arhīvā `build-extractors/bin/Release/fixed/2026-12-08-legion-skinning-rotations/` ir 87 pārbaudītas diagnostikas kopijas ar manifesta SHA-256 `AFA642F95076BF0FA43BC999F251A996A498BE1431CA7E4EA534A792D3167414`. Pārģenerējamo testu failu dzēšana atbrīvoja 151 124 048 baitus. Darba serveri palika izslēgti.
