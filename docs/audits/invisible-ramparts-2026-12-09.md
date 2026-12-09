# Invisible Ramparts

*Invisible Ramparts* 34780 izmanto četrus sākotnējos *Charged Resonance Crystal* novietojumus un trīs pilonus, ko Exarch Hataaru izsauc ar burvestībām 161725, 161726 un 161728. Kristālu var paņemt ar aktīvu kvestu un vienlaikus nest vienu. Katrs pilons pieņem sava kvesta īpašnieka kristālu, ieskaita vienu mērķi un izpilda sākotnējo animācijas, pārvietošanās un aizvākšanas secību. Atgriežoties darbnīcā, serveris atjauno pazudušos pilonus, kuru mērķi vēl jāizpilda.

## Servera pārbaudes

Iepriekšējā būve ļāva izmantot kristālu pirms kvesta. Kad sākotnēji izsauktie piloni pazuda, tie vairs neatjaunojās. Ar labojumu servera pārbaudē diviem spēlētājiem vienlaikus bija katram savi piloni. Cita spēlētāja pilons un attāls pilons kristālu nepatērēja. Pēc atmešanas serveris iztīrīja tikai attiecīgā spēlētāja pilonus un kristālu. Pēc viena pilona aktivizēšanas pazudušais neaktivizētais pilons atjaunojās, saglabājot jau nopelnīto ieskaiti.

`Test-QuestObjectLootNative.ps1 -InvisibleRamparts` ar darba bibliotēkām pārbaudīja paņemšanu no sākotnējiem objektiem, visu trīs pilonu ieskaiti, iedegšanās burvestības 161614 un 161638, nodošanu pie īstās vadības pults un `Defenstrations` pieņemšanu turpat. Objektiem izolētajā pārbaudē palaists servera atjaunošanas cikls līdz `GO_READY`; pirmie mēģinājumi objektu bija atjaunojuši par īsu un beidzās bez avārijām. Atkārtoti sekmīgas arī `-CircleTheWagon`, `-EmbaariYrel` un 92 personīgo kvestu laupījuma pārbaudes. Kristālu izcelšana, pilonu animācijas un ainu atskaņošana vēl jāpārbauda spēles klientā.

## Izvietošana un diagnostika

Darba MySQL reģistrēja migrāciju `2026_12_09_14_invisible_ramparts.sql` kā `RELEASED` ar SHA-1 `8492B8F685B492EE767FFFE96E702A8ECDECE4C5`. Datu pārbaudē reģistrēti visi trīs pilonu skripti, saglabātas 15 aktivizācijas darbības un četras sākotnējās Hataaru izsaukšanas darbības. Gala sasaistē pārbaudīti `Map::SummonCreature` un `GameObject::Use` no jaunās `game.lib`, kā arī pilona skripts no jaunās `scripts.lib`. Darba `worldserver.exe` SHA-256 ir `0F364E73E1FE3DDBDED11BBDD14C5D242BD27BD5F1413DB18C5D131BE4D080AC`.

Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Pēc pārbaudēm nebija jaunu avāriju, servera brīdinājumu vai kļūdu un jaunu `DBErrors.log` ierakstu. Izolētā MariaDB instance PID 15760 arī korekti izslēdzās ar kodu 0.

`fixed/2026-12-09-invisible-ramparts/` saglabāti 209 diagnostikas faili. Arhīva manifesta SHA-256 ir `C67DF1ED911BA4D20B0600410A3605813C5B5B1E0C9347A614FC8FE79E58C1EF`. Noņemti 37 pagaidu būves faili ar 3 235 046 778 baitiem. Dzēšanas manifesta SHA-256 ir `36A6E9166B716A936BC501ED0AC27518236241037C68A5E84C9B23B067685F36`. Saglabāta iepriekšējās darba būves atkopšanas kopija.
