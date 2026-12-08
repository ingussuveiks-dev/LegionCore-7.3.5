# Četri Legion augu puduru kvesti

Atjaunotas četras 12 stundu rotācijas ar 7.3.5 `QuestV2CliTask` un `WorldStateExpression` vērtībām. Sākotnējie viena pudura mērķi, pasaules kvestu atbloķēšana un Herbalism prasme 75 saglabāti. Sākotnējo puduru izvietojuma rindu darba datos trūka. Atjaunotās vietas izmanto precīzos 22908 kartes mērķa punktus un no 26972 kartes izmērīto grīdu. Katrai vietai pārbaudīts ceļš no blakus esoša vietējā aktiera. [Foxflower Cluster aktieris](https://www.wowhead.com/npc%3D104376/foxflower-cluster) [Aethril Cluster mērķis](https://www.wowhead.com/quest%3D41545/aethril-cluster)

| Kvests | Apgabals | Pasaules stāvoklis | Aktieris, fāze |
| --- | --- | --- | --- |
| 41228 Foxflower Cluster | 7724 Whitewater Wash | 10892 | 104376, 6404 |
| 41544 Foxflower Cluster | 7725 Bloodhunt Highland | 11193 | 104376, 6400 |
| 41545 Aethril Cluster | 7535 Challiane’s Terrace | 11194 | 103842, 6402 |
| 41546 Dreamleaf Cluster | 7680 Lunarwing Shallows | 11195 | 103844, 6403 |

Pudura klikšķis sāk 1,5 sekunžu savākšanu 182302. SmartAI pēc faktiskā trāpījuma piesaista sākotnējo ieskaiti 205192, 205677 vai 205680. Klikšķī un trāpījumā vajadzīgs dzīvs spēlētājs pie īstā pudura ar attiecīgajā apgabalā aktīvu kvestu un rotāciju. Abi Foxflower kvesti izmanto vienu aktieri un ieskaites burvestību ar atsevišķiem apgabala nosacījumiem. Pārbaudē darba datiem izvēlēta 6404 pēc tam, kad 6399 atradās citos darba izvietojumos.

`Test-QuestObjectLootNative.ps1 -LegionHerbClusters -FixtureConfig <ceļš>` izmantoja klienta klikšķa servera apstrādi un īsto savākšanas burvestību. Abām frakcijām četri kvesti sasniedza vienu atlīdzību katrs. Pārbaudīta prasme 74 un 75, atbloķēšanas prasība, attāls klikšķis, pārtraukta savākšana, fāzes noņemšana, ceļš starp abiem Foxflower apgabaliem un atgriešanās. Sākotnējo datu mēģinājums atkārtoja četras trūkstošās rotācijas. Pārvietošanos starp apgabaliem veica testa rīks. Augu izskats, savākšanas animācija un kartes attēlojums klientā vēl jāpārbauda.

Darba MySQL reģistrēja `2026_12_08_14_legion_herb_cluster_rotations.sql` kā `RELEASED` ar SHA-1 `76FFE53E6D815C574A22EB1D7957F1EA7F1D84D6`. Abi spēles serveri palika izslēgti pēc lietotāja norādījuma. Darba `worldserver.exe` SHA-256 ir `80A874D203CB9023C08CFCEB5477141C46E53FAD4D2CFE0E045DA9A052F63428`. Pārbaužu žurnālos netika atrastas jaunas servera kļūdas vai avārijas. No privātās pārbaudes datubāzes noņemti astoņi sintētiskie atlīdzību ieraksti. Arhīvā `fixed/2026-12-08-legion-herb-clusters/` saglabāti 129 faili ar manifesta SHA-256 `4E61A041943237D144AC3FCA4EB755AE8ED82969E41474BF4E11579033E315E3`. Pagaidu būves failu dzēšana atbrīvoja 708 724 589 baitus.
