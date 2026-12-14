# And Justice for Thrall 35169 un 35171

Legion klienta būvē 26972 Grommashar scenārija karte ir 1329. LFG 855 izmanto Alliance scenāriju 508, bet 856 izmanto Horde scenāriju 509. Abas ieejas ir grūtībā 12. Pirms migrācijas 1329 kartei bija abas `scenario_data` rindas bez frakcijas, grūtības un LFG atlases. Trūka `instance_template`, `lfg_entrances`, `scenario_poi`, radījumu un objektu ierakstu. Pārbaudītajos WoD izvietojumu failos šīs kartes aktieri netika atrasti.

| Posms | Alliance kritērija avots | Horde kritērija avots |
|---|---|---|
| 1 | Notikums 41156, Yrel 81404 un kvesta ieskaites burvestība 165550 | Notikums 41162, Durotan 81414 un kvesta ieskaites burvestība 165552 |
| 2 | Notikums 41895 | Notikums 41896 |
| 3 | Grokglok 82131 | Grokglok 82131 |
| 4 | Notikums 41827 | Notikums 41828 |
| 5 | Durn 82132 | Durn 82132 |
| 6 | Notikums 41829 | Notikums 41897 |
| 7 | Garrosh 82133 | Garrosh 82133 |

26972 burvestību datos nav `SEND_EVENT` efektu, kas izpilda šos astoņus skripta notikumus. `164204` ir Garrosh ieskaite un palaiž 177. filmu. `177101` atsaucas uz `164204`. `164208` izmanto pārcelšanas efektu. Klienta filmas pabeigšanas pakete noņem servera gaidīšanas stāvokli un ļauj turpināt atlikto pārcelšanu. Sākotnējā atgriešanās ierosinātāja saite ar šīm burvestībām vēl jāpierāda.

Kartes pārbaudē `WorldSafeLoc` 4799 ir scenārija ieeja `(2288.731, 5077.1392, 207.2354)`, 4820 ir atdzimšanas vieta, un 4867 ir atsevišķs punkts pasaules kartes 1116 vārtu iekšpusē. Sešiem maršruta apgabala trigeriem 10164, 10166, 10167, 10151, 10163 un 10198 ģeometrijas augstumi uz 1329 tika pārbaudīti ar 26972 VMAP. Noslēguma Yrel 81412 un Durotan 81415 darba izvietojumi ir pasaules kartē 1116, fāzē 3271. Abās gatavajās zondēs atgriešanās pēc filmas atvēra sākotnējā aktiera atlīdzību šajā fāzē.

Alliance WoD video pārskatīti kadri ap 1.05–1.40, 2.51, 4.17, 5.43, 7.09, 8.34, 12.52 un 14.06. Tie rāda pirmā posma parādīšanos pirms Yrel sarunas, sabiedroto aplenkuma mašīnas aiz vārtiem, D’kaan aiz līkuma, Grokglok un Durn cīņas, otro vārtu atvēršanu, Garrosh cīņu, Thrall filmu un atgriešanos Nagrandā. Durn lietotais Colossal Crash sakrīt ar 26972 burvestībām 167110 un 167111. Precīzas aktieru koordinātas un ieejas pakete video kadros nav nolasāmas. Horde secība pārbaudīta maršruta aprakstā. [Alliance WoD izspēle](https://www.youtube.com/watch?v=25uQtTdgiD8) [Alliance maršruts](https://www.wow-pro.com/alliance-nagrand-source-code/) [Horde maršruts](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

Vecais SmartAI piešķīra ieskaiti pie pieņemšanas. Migrācija noņem šīs darbības, lai abās frakcijās ieskaite sekotu īstajai sarunai un scenārija finālam.

Pirmajai kartes zondei trūka kartes 1329 testa atļauju sarakstā. Pēc atļaujas pievienošanas ģeometrijas zonde beidzās bez jauniem brīdinājumiem un avāriju failiem. Privātās MariaDB četri pārtrauktie savienojumi piederēja pirmajai zondei. Tā beidza darbu ar kodu 0 pēc testa ierakstu tīrīšanas. Arhīvs `build-extractors/bin/Release/fixed/2026-12-14-draenor-open86-grommashar-survey/` satur 33 pārbaudītus failus. `manifest.json` SHA-256 ir `2E5F7EAE2863CB0A66D140E7549ACACB4E17921A32A2D97C9ECC6B165B25FB91`.

## Atjaunotais scenārijs un pārbaude

Labojums sasaista abus kvestus ar 1329 instanci. Tas izmanto 26972 ieejas punktu, četrus 73. tipa notikumus katrā scenārijā un trīs vārtu izvietojumus no 1116 kartes WoD datiem. Ieejas tuvuma pārbaude, vairāki dalībnieku izvietojumi, kaujas gaita un atgriešanās ierosinātājs ir rekonstruēti no sakrītošas ģeometrijas, klienta datiem un WoD izspēles kadriem. Precīzs 1329 izvietojumu un kustības pakešu ieraksts paliek neatgūts. [Horde WoD izspēle](https://www.youtube.com/watch?v=7Zz0aFsGvMo) · [Alliance WoD izspēle](https://www.youtube.com/watch?v=25uQtTdgiD8)

Pirmās zondes sasniedza atlīdzību un izvadīja fatālu diagnostiku par testa tēla priekšmetu 118156, kuru iznīcināja, vēl esot pasaulē. Pēc korektas testa atlīdzības noņemšanas abas solo zondes beidzās tīri. Pirmajā grupas zondē ieskaiti saņēma tikai sarunas sācējs, jo 165550 un 165552 izmanto personīgo 90. efektu. Pēc atsevišķa izsaukuma tuvumā esošajiem vienas grupas dalībniekiem abas divu spēlētāju zondes pabeidza septiņus posmus. Katrs saņēma savu 177. filmas paziņojumu, 1116 kartes pāreju tikai pēc savas filmas apstiprināšanas un vienu sākotnējā aktiera atlīdzību.

Zondes apstiprināja spēlētāja un aizbildņa izšķirošos sitienus, aizsardzību pret Garrosh nogalināšanu vienā trāpījumā, priekšlaicīgas fināla un atgriešanās burvestības noraidīšanu, trīs vārtu stāvokļus un atkārtota atlīdzības pieprasījuma noraidīšanu. Kustībai starp posmiem izmantoti servera kontrolpunkti. Pilns gājiens, attēlojums, balsis un pretinieku kustība klientā paliek pārbaudāma.

Kanoniskā būve `790AE28D1ABF8201CFF0BC8E0F79D4B6AA76AC9EE5A0C276FC3859E57F0ACFEE` ielādēja migrāciju 28 ar darba bāzes SHA-1 `E5D18F6B165D5CCE1C5016F730770314304E3300`. Pārbaudīti abi scenāriju maršruti, trīs vārti un abu noslēguma burvestību sasaistes. Abi spēles serveri sasniedza gatavību un izslēdzās ar kodu 0. Gala diagnostikā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Privātā MariaDB beidza darbu ar kodu 0 un testa atlīdzību un priekšmetu atlikums bija nulle.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-14-draenor-grommashar-and-darkshire/` saglabāti 142 pārbaudīti diagnostikas faili. Pēc izvietošanas dzēsti desmit aizstāti pagaidu būves faili, kopā 844 125 221 baiti. Paturētas divas iepriekšējās darba būves atjaunošanai un aktuālā saistīšanas bibliotēka. `manifest.json` SHA-256 ir `912E1A549D48098B31BD8F250DCD05DD178F39E813C873806818C264572C031E`. `cleanup.json` SHA-256 ir `E99786DE0647637EAE6B23B2FC538F06C6EC681CBC46ED6B31EFA8894E8AE8B1`.
