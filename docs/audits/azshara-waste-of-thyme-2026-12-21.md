# Waste of Thyme (14263)

Living Ire Thyme augi `195587` atvēra tukšu laupījuma logu arī bez kvesta. Atmetot uzdevumu, savāktie saišķi `49082` palika somā. Azshara kartē novietotie augi tagad izmanto kvesta lādes pārbaudi. Migrācija reģistrē astoņus saišķus kvesta laupījuma laukos, lai parastā atmešanas un atlīdzības apstrāde tos izņemtu. Pa vienam saišķim joprojām dod katrs no 25 sākotnējiem augiem.

To pašu priekšmetu prasa vecais ieraksts `14231`. Gan darba dati, gan TDB 735.00 tam rāda nosaukumu *Useless quest record* un nodošanu Quarla `35754`. Quarla piedāvā `14263`. Darba tēlu datubāzē nebija aktīva vai atalgota `14231` ieraksta. Ja šāds uzdevums ir ielādēts vecākā žurnālā, tas joprojām ļauj vākt un nodot desmit saišķus. Atmetot `14263`, kamēr otrs uzdevums tos vēl izmanto, saišķi paliek somā.

## Servera pārbaudes

- `NativeAzsharaWasteOfThyme.cpp` pārbaudīja sākotnējos augus, slēdzeni `43`, atvēršanas burvestību `6478` un Quarla `35754/99376`. Sākotnējā zondē spēlētājs bez kvesta atvēra augu, un pēc kvesta atmešanas somā palika divi saišķi. Pēc divkāršas migrācijas izpildes izolētajā datubāzē bez kvesta augu atvērt nevarēja un pēc atmešanas somā palika nulle.
- Pārbaudīta atkārtota pieņemšana, astoņu saišķu savākšana ar īstām laupījuma paketēm, atteikums pēc uzdevuma pabeigšanas un Quarla atlīdzība. Otram testa tēlam tika sagatavots jau pieņemts vecais uzdevums. Atmetot `14263`, saglabājās savāktais saišķis. Pēc tam vecā uzdevuma žurnāls ļāva savākt kopā desmit saišķus un tos nodot Quarla. Abas zondes un to datubāzes pabeidza darbu ar kodu `0`. Testa tēlu atlikumu nebija. Pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu.
- Zondes un darba binārā datne saistīta ar vieniem `GameObject.obj` un `Player.obj`. Darba binārajā datnē pārbaudīta augu pieejamība, vecā žurnāla atzars un priekšmeta izņemšanas nosacījums. Darba `worldserver.exe` SHA-256 ir `81EE3F23BDC8F376799B952E55F3592570B905A4F9A3EA6B46C625C2092F265C`. Serveris sasniedza gatavību un pabeidza darbu ar kodu `0` bez jaunas kļūdu diagnostikas. Datu nolasījums apstiprināja migrācijas statusu `RELEASED` ar SHA-1 `4CDC0B30623018156422DA07FA8DA31ADE4B53E0`, augu skaitu un sākotnējo vecā kvesta nodošanas saiti.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda augu marķieri un laupījuma logs, astoņu saišķu skaitītājs un faktiskā nodošana pie Quarla.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-thyme/` glabā 66 pārbaudītus failus. Manifesta SHA-256 ir `0C7A6E9D488A9328AA34FA91950FEB01598E553845EBB9E7586A8E97006D217B`. Pēc darba servera pārbaudes izņemti deviņi pagaidu būves un aizstātās atrites faili ar kopā 491 202 469 baitiem. Dzēsto failu kontrolsummas glabājas līdzās manifestam. Saglabāti aktuālie saites faili un abas jaunākās atrites kopijas.
