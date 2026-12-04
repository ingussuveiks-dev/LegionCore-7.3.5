# Judgment at the Eye of Eternity

Kvestiem 13384 un 13385 oriģinālā Malygos nāves apstrāde publicē lādi 194158 vai 194159. Desmit spēlētāju lādē 44650 bija tikai 77,51% iespēja, un tajā bija palikusi otra režīma 44651 rinda. Vietējais TDB 735.00 un TDB 1210.26091 apstiprina katras lādes sākotnējo priekšmetu un 100% iespēju. Atjaunota garantēta viena 44650 vienība savā lādē, noņemta liekā rinda un saglabāts dzimtais 25 spēlētāju laupījuma filtrs.

`Test-QuestObjectLootNative.ps1 -EyeHeartOfMagic` pārbaudīja Alliance un 10 spēlētāju instanci. `-EyeHeartOfMagic25` pārbaudīja Horde un 25 spēlētāju instanci. Abos gadījumos Krasus izsniedza uzdevumus Wyrmrest Temple, Malygos nāves apstrāde publicēja pareizo lādi, īstā laupījuma paka izsniedza vienu atbilstošu sirdi un Krasus to pieņēma atlīdzībai. Otrs kvests palika nepabeigts. Atkārtota laupījuma paka nedeva vēl vienu priekšmetu. Pārbaudes sāka no nāves apstrādes, un iepriekšējās bosa fāzes un klienta skats vēl jāpārbauda.

Migrācijas 56 SHA-1 ir `251562056A10422364787BA7B6BD23F831AFD70E`. Divas ielādes izolētajā datubāzē deva vienādu rezultātu. Abās noslēguma pārbaudēs nebija avāriju, jaunās atkāpes `DBErrors.log` vai servera kļūdu un brīdinājumu. Iepriekšējo testa avāriju izraisīja nepiesaistīta testa tēla instances saglabāšana, kas novērsta ar dzimto saglabāšanas un atvienošanas ceļu. Darba migrācijas `RELEASED` stāvokļa pārbaude un kanoniskais starts vēl jāveic, jo darba MySQL serviss ir apturēts.

Arhīvā `fixed/2026-12-04-eye-heart-of-magic-native/` ir 121 fails. Manifesta SHA-256 ir `3F0D1C07CA966AE7F44D6ACF5C1AF6DF2D74D8C6DCF30B1D68D9948335E61AD3`. Izdzēsti četri aizstāti faili ar 151 041 259 baitiem. Dzēšanas manifesta SHA-256 ir `DF7FCA98C7A0E825667AF1B21275946B5C5834E3C8C0CFC40CCEC461F06F7EF9`.
