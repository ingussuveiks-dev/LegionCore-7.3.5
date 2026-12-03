# A Taste For Eggs (29988)

Master Bruised Paw 56714 piedāvā kvestu pēc 29987. Pabeigšanai nepieciešamas 10 Emperor Tern, 4 Whitefisher Crane un 1 Hornbill Strider olas. Legion pasaulē bija visi sākotnējie novietojumi, taču veidnēm 209953 un 209954 trūka laupījuma atslēgu. Papildu Crane Egg 210520 jau bija 40537 atslēga, bet šai atslēgai nebija laupījuma rindas. Vietējā 5.4.8 bāze saglabājusi abus pārus 40536/76501 un 40537/76503 ar vienu kvesta priekšmetu un 100% iespēju.

- Migrācija atjauno divas atslēgas un kvesta laupījumu. Saglabātas Legion slēdzenes 1995, 1994 un 43, Hornbill atslēga 40538 un tā sākotnējā laupījuma rinda. Parastā kvesta atmešana noņem iegūtās olas.
- Izolētā pirmslabojuma pārbaude izmantoja objektu slēdzeņu faktiskās 26972 burvestības. Abi galvenie olu avoti nedeva priekšmetu. Crane Egg izsauca paredzēto diagnostiku par tukšu 40537 atslēgu. Pirmais zondes mēģinājums neiekļāva `LOCK_KEY_SPELL` izvēli. Pēc tās pievienošanas zonde izmantoja slēdzenei atbilstošo burvestību.
- Pēc divkāršas migrācijas piemērošanas zonde pārbaudīja piedāvājuma priekšnoteikumu, laupījuma neesamību pirms pieņemšanas, visus četrus oriģinālos olu objektus, kvesta atmešanu un atkārtotu pieņemšanu. Reāli atvēršanas un laupījuma pieprasījumi savāca 10/4/1 olas. Parastais atlīdzības pieprasījums noņēma olas un atvēra 29989 *Unyielding Fists: Trial of Stone*.
- Kanoniskais serveris ielādēja `2026_12_03_09_taste_for_eggs_loot.sql`, sasniedza gatavību un noslēdzās ar kodu 0. Darba MySQL uzrādīja `RELEASED` un SHA-1 `2F30BB338335F9DD6212B43C3407CE3F0FC1EC07`. Labotajā dzimtā servera pārbaudē un darba servera startā nebija jaunu avāriju, brīdinājumu vai kļūdu. Izolētā MariaDB korekti beidza darbu ar kodu 0.
- `fixed/2026-12-03-taste-for-eggs/` glabājas 70 diagnostikas faili ar pārbaudītu SHA-256. Izdzēsti divi zondes būvējuma faili ar kopā 16 138 189 baitiem. Kanoniskās konfigurācijas, izpildfaili un jauktais `DBErrors.log` pārbaudīti pēc tīrīšanas.

Spēles klientā vēl jāpārbauda olu objektu renderēšana un paralēla vākšana kopā ar citu spēlētāju.
