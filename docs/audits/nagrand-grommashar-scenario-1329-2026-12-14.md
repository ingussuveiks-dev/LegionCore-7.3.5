# And Justice for Thrall 35169 un 35171

Legion klienta būvē 26972 Grommashar scenārija karte ir 1329. LFG 855 izmanto Alliance scenāriju 508, bet 856 izmanto Horde scenāriju 509. Abas ieejas ir grūtībā 12. Darba datos 1329 kartei ir abas `scenario_data` rindas bez frakcijas, grūtības un LFG atlases, un trūkst `instance_template`, `lfg_entrances`, `scenario_poi`, radījumu un objektu ierakstu. Pārbaudītajos WoD izvietojumu failos šīs kartes aktieri netika atrasti.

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

Kartes pārbaudē `WorldSafeLoc` 4799 ir scenārija ieeja `(2288.731, 5077.1392, 207.2354)`, 4820 ir atdzimšanas vieta, un 4867 ir atsevišķs punkts pasaules kartes 1116 vārtu iekšpusē. Sešiem maršruta apgabala trigeriem 10164, 10166, 10167, 10151, 10163 un 10198 ģeometrijas augstumi uz 1329 tika pārbaudīti ar 26972 VMAP. Noslēguma Yrel 81412 un Durotan 81415 darba izvietojumi ir pasaules kartē 1116, fāzē 3271. Jāpārbauda, ar kādu likumīgu kvesta stāvokli šī fāze tiek piešķirta pēc atgriešanās.

Alliance WoD video pārskatīti kadri ap 1.05–1.40, 2.51, 4.17, 5.43, 7.09, 8.34, 12.52 un 14.06. Tie rāda pirmā posma parādīšanos pirms Yrel sarunas, sabiedroto aplenkuma mašīnas aiz vārtiem, D’kaan aiz līkuma, Grokglok un Durn cīņas, otro vārtu atvēršanu, Garrosh cīņu, Thrall filmu un atgriešanos Nagrandā. Durn lietotais Colossal Crash sakrīt ar 26972 burvestībām 167110 un 167111. Precīzas aktieru koordinātas un ieejas pakete video kadros nav nolasāmas. Horde secība pārbaudīta maršruta aprakstā. [Alliance WoD izspēle](https://www.youtube.com/watch?v=25uQtTdgiD8) [Alliance maršruts](https://www.wow-pro.com/alliance-nagrand-source-code/) [Horde maršruts](https://www.wow-pro.com/h-99-100-nagrand-draenor/)

Abiem kvestiem trūkst pārbaudāma ieejas ierosinātāja un posmu aktieru izvietojumu. Darba SmartAI jau dod mērķu ieskaites pie pieņemšanas. Tās aizstājamas reizē ar spēlējamu septiņu posmu secību. Atlīdzība pēc iziešanas vēl jāapstiprina abām frakcijām.

Pirmajai kartes zondei trūka kartes 1329 testa atļauju sarakstā. Pēc atļaujas pievienošanas ģeometrijas zonde beidzās bez jauniem brīdinājumiem un avāriju failiem. Privātās MariaDB četri pārtrauktie savienojumi piederēja pirmajai zondei. Tā beidza darbu ar kodu 0 pēc testa ierakstu tīrīšanas. Arhīvs `build-extractors/bin/Release/fixed/2026-12-14-draenor-open86-grommashar-survey/` satur 33 pārbaudītus failus. `manifest.json` SHA-256 ir `2E5F7EAE2863CB0A66D140E7549ACACB4E17921A32A2D97C9ECC6B165B25FB91`.
