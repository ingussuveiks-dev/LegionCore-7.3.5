# Hard Leystone Deposits 41204

## Atradņu izvietojums un ieskaite

26972 `QuestV2CliTask`, `WorldStateExpression` un `PlayerCondition` saista uzdevumu ar pasaules stāvokli 10878, *Uniting the Isles* 41694 un vismaz 75 rūdas ieguves prasmes punktiem (`Mining` 186). TDB 735.00 un 26972 `QuestObjective` norāda desmit *Hard Leystone Ore* 141222. Darba datos bija novecojis pretinieka mērķis un nebija rotācijas vai atradņu. Atjaunota mērķa rinda 282019, oriģinālā atradnes veidne 247352 ar slēdzeni 38 un kvesta atlīdzība par desmit savāktām rūdām. [Kvesta mērķis un alas ieeja](https://www.wowhead.com/quest%3D41204/hard-leystone-deposits) · [Rūdas avots](https://warcraft.wiki.gg/wiki/Hard_Leystone_Ore)

Atradnes izvietotas 26972 kartē pārbaudītajā *Stonecrown Cavern* apgabalā 8019. Atjaunotās desmit pozīcijas ir sasniedzamas no alas mutes pa izvilktās kartes navigācijas virsmu un pieder WMO 10010. Tuvojoties no Ironhorn Enclave, alas ieeja ir ap 55, 90. Atrasto precīzo sākotnējo veidni izmanto ar rekonstruētām pozīcijām, vienu rūdu katrā atradnē, 60 sekunžu atjaunošanās intervālu un pārējo vietējo ieguves kvestu 12 stundu rotācijas ilgumu. Kvesta fāzi 6332 rāda aktīva rotācija kopā ar sāktu uzdevumu.

## Pārbaudes bez izspēles

- Sākotnējā pārbaude apstiprināja trūkstošo rotāciju un atradnes, kā arī novecojušo nogalināšanas mērķi. Divi migrācijas izpildījumi izolētajās tabulās deva vienu rotāciju un desmit atradnes.
- Abām frakcijām tika pārbaudīts atteikums bez 41694 un pie ieguves prasmes 74. Ar izpildītiem priekšnosacījumiem augšējā alas daļa 8107 kvestu nesāka. Apakšējā alā burvestība 195122 atvēra visus desmit objektus, un parastās laupījuma paketes ieskaitīja rūdu. Atlīdzība iestājās ar desmito rūdu, pēc tās uzdevumu nevarēja atalgot atkārtoti un atradnes vairs nebija tēla fāzē. Pārbaude saglabāta `Test-QuestObjectLootNative.ps1 -LegionMiningWorldQuests`, darbināma ar izolētās datubāzes iestatījumiem un piemēroto migrāciju.
- Privātās datubāzes gala pārbaudē pamatdati sakrita ar sākotnējo stāvokli. Pēc atkārtotajiem mēģinājumiem izdzēsti tieši divi izolēto testa tēlu atlīdzības ieraksti. Darba datubāzes migrācijas SHA-1 `3E5EDF7FA84584867B45E3F2EA1E1804A49434F9` pārlasīts ar stāvokli `RELEASED`. Pārbaudīti visi desmit darba izvietojumi, kvesta un laupījuma saites, kā arī fāzes nosacījumi. Iepriekšējo divu skarto rindu kopijas saglabātas lokālajai atritei.
- Agrākā testa mēģinājumā privātā MariaDB noraidīja vienādi nosauktās pagaidu un avota tabulas. Testā ieviesta starptabula ar atšķirīgu nosaukumu un pārbaudes atkārtotas. Gala pārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju. Arhīvā `build-extractors/bin/Release/fixed/2026-12-07-hard-leystone/` ir 131 pārbaudīta diagnostikas kopija. Manifesta SHA-256 `43FA0C982D1ECBDADD061EA457395EEECB0D5D09BEAFBA18BB7DEFAD7A31A632`. Septiņu pārģenerējamu failu dzēšana atbrīvoja 162 505 226 baitus.

Darba serveri pārbaudes un izvietošanas laikā bija izslēgti. Klientā paliek pārbaudāma atradņu redzamība, to atjaunošanās un faktiska pārvietošanās pa alu.
