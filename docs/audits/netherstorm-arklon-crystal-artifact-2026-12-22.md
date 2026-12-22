# Consortium Crystal Collection (10265)

Nether-Stalker Khay’ji 19880 pēc 10264 piedāvā vienu *Arklon Crystal Artifact* 28829. Vietējā TDB 735.00 world arhīvā vienīgais avots ir Pentatharon 20215 ar 100% iespēju. Darba datos viņam bija 79,6006%, un ļoti reti to deva arī Nether Drakonid 19853. Paņemtais kristāls palika somā pēc kvesta atmešanas.

Migrācija `2026_12_22_19_arklon_crystal_artifact.sql` atjauno arhīva laupījumu un vienas vienības izņemšanu pēc kvesta atmešanas. Darba datos paliek Pentatharon pastāvīgais izvietojums 25540 un kustības veids. Migrācija izpildīta divreiz pagaidu MySQL tabulās, salīdzinot pārējās laupījuma rindas. Sākotnējā datu zonde kļūdaini gaidīja nekustīgu Pentatharon. Darba datu pārlasīšana apstiprināja sākotnējo kustības vērtību 1, kas saglabāta arī pēc migrācijas.

## Serveris

Sākotnējie dati atkārtoja kristāla palikšanu somā pēc atmešanas. Ar labotajiem datiem pārbaudīts priekšnosacījums, laupījuma liegums spēlētājam bez kvesta, mājdzīvnieka pēdējais sitiens, vienas vienības paņemšana, atkārtota laupījuma liegums, atmešana, atkārtota pieņemšana, spēlētāja pēdējais sitiens un nodošana Khay’ji. Pēc nodošanas pārbaudīts *A Heap of Ethereals* 10262 piedāvājums.

Darba serveris ielādēja migrāciju un aizvērās ar kodu 0. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Gala pārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju. No 23 748 kataloga ierakstiem mainījās tikai 10265 kvesta dati. Paralēlais 10406 C++ labojums mainīja arī kataloga koda atsauces.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-22-arklon-crystal/` saglabātas 93 pārbaudītas diagnostikas datnes. Diagnostikas manifesta SHA-256 ir `6219F47DE20D941CEC0014A8294B2AF11879B99F30407BFF234AFFFDE6BAD245`. Noņemti trīs testa būves faili ar 66 622 357 baitiem. Dzēšanas manifesta SHA-256 ir `35F6264AEE344B5BB0EC4553FF645345F2740A01B0A21594DB4BED9309F052C2`.

## Klients

Vēl jāpārbauda Pentatharon cīņa, laupījuma logs, atmešana un faktiskā nodošana spēles klientā.
