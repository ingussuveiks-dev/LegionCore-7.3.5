# Mortar the Point (14258)

Secret Lab novietotie Goblin Mortar Shell objekti `195623` varēja atvērt tukšu laupījuma logu bez uzdevuma. Savāktie šāviņi `49062` pēc atmešanas palika somā. Labojums piesaista esošo kvesta lādes pārbaudi Secret Lab esošajiem `195623` avotiem ar to sākotnējo laupījuma tabulu. Migrācija reģistrē piecus šāviņus kvesta laupījuma laukos, lai parastā atmešanas apstrāde tos izņemtu.

*More Mortars, More!* `14259` darba datos ir atzīmēts kā nepieejams, tam nav sākšanas piedāvājuma un palikusi tikai nodošanas saite. TDB 735.00 tam ir tiešs novecojuša kvesta atslēgšanas ieraksts. Migrācija atjauno šo ierakstu un saglabā vēsturisko nodošanas saiti. Darba tēlu datubāzē 14259 nebija aktīva vai atalgota ieraksta.

## Servera pārbaudes

- `NativeAzsharaMortarThePoint.cpp` izmantoja Bombardier Captain Smooks `35817/98697`, sākotnējos Secret Lab šāviņu avotus, slēdzeni `43` un atvēršanas burvestību `6478`. Sākotnējā zondē avots atvērās bez kvesta, un pēc atmešanas palika divi šāviņi. Pēc migrācijas divkāršas izpildes izolētajās tabulās avotu bez kvesta atvērt nevarēja un pēc atmešanas palika nulle.
- Atkārtoti pieņemot kvestu, bija jāsavāc pieci jauni šāviņi. Smooks tos pieņēma un izsniedza piecus sākotnējos Artillery Signal `49042`. Pēc mērķa pabeigšanas un pēc atlīdzības avoti vairs neatvērās. Servera ielādētais 14259 atslēgšanas ieraksts atteica novecojušā kvesta pieņemšanu arī pēc atlīdzības par 14258.
- Pirmajā sagatavē datubāze noraidīja pagaidu atslēgšanas tabulas izveidi ar vienādu avota un mērķa nosaukumu. Tā vietā zonde izveido tabulu no atlasītajiem ierakstiem un uzliek tādu pašu atslēgu kā darba tabulai. Abas gala zondes un to privātās datubāzes pabeidza darbu ar kodu `0`. Testa tēlu atlikumu nebija. Gala pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu.
- Zondes un darba binārā datne saistīta ar vienu `GameObject.obj`. Darba binārajā datnē pārbaudīts Secret Lab šāviņu atzars un saglabātie dzelzs un timiāna atzari. Darba `worldserver.exe` SHA-256 ir `EBFEEAD142C50376272425CECC8BD6E933576C3757A508BDCFC0B279CA07D90C`. Serveris sasniedza gatavību un pabeidza darbu ar kodu `0` bez jaunas kļūdu diagnostikas. Datu nolasījums apstiprināja migrācijas statusu `RELEASED` ar SHA-1 `37808B613DCD2967581E03E3872C55EB964D3F16`, 17 novietojumus, piecu signālu atlīdzību un 14259 atslēgšanas ierakstu.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda šāviņu avotu marķieri, laupījuma logs un faktiskā nodošana pie Smooks. Artillery Signal saņemšana ir pārbaudīta serverī. Signāla turpmākā izlietošana paliek atsevišķa spēles pārbaude.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-mortar/` glabā 85 pārbaudītus failus. Manifesta SHA-256 ir `3965FBD9BC70692CB0D9065FD95163B4A0351640675B446FAB7B11E4F806303D`. Izdzēsti deviņi pagaidu būves un aizstātās atrites faili ar kopā 491 406 224 baitiem. Dzēsto failu kontrolsummas glabājas līdzās manifestam. Saglabāti aktuālie saites faili un abas jaunākās atrites kopijas.
