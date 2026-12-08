# Northrend NPC modeļi

Spēlētāja sesijā desmit izvietojumi neielādējās. Risen Gryphon (27241), Wintergarde Gryphon (27661) un Val’kyr Overseer (24258) izvietojumiem bija piesaistīti vecie modeļi 24446, 24472 un 26101. Šo ID nav Legion 26972 `CreatureDisplayInfo` datos. No desmit konkrētajiem izvietojumiem noņemtas novecojušās piesaistes. Serveris izmanto NPC veidnēs jau esošos atbilstošos modeļus 17166, 27913 un 33997.

`NativeNorthrendDisplayOverrides.cpp` atkārtoja desmit paredzētās ielādes kļūdas ar sākotnējiem datiem. Pēc migrācijas divkāršas izpildes visi desmit sākotnējie NPC ielādējās savās kartes šūnās ar paredzēto modeli. Pēc labojuma nebija jaunu kļūdu, brīdinājumu vai avāriju. Darba datubāzē pārbaudīti visi desmit izvietojumi un migrācijas `RELEASED` ieraksts. `2026_12_08_37_northrend_display_overrides.sql` SHA-1 ir `C6CEC02CD176C2DF3B456ED64DC1C6606658763C`.

Pēc abu Northrend datu labojumu izvietošanas `worldserver` un `bnetserver` sasniedza gatavību bez jaunām kļūdām un korekti aizvērās ar kodu 0. Attēlojums klientā paliek pārbaudāms spēlē.

Oriģinālie žurnāli un 122 diagnostikas faili saglabāti lokāli `build-extractors/bin/Release/fixed/2026-12-08-northrend-models-and-smart-links/`. Manifesta SHA-256 ir `8AECD2B4ABE6C34FCEA6F8E791BC1570E127B52865CB5365B9872B948893E16A`. Liekie abu pārbaužu būvējumi atbrīvoja 312 555 148 baitus. Jauktais darba `DBErrors.log` saglabāts.
