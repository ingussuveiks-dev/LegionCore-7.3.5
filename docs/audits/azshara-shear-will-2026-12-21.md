# Shear Will (14249)

Atmetot uzdevumu, somā palika Pristine Thunderhead Feathers `49068`. Migrācija reģistrē spalvas kvesta laupījuma laukos, lai parastā kvestu atmešanas un atlīdzības apstrāde izņemtu visu atlikumu. Mērķim joprojām vajag 80 spalvas, un abu Thunderhead hippogrifu `6375` un `6377` tabulas saglabā 80% iespēju ar 5–12 spalvām vienā laupījuma reizē.

## Servera pārbaudes

- `NativeAzsharaShearWill.cpp` pārbaudīja Will Robotronic `35648/99374`, hippogrifu `6375/99318` un Wind Rider `6377/99337`. Bez aktīva uzdevuma spalvas nebija pieejamas. Mednieka mājdzīvnieks un pats mednieks izdarīja pēdējos sitienus, un abas sugas deva spalvas caur parasto līķa laupījuma apstrādi.
- Sākotnējā zondē pēc daļējās savākšanas un atmešanas palika 18 spalvas. Izlabotajā zondē pēc migrācijas divkāršas izpildes izolētajā datubāzē palika nulle. Atmetot pabeigtu mēģinājumu, tika izņemta visa reāli iegūtā 82 spalvu kaudze. Jaunajā mēģinājumā pārbaudīts 80 spalvu mērķis, laupījuma nepieejamība pēc pabeigšanas un sākotnējā Will atlīdzības izvēle no kvestam piesaistītās pakas. Pēc atlīdzības spalvas somā nepalika.
- Abas zondes un to privātās datubāzes pabeidza darbu ar kodu `0`. Testa tēlu atlikumu nebija. Darba serveris ielādēja migrāciju `2026_12_21_93` ar statusu `RELEASED` un SHA-1 `560978810BB8DF42B9AD8342017168A085A68B26`. Tas sasniedza gatavību un izslēdzās ar kodu `0`. Pārbaudēs neradās jaunu avāriju, servera brīdinājumu vai `DBErrors.log` ierakstu. Darba binārā datne pirms un pēc migrācijas bija identiska.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda laupījuma un skaitītāja attēlojums, Will saruna un faktiskā atlīdzības izvēle.

## Diagnostika

`build-extractors/bin/Release/fixed/2026-12-21-azshara-shear/` glabā 54 pārbaudītus failus. Manifesta SHA-256 ir `D074056FC5A48351BCCFD4B621413CE9685FB36D3E0BB9F5CBD04A1C6B49AFD3`. Izdzēsti trīs zondes būves faili, kas aizņēma 65 985 097 baitus. Dzēsto failu kontrolsummas glabājas līdzās manifestam.
