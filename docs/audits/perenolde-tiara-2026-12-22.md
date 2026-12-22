# The Perenolde Tiara (543)

Count Remington Ridgewell 2285 Stormwindā sūta spēlētāju pēc *Perenolde Tiara* 3684, ko glabā Grel’borg the Miser 2417. Mērķim 253190 vajag vienu eksemplāru. Darba iespēja bija 71,5398%, un atmetot kvestu, paņemtais priekšmets palika somā. Grel’borg bija divi izvietojumi, un viņa SmartAI sarakstā trūka kaujas darbību.

Vietējā TDB 735.00 world arhīvā ir viens aktieris pie (588.219, -329.957, 150.794) ar 120 sekunžu atdzimšanu, viena garantēta kvesta laupījuma rinda un trīs kaujas darbības. Arī vietējā jaunākajā TrinityCore arhīvā ir tikai šis izvietojums. Darba GUID 131648 atbilst vēsturiskajām koordinātām. Papildu GUID 344217 nebija addon ieraksta, patruļas, formācijas, tā uzvedības skripta, notikuma, grupas vai saistītas atdzimšanas.

`2026_12_22_12_perenolde_tiara.sql` atstāj sākotnējo Grel’borg, atjauno *Bloodlust*, *Rain of Fire* un *Quick Flame Ward*, garantē vienu tiāru atbilstoša kvesta spēlētājam un piesaista viena priekšmeta izņemšanu. Abi izvietojumi un laupījuma rindas pārbaudītas MySQL pagaidu tabulās, izpildot migrāciju divreiz.

## Serveris

Sākotnējo datu zonde atkārtoja tiāras palikšanu somā pēc kvesta atmešanas. Labotajos datos pārbaudīts Ridgewell piedāvājums, viens Grel’borg izvietojums un visas trīs burvestības īstā cīņā. Spēlētājs bez kvesta priekšmetu nesaņēma. Mājdzīvnieka pēdējais sitiens ļāva īpašniekam paņemt vienu tiāru. Pārbaudīta izņemšana pēc atmešanas, atkārtota pieņemšana, jauns laupījums pēc spēlētāja sitiena un nodošana Ridgewell.

Darba serveris ielādēja migrāciju, sasniedza gatavību un aizvērās ar kodu 0 bez jaunas diagnostikas. Darba datubāzē migrācija ir `RELEASED` un atbilst SQL SHA-1. Papildu izvietojuma sākotnējā rinda ir `build-extractors/bin/Release/fixed/2026-12-22-tiara-bnaar-roster/tiara-roster-predeployment-world-rows/perenolde-duplicate-spawn.sql`.

Abiem šīs kārtas labojumiem kopīgajā arhīvā saglabātas 254 datnes ar pārbaudītām kontrolsummām. No testa būves izņemtas trīs atjaunojamas datnes, kopā 66 439 310 baiti. Pēc tīrīšanas pārbaudītas 193 datņu kontrolsummas.

## Klients

Atvērtas Alterac pieejas, burvestību animāciju un līķa laupījuma loga pārbaudes.
