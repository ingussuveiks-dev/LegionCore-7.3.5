# Draenor pieņemšana, laupījums un atlīdzības

Izolētā 7.3.5 servera pārbaude izmanto darba kvestu definīcijas, pieņemšanas nosacījumus, aktieru izvietojumus, fāzes un laupījuma tabulas. Zonde izmanto īstās pieņemšanas un atlīdzības paketes, esošo SmartAI un servera kaujas ieskaites. Iepriekšējo stāsta soļu atlīdzības zonde sagatavo pirms pieņemšanas. Pārbaudītie aktieri, frakcijas, mērķi un atvērtie gadījumi uzskaitīti [desmit grupu auditā](draenor-quest-batches-eighth-2026-12-11.md).

Abiem *Scheduled Pickup* variantiem 34240 un 34242 izdevās saņemt atlīdzību pie Soulbinder Tuulani. *Restalaan, Captain of the Guard* 34508 pārbaudīts ar attiecīgās frakcijas priekšnoteikumu. Horde *Forming the Scroll* 34635 izmanto trīs mijiedarbības ar 79330. *Vicious Viziers* 34910 un *Punching Through* 34855 ieskaita katru no trim sākotnējiem vizīriem un piešķir atlīdzību pie savas frakcijas nodevēja. Abām frakcijām pārbaudīta arī fāzēto *Banished From the Sky* 35000 un *Servants of a Dead God* 35004 mērķu ieskaite un atlīdzība.

| Kvests | Frakcija | No sākotnējiem radījumiem iegūtais priekšmets |
| --- | --- | --- |
| 34094 | Alliance | 20 × 107843 |
| 34264 | Horde | 5 × 109055 |
| 34751 | Horde | 6 × 111637 |
| 34954 | Alliance | 1 × 111938 |
| 35202 | Horde | 9 × 112786 |
| 35375 | Horde | 1 × 113105 |
| 35378 | Horde | 1 × 113104 |

`NativeDraenorLevelingCombat.cpp` režīmā `LEGION_DRAENOR_DELIVERY_ROUTES` savākšanas kvesti iet caur sākotnējām laupījuma rindām un `CMSG_LOOT_UNIT`, ieskaitot reālu priekšmetu ielikšanu somā. Pēc vajadzīgā daudzuma savākšanas zonde pārbauda atlīdzības prasījumu pie īstā nodevēja, patērēto daudzumu un atkārtota pieprasījuma noraidīšanu. Zonde sākotnēji uzskatīja 34094 liekos eksemplārus par kļūdu un 35202 pēc viena apļa reizēm nesavāca deviņus priekšmetus. Pārbaude salīdzina daudzumu pirms un pēc nodošanas, atļauj atkārtotas kaujas ar sākotnējiem radījumiem un pirms testa beigām izņem pārpalikumu no sintētiskā tēla somas.

Atsevišķi pārbaudīta [deviņu Gazmolf trofeju atkārtota nodošana](nagrand-gazmolf-repeatable-trophies-2026-12-11.md). Jauna klienta izspēle šajā pārbaudē netika veikta. Fāžu attēlojums, dialogi, ceļš starp aktieriem un alternatīvas, kuras zonde neizpildīja, paliek atsevišķas pārbaudes.

## Serveru un diagnostikas pārbaude

Pieņemšanas, kaujas un laupījuma zonde divreiz pabeidza 48 ceļus, ieskaitot divus iepriekš auditētus 34810 ceļus. Atsevišķi sekmīgi pabeigti 18 trofeju un 18 iepriekšējās izpētes pārbaudes ceļi. Pēc atkārtojumiem nebija jaunu vai mainītu avāriju failu, servera brīdinājumu vai papildinājumu `DBErrors.log`. Saglabāti sākotnējo mēģinājumu žurnāli. Zonde pārtrauca izpildi ar priekšmetiem sintētiskā tēla somā, kad prasīja tukšu somu pēc nodošanas vai mēģināja atkārtoti atrast mirušu radījumu kā dzīvu. Abos atkārtojumos radījumi atdzima pa sākotnējo servera ceļu un somu iztīrīja bez šiem paziņojumiem.

Pēc Gazmolf datu migrācijas abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0. Darba `DBErrors.log` palika 14 337 baiti, un kanoniskā avāriju mape bija tukša. Izolētā MariaDB korekti izslēdzās ar kodu 0 pēc sintētisko atlīdzību un priekšmetu izņemšanas.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-11-draenor-quest-batches-eighth/` saglabātas 234 diagnostikas kopijas ar pārbaudītām kontrolsummām. Manifesta SHA-256 ir `9E3B80CABBE3DDEC91E7840F87FF7D3FFC9B49837A494694EDEDE5C7BD941501`. Izdzēsti šīs pārbaudes `probe.exe`, `probe.map`, `probe.obj` un `probe.pdb`, atbrīvojot 193 231 126 baitus. Dzēšanas manifesta SHA-256 ir `6D89AD3EBF84A02C6A08645FB95443E2C4C48A86FB0BBB9FB0A27FED9811A111`. Pēc tīrīšanas pārbaudītas kanonisko būvējumu, konfigurācijas un diagnostikas failu kontrolsummas.
