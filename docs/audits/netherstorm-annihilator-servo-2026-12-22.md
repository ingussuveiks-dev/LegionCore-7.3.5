# Wanted: Annihilator Servo! (10261)

Area 52 plakāts 183811 piedāvā vienu *Annihilator Servo* 28787 nogādāt Papa Wheeler 19645. TDB 735.00 world arhīvā viena kvesta servomehānisma avots ir *Arcane Annihilator* 18856 ar 100% varbūtību. Darba datos tam bija 55,9175% iespēja, servomehānisms reizēm krita arī trim citiem Sunfury pretiniekiem, un priekšmets palika somā pēc kvesta atmešanas.

`2026_12_22_11_netherstorm_annihilator_servo.sql` atjauno vienu garantētu kvesta laupījumu no *Arcane Annihilator* un izņemšanas piesaisti. Aizstātās Sunfury rindas attiecās tikai uz 28787. Pagaidu MySQL tabulās migrācija izpildīta divreiz un pārējās laupījuma rindas salīdzinātas ar sākotnējiem datiem.

## Serveris

Sākotnējo datu pārbaudē paņemtais servomehānisms palika somā pēc kvesta atmešanas. Labotajos datos pārbaudīta pieņemšana no īstā Area 52 plakāta un priekšmeta liegums spēlētājam bez kvesta. Atbilstošs spēlētājs pēc mājdzīvnieka pēdējā sitiena paņēma vienu priekšmetu no līķa. Atmešana to izņēma. Pēc atkārtotas pieņemšanas un sava pēdējā sitiena spēlētājs paņēma jaunu priekšmetu un nodeva kvestu Papa Wheeler.

Pirmajā zondē trūka plakāta otra piedāvājuma 10701 testa datu un objektu reģistra inicializācijas. Pēc zondes labojuma atkārtotās pārbaudes izgāja bez jauniem brīdinājumiem, kļūdām vai avārijām. Atkārtoti izturētas arī Markaru un Doomclaw pārbaudes. Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1.

`build-extractors/bin/Release/fixed/2026-12-22-netherstorm-annihilator-servo/` arhivētas 139 diagnostikas datnes ar pārbaudītām SHA-256 kontrolsummām. Dzēstas trīs atjaunojamas testa būves datnes ar 66 021 008 baitiem.

Svaigā 23 748 kvestu kataloga salīdzinājumā mainījās tikai 10261 un astoņi Manaforge kvesti, kas saņēma kristālu labojumu. Kvestu laupījuma priekšmetu izņemšanas atradumu skaits samazinājās no 2 875 līdz 2 866. [Manaforge kristālu audits](netherstorm-manaforge-access-crystals-2026-12-22.md)

## Klients

Atvērta plakāta un līķa logu, cīņas un nodošanas pārbaude spēles klientā.
