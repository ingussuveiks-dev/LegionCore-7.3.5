# Not On My Watch 42275

## Rotācija un enkuri

Arhīva rinda `(42275,86400,11703,1,22594)` sakrīt ar 7.3.5.26972 izteiksmi 19430. Apgabalu grupas 4709 daļā Soul Engine: Apocalypse 8195 darba datos ir četri Dimensional Anchor 250375 un Eredar avoti, kas dod ieskaiti 107375. Atjaunota 24 stundu rotācija. Saglabāts darba mērķu apjoms ar četriem enkuriem un divpadsmit Eredar, kā arī enkuru izkārtojums un sākotnējā burvestība 192511. [Kvesta apraksts](https://warcraft.wiki.gg/wiki/Not_On_My_Watch)

Ar atjaunotu rotāciju un veco kodolu izolētā pārbaudē attāla enkura aktivizēšana ieskaitīja mērķi. Enkuriem tagad izmanto to pašu darbības pārbaudi, kas jau ir citiem kvesta objektiem. Vajadzīgs aktīvs mērķis, gatavs objekts, derīga fāze, mijiedarbības attālums un redzamības līnija. Ieskaite joprojām notiek pa spēles parasto objekta ceļu.

## Servera pārbaudes

Pārbaudīta neaktīva spēlētāja un attālas darbības noraidīšana, visu četru izvietoto enkuru lietošana un tūlītēja atkārtota klikšķa noraidīšana. Alliance un Horde katra saņēma vienu atlīdzību pēc četriem enkuriem un divpadsmit kaujas ieskaitēm. Pārbaudīti abi radījumu veidi un Ordas mājdzīvnieka nāvējošie sitieni. Pēc rotācijas beigām spēlētājiem vairs nebija piedāvājuma un stāvoklis 11703 atgriezās nullē. Atkārtoti sekmīgas Gate of Valor, Witchwood, Helheim un pārējās Legion bonusa servera regresijas. Klientā vēl jāpārbauda nokļūšana līdz enkuriem, vizuālie efekti un pilna izspēle. [Servera pārbaude](../../tools/tests/NativeRecoveredWorldQuestRotations.cpp)

## Izvietošana

Darba MySQL reģistrēja migrāciju kā `RELEASED` ar SHA-1 `B547646B223BDCCDE71FCDE56FF916301828836E`. Kanoniskā `worldserver.exe` SHA-256 ir `BF6B74E37A5FBF737CBDE62366E282081401D83FE76229E9DF3FB6C98147F54C`. Izlaidums un izolētā servera zonde sasaistīti ar vienu pārkompilēto `game.lib`, un izlaiduma saišu kartē pārbaudīts `GameObject.obj`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem.
