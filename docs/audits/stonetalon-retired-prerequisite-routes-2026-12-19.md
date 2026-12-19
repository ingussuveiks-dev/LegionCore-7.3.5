# Stonetalon vēsturisko uzdevumu zari

Darba datubāzē šiem 12 Stonetalon uzdevumiem (`QuestSortID=406`) atlīdzība par tabulā norādīto atslēgto priekšnoteikumu ir obligāta. Tiem nav izsekota NPC, objekta, priekšmeta, burvestības, SmartAI, vecā DB skripta vai piedzīvojumu ceļveža piedāvājuma. Atlikušās nodošanas saites pašas par sevi uzdevumu nepiedāvā.

| Uzdevums | Obligātais priekšnoteikums |
| --- | --- |
| 1059 Reclaiming the Charred Vale | 1057 |
| 1063 The Elder Crone | 1062 |
| 1068 Shredding Machines | 1062 |
| 1088 Ordanus | 1087 |
| 1092 Gerenzo's Orders | 1090 |
| 1094 Further Instructions | 1093 |
| 6283 Bloodfury Bloodline | 6282 |
| 6381 New Life | 6301 |
| 6401 Kaya's Alive | 6523 |
| 6481 Earthen Arise | 6421 |
| 6629 Kill Grundig Darkcloud | 6548 |
| 26790 Magmadar Must Die! | 26789 |

Vietējie TDB 735.00 un 1210.26091 pasaules arhīvi apstiprina pirmo vienpadsmit uzdevumu priekšnoteikumus un nesatur šo uzdevumu sākšanas saites. Uzdevumam 26790 darba datos ir atslēgts ievads *You no take axe!*; abos arhīvos trūkst novietota piedāvājuma un publicētas ķēdes sasaistes. `1089` un `1095` paliek atsevišķi pārskatāmi turpinājumi bez izsekota tieša piedāvājuma. Audita klasifikācija atbilst tikai pārbaudītajam uzdevuma, zonas un priekšnoteikuma savienojumam. Šis commits maina tikai audita klasifikāciju un pierakstus.

Pēc svaiga darba datu eksporta 1.–100. līmeņa auditā ir 22 107 iespējoti uzdevumi, 37 vēsturisko priekšnoteikumu gadījumi un 422 vēl neklasificēti uzdevumi kategorijā `previous_quest_disabled`. Visi 981 datubāzes skriptu nosaukumi atrodami darba `worldserver.exe`. Izgāja 37 datu klasifikācijas un četras DB2 audita pārbaudes. Pārbaudēs un eksportā nebija jaunu servera diagnostikas vai `DBErrors.log` ierakstu un avāriju. Lokālās tabulu izdrukas un rezumējums saglabāti `.codex/level-audit-2026-12-18-continuation/`. Šo vēsturisko zaru secinājumi balstās datu pārbaudē.
