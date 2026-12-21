# A Quota to Meet (14197)

Abi Mountainfoot Strip Mine avoti atvēra tukšu laupījuma logu arī spēlētājam bez uzdevuma. Atmetot uzdevumu, savāktā dzelzs `48128` palika somā. Labojums piesaista esošo kvesta lāžu pieejamības pārbaudi tieši Iron Stockpile `195447/27445` un Iron Ingot `195448/27446` novietojumiem Mountainfoot raktuvēs. Migrācija reģistrē dzelzi kā kvesta laupījumu, lai atmešana un atlīdzība izņemtu visu atlikumu, ieskaitot iespējamo pēdējās kaudzes pārpalikumu. Mērķim joprojām vajag 20 vienību. Darba datos ir 28 kaudzes ar 1–5 vienībām un 40 stieņi ar vienu vienību, visiem ar 30 sekunžu atjaunošanās ierakstu.

## Servera pārbaudes

- `NativeAzsharaMineIron.cpp` izmantoja Foreman Fisk `35085/250491`, kaudzi `195447/34653`, stieni `195448/34649` un sākotnējo atvēršanas burvestību atbilstoši 7.3.5 slēdzenei `43`. Ar sākotnējo būvi abi avoti atvērās spēlētājam bez kvesta un pēc daļējās savākšanas un atmešanas somā palika trīs vienības. Labotajā būvē abi rezultāti bija nulle. Pārbaudīta arī atkārtota piemērošana izolētajā datubāzē.
- Ar pilnu somu avots joprojām ļāva apskatīt laupījumu, un pēc vietas atbrīvošanas tas pats laupījuma slots deva vienu vienību. Pārbaudīta abu avotu atteice pēc atmešanas, atkārtota pieņemšana, 20 vienību mērķis, Fisk atlīdzība un abu avotu atteice pabeigtam uzdevumam. Otrs tiesīgs spēlētājs pēc pirmā savākšanas vairs neredzēja izsmelto avotu un pēc tā servera atjaunošanas ieguva pats savu vienību.
- Pirmajā labojuma zondē tiešs testa burvestības izsaukums uz jau pazudušu stieni radīja servera brīdinājumu par objektu atjaunošanās laikā. Gala zonde pēc izsmelšanas pārbaudīja pašu servera redzamības rezultātu pirms nākamās lietošanas. Gala zonde un izolētā datubāze pabeidza darbu ar kodu `0`. Pēc uzkopšanas testa tēlu atlikumu nebija. Gala pārbaudē neradās jaunu avāriju, brīdinājumu, assertion vai `DBErrors.log` ierakstu.
- Pārbaudes un darba būvē izmantots viens `GameObject.obj`. Ar darba binārās datnes disasemblēšanu pārbaudītas abas objektu un laupījuma ID pārbaudes un uzdevuma `14197` vērtība. Darba servera SHA-256 ir `2DE1D9068B6304F90B79AFEF75D0D70042E5713A765079547872FB4CBEF558EF`. Serveris sasniedza gatavību un izslēdzās ar kodu `0` bez jaunas kļūdu diagnostikas. Datu nolasījums apstiprināja migrācijas statusu `RELEASED` ar SHA-1 `CEBE76DCA913E912652539EE1D8063FB62BFB3E5`, mērķi, abus laupījuma ierakstus un novietojumu skaitu.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda abu avotu marķieri, laupījuma logs, kopīgā pazušana diviem klientiem un faktiskā nodošana pie Fisk.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-iron/` glabā 104 pārbaudītus failus. Manifesta SHA-256 ir `4697FD107201FA1743B325292B9C35285B76BF1EFCF840E4CC80AA6B669097C0`. Izdzēsti deviņi pagaidu būves un aizstātās atrites faili ar kopā 491 079 316 baitiem. Dzēsto failu kontrolsummas glabājas līdzās manifestam. Saglabāti aktuālie saites faili un abas jaunākās atrites kopijas.
