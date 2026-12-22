# Indispensable Tools (10331)

Apprentice Andrethan 20463 Kirin’Var Village prasa vienu *Smithing Hammer* 29365 no Kirin’Var Apprentice 20409. Vietējā TDB 735.00 world arhīvā šī ir vienīgā laupījuma rinda un iespēja ir 80%. Darba datos mācekļiem tā bija 54,9613%, un āmuru ar zemāku iespēju varēja dot četri citi pretinieki. Paņemtais āmurs pēc kvesta atmešanas palika somā.

Migrācija `2026_12_22_15_kirinvar_smithing_hammer.sql` atjauno arhīva 80% vērtību mācekļiem, noņem attiecīgās papildu avotu rindas un piesaista vienas vienības izņemšanu, atmetot vai nododot kvestu. Pagaidu MySQL tabulās migrācija izpildīta divreiz un salīdzinātas pārējās laupījuma rindas. Darba datos paliek visi deviņi mācekļu izvietojumi.

## Serveris

Sākotnējo datu zonde atkārtoja āmura palikšanu somā pēc kvesta atmešanas. Labotajos datos pārbaudīts Andrethan piedāvājums, laupījuma liegums spēlētājam bez kvesta, nejaušā laupījuma paņemšana pēc mājdzīvnieka pēdējā sitiena, viena āmura izņemšana, atkārtota pieņemšana un jauns āmurs pēc spēlētāja pēdējā sitiena. Pēc nodošanas pārbaudīts *Master Smith Rhonsus* 10332 piedāvājums.

Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0 bez jaunas diagnostikas. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Darba kataloga salīdzinājumā mainījās tikai 10331 un 10257. Atvērtie laupījuma priekšmetu izņemšanas atradumi samazinājās no 2 864 līdz 2 862. [Botanica Keystone audits](botanica-keystone-2026-12-22.md)

Atkārtoti izturētas Markaru, Doomclaw, Annihilator Servo, Perenolde Tiara un B’naar Personnel Roster pārbaudes. Pirmajā Annihilator Servo atkārtojumā zondes palaišanas vide atlasīja divus maršrutus. Pēc viena maršruta atlases abas pārbaudes pabeigtas bez jaunas diagnostikas.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-22-botanica-kirinvar/` saglabātas 296 datnes ar pārbaudītām SHA-256 kontrolsummām. Izdzēstas sešas atjaunojamas abu testa būvju datnes ar 133 125 938 baitiem. Pēc tīrīšanas pārbaudītas 193 datņu kontrolsummas.

## Klients

Atvērtas Kirin’Var darbnīcas, mācekļu cīņas, līķa laupījuma loga un faktiskās nodošanas pārbaudes.
