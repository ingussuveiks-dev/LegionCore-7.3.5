# Mysterious Azsharite un A Gigantic Snack (14370 un 14371)

Atmetot uzdevumu, somā palika Azsharite Sample `49207` vai Mutilated Mistwing Carcass `49208`. Migrācija reģistrē katram uzdevumam tā savākto priekšmetu, lai parastā kvestu atmešanas apstrāde to izņemtu. Abu mērķu apjoms paliek pieci paraugi un astoņi liemeņi. Azsharite Formation `152620/9819` saglabā kopīgo laupījuma tabulu ar vecā uzdevuma `3602` azšarītu un abiem parastajiem priekšmetiem.

## Servera pārbaudes

- `NativeAzsharaGreelyCollections.cpp` pārbaudīja sākotnējos klints veidojumus dažādās Azshara vietās un Greely `36077/98680`. Parasto atvēršanu varēja izmantot arī spēlētājs ar veco uzdevumu, un viņš saņēma savu `10714`. Bez aktīva `14370` paraugs `49207` nebija pieejams.
- Mistwing `36304/98290` un `36304/98698` tika nogalināti ar mednieka un mājdzīvnieka pēdējiem sitieniem. Bez uzdevuma liemenis nebija pieejams. Sākotnējā zondē pēc atmešanas somā saglabājās viens paraugs un viens liemenis. Pēc divkāršas migrācijas izpildes pagaidu tabulās abu priekšmetu atlikums bija nulle. Atmetot paraugu uzdevumu, aktīvā otrā uzdevuma liemenis palika somā.
- Atkārtoti pieņemot abus uzdevumus, spēlētājs savāca piecus jaunus paraugus un astoņus jaunus liemeņus. Pēc katra mērķa pabeigšanas attiecīgais priekšmets vairs nebija pieejams. Greely apstiprināja abas sākotnējās atlīdzības un patērēja savāktos priekšmetus. Sākotnējā un izlabotā zonde pabeidza darbu ar kodu `0`, privātās testa datubāzes korekti izslēdzās, un jaunas diagnostikas kļūdas vai avārijas netika konstatētas.
- Darba serveris ielādēja migrāciju `2026_12_21_98` ar statusu `RELEASED` un SHA-1 `0E966EAF75380533C78BFD9C63CCD535F6B502D8`. Darba serveris sasniedza gatavību un pabeidza darbu ar kodu `0` bez jaunas kļūdu diagnostikas. Datu atkārtotais nolasījums apstiprināja abus mērķus, laupījuma iespējas un kopīgās klints tabulas rindas.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda klints veidojumu marķieri, abi laupījuma logi un faktiskās nodošanas Greely. [Mysterious Azsharite](https://warcraft.wiki.gg/wiki/Mysterious_Azsharite) · [A Gigantic Snack](https://warcraft.wiki.gg/wiki/Quest:A_Gigantic_Snack)

## Diagnostika

Kopīgajā Greely pārbaužu arhīvā `build-extractors/bin/Release/fixed/2026-12-21-azshara-greely/` saglabāti 79 pārbaudīti faili. Manifesta SHA-256 ir `8C212B221D6261D6EC2FF0DEE52D165EC291B3028F6D7B6CFC061A051CDE00AF`. Dzēsti trīs zondes būves faili, kas aizņēma 66 021 738 baitus.
