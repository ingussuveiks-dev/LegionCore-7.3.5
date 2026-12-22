# Declawing Doomclaw (10235)

Mama Wheeler 19728 piedāvā kvestu pēc *One Demon’s Trash…* 10234. Mērķim 261551 vajag vienu *Doomclaw’s Hand* 28563. Darba Doomclaw 19738 izvietojumam 24264 Netherstormā bija fāzes maska 2, tādēļ parastās fāzes spēlētājs pēc kvesta pieņemšanas viņu neredzēja. TDB 735.00 ierakstam 70616 ir tās pašas kartes 530 koordinātas un piecu minūšu atdzimšana parastajā fāzē. Arhīva laupījuma tabula paredz vienu garantētu priekšmetu atbilstoša kvesta spēlētājam. Darba datos iespēja bija 77,0825%, un kvestam trūka priekšmeta izņemšanas piesaistes.

Migrācija `2026_12_22_09_netherstorm_doomclaw_phase_loot.sql` atjauno parasto fāzi tajā pašā izvietojumā, 100% iespēju esošajā kvesta laupījuma rindā un vienas rokas izņemšanu, atmetot vai nododot kvestu. Pārējās laupījuma rindas un Doomclaw kaujas dati saglabāti.

## Serveris

Pagaidu MySQL tabulās migrācija izpildīta divreiz. Sākotnējo datu native pārbaudē Doomclaw nebija redzams, un atdzimstot atkal lietoja sākotnējo fāzi. Atmešanas kļūdas atkārtošanai tikai testā īslaicīgi saskaņota fāze un garantēts viens laupījums. Sākotnējā variantā priekšmets palika somā. Pirmajā zondes mēģinājumā trūka daļas Mama Wheeler ķēdes ierakstu. Zondei pievienota visa sasaistītā ķēde un pārbaudīta sākotnējās fāzes atgriešanās pēc atdzimšanas.

Labotajos datos pārbaudīts priekškvests, Doomclaw redzamība, liegums spēlētājam bez kvesta, mājdzīvnieka pēdējais sitiens, viena priekšmeta paņemšana no līķa bez dublikāta, atmešana, atkārtota pieņemšana, spēlētāja pēdējais sitiens un nodošana Mama Wheeler. Atkārtoti izpildītas arī Markaru sākotnējo un laboto datu pārbaudes. Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0 bez jaunas diagnostikas. Darba DB ieraksts ir `RELEASED` un atbilst SQL SHA-1.

Svaigā 23 748 kvestu kataloga salīdzinājumā mainījās tikai 10235. Katalogs apstiprināja garantēto laupījumu un priekšmeta izņemšanas piesaisti. Aktīvo kvestu skaits ar neizskatītu kvesta laupījuma izņemšanu samazinājās no 2 876 līdz 2 875.

`build-extractors/bin/Release/fixed/2026-12-22-netherstorm-doomclaw/` saglabātas 125 diagnostikas datnes. Trīs atjaunojamu pagaidu būves datņu dzēšana atbrīvoja 65 751 392 baitus. Pēc dzēšanas pārbaudītas 193 datņu kontrolsummas.

## Klients

Atvērta Doomclaw parādīšanās, cīņas un līķa atvēršanas pārbaude spēles klientā.
