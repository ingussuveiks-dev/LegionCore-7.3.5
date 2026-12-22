# Manaforge piekļuves kristāli

Visi astoņi Manaforge izslēgšanas kvesti uzdod paņemt kristālu no konkrētā pārrauga. Vietējā TDB 735.00 world arhīvā katram kristālam ir viena laupījuma rinda ar 100% iespēju atbilstoša kvesta spēlētājam. Darba datos pārraugu iespējas bija zemākas, un četri citi pretinieki varēja dot to pašu kristālu ar iespēju zem 0,1%. Kvestam trūka kristāla izņemšanas piesaistes.

| Krāsns | Aldor | Scryers | Pārraugs | Kristāls | Iepriekšējā iespēja |
|---|---:|---:|---:|---:|---:|
| B’naar | 10299 | 10329 | Theredis 20416 | 29366 | 83,8561% |
| Coruu | 10321 | 10330 | Seylanna 20397 | 29396 | 57,2553% |
| Duro | 10322 | 10338 | Athanel 20435 | 29397 | 92,4099% |
| Ara | 10323 | 10365 | Azarad 20685 | 29411 | 73,1757% |

Migrācija `2026_12_22_10_netherstorm_manaforge_access_crystals.sql` atjauno pārraugu laupījumu un vienas vienības izņemšanu, atmetot vai nododot kvestu. Zemas varbūtības rindas noņem tikai atbilstošajam kristālam pēc pārrauga rindas pārbaudes. Pagaidu MySQL tabulās migrācija izpildīta divreiz un salīdzinātas pārējās laupījuma rindas.

## Serveris

Katrai no astoņām versijām sākotnējo datu pārbaudē izdevās paņemt kristālu un reproducēt tā palikšanu somā pēc kvesta atmešanas. Tās pašas zondes labotajos datos pārbaudīja laupījuma liegumu bez kvesta, īsto līķi pēc spēlētāja un mājdzīvnieka pēdējā sitiena, atkārtotas laupīšanas liegumu, kristāla izņemšanu un jaunu pieņemšanu. Kristāla paņemšana pati neskaitījās krāsns izslēgšana.

Visi astoņi atzari tika izspēlēti ar pašu pārraugu laupījumu līdz konsolei, tehniķa kanāla pārtraukšanai ar mājdzīvnieka sitienu, vienai ieskaitei un nodošanai. Pārbaudīta arī Aldor aizstāvēšanas neveiksme katrā krāsnī un spēlētāja atkārtotais mēģinājums. B’naar reputācijas maiņas pārbaudē vienlaikus aktīvais Scryers kvests palika žurnālā pēc Aldor kvesta atmešanas un varēja saņemt jaunu kristālu.

Pirmajās divās zondēs trūka agrāko Manaforge sarunas nosacījumu privātajā kopijā. Tie atjaunoti ar jau publicētajām `2026_12_02_20` un `2026_12_02_22` migrācijām. Gala zondēs un darba servera palaišanā nebija jaunu kļūdu, brīdinājumu vai avāriju. Darba datubāzē jaunā migrācija ir `RELEASED` ar paredzēto SHA-1.

`build-extractors/bin/Release/fixed/2026-12-22-netherstorm-manaforge-crystals/` arhivētas 125 diagnostikas datnes ar pārbaudītām SHA-256 kontrolsummām. Noņemta pagaidu būve un izolētā testa datubāzes kopija ar kopā 1 601 705 906 baitiem. Dzēsto failu un kopijas uzskaites faili saglabāti tajā pašā arhīvā.

## Klients

Atvērtas kristāla laupījuma loga, konsoles sarunas, kanālu un dūmu attēlojuma pārbaudes.
