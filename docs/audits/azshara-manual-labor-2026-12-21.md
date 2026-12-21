# Manual Labor (14230)

Stolen Manual `195584/35138` Lagash nometnē atvēra tukšu laupījuma logu arī bez aktīva uzdevuma. Abjurer's Manual `49012` pēc atmešanas palika somā. Labojums piesaista esošo kvesta lādes pieejamības pārbaudi konkrētajam novietojumam un pārbauda tā sākotnējo laupījuma un kvesta saiti. Migrācija reģistrē vienu rokasgrāmatu kvesta laupījuma laukos, lai parastā atmešanas apstrāde to izņemtu.

## Servera pārbaudes

- `NativeAzsharaManualLabor.cpp` izmantoja sākotnējo novietojumu `35138`, slēdzeni `43`, atvēršanas burvestību `6478` un Teresu `35756/99378`. Ar sākotnējiem datiem lādi varēja atvērt bez kvesta, un pēc kvesta atmešanas somā palika viena rokasgrāmata. Pēc labojuma abi rezultāti bija nulle. Pirmajā sagatavē zonde lietoja nepareizo atvēršanas burvestību. Pēc slēdzenes ieraksta pārbaudes abas gala zondes izmantoja `6478`.
- Izlabotajā zondē pēc migrācijas divkāršas izpildes pārbaudīta pieņemšana, viena rokasgrāmata ar īsto laupījuma paketi, atmešana, atteikums, kamēr kvests ir atmests, atkārtota pieņemšana un jauns laupījums. Pēc pabeigšanas un pēc Teresas atlīdzības atjaunojušos lādi atvērt nevarēja. Zonde un privātā datubāze pabeidza darbu ar kodu `0`. Testa tēlu atlikumu nebija. Gala pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu.
- Zondes un darba binārā datne saistīta ar vienu `GameObject.obj`. Darba binārās datnes pārbaudē atrasta gan rokasgrāmatas novietojuma un kvesta pārbaude, gan iepriekšējais Mountainfoot Iron atzars. Darba `worldserver.exe` SHA-256 ir `48E0EE1012FA27BB5DFE674B14218D7CB0AFB51EF9DA370E1CCAB968F64A9048`. Serveris sasniedza gatavību un pabeidza darbu ar kodu `0` bez jaunas kļūdu diagnostikas. Datu nolasījums apstiprināja migrācijas statusu `RELEASED` ar SHA-1 `1C556EB5B7015C87AD754DF3B9DCEDE5151970D2`, sākotnējo novietojumu un tā laupījumu.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda lādes marķieris un laupījuma logs, kā arī faktiskā nodošana pie Teresas.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-manual/` glabā 103 pārbaudītus failus. Manifesta SHA-256 ir `694BD694D2729A19EC56DBC74EA45910DB7108C8787FF250A6F18F4F2D8F64A4`. Pēc darba servera pārbaudes izņemti deviņi pagaidu būves un aizstātās atrites faili ar kopā 491 089 352 baitiem. Dzēsto failu kontrolsummas glabājas līdzās manifestam. Saglabāti aktuālie saites faili un abas jaunākās atrites kopijas.
