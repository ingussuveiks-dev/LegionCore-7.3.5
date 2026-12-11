# Where's My Wolf?! Torash padošanās ieskaite

Karg 72373/347609 sākotnējā 32993 atlīdzība izmanto 146777 → 146766 un izsauc spēlētājam piesaistīto Durkath 73097. NativeDraenorLevelingCombat sāka no šīs iepriekšējā kvesta nodošanas, pēc tam pieņēma 33826 no īstā izsauktā aktiera.

Torash 72864/333598 pēc padošanās atskaņo 7286400. Burvestība 154449 un padošanās pārtrauc kauju pirms 6. darbības. Šī darbība agrāk prasīja pašreizējo pretinieku. Sākotnējā pārbaudē padošanās un paša Torash nāve notika, bet ieskaite palika nulle arī tad, kad cīņa bija sākta ar īsto pretinieku.

Migrācija `2026_12_11_04_frostfire_torash_surrender_credit.sql` tikai darbībā 6 izmanto iepriekš saglabāto notikuma izraisītāju. Native SmartAI joprojām izmanto esošo laupījuma saņēmēju, ja tāds ir, un var atrisināt spēlētāja aizbildni līdz īpašniekam. Tie paši dialogi, padošanās, paša Torash nāve un īstā kvesta ieskaites apstrāde turpinās sākotnējā secībā. Divreiz piemērojot SQL vienas sesijas pagaidu tabulai, mainījās viena rinda, tad nulle.

Pretpiemērā `wolf-retained-counterfactual` abi kaujas ceļi beidzās bez ieskaites. Pārbaudē `wolf-retained-migration` spēlētāja kauja un aizbildņa viens spēcīgs sitiens deva vienu Torash ieskaiti pēc padošanās. Pirms ieskaites Nerok nebija redzams. Pēc tās sākotnējais Nerok 72500/347684 kļuva pieejams fāzē 3398. Īstais 149340 klikšķis piešķīra 72500 un izsauca īpašniekam piesaistīto 76528. Tas pats Durkath pieņēma kvestu un izmaksāja atlīdzību vienu reizi. Klienta kamera, dialogu atskaņošana, grupas izspēle un pamesta kvesta atsākšana paliek atsevišķas pārbaudes. [WoD kvesta mērķi un maršruts](https://www.wowhead.com/ptr/quest=33826/wheres-my-wolf)

Darba datubāze reģistrēja migrāciju kā `RELEASED` ar SHA-1 `9F5CBB6B6354F04DCF038096F358CEBB4C4AC1E5`. Kanoniskie autentifikācijas un pasaules serveri sasniedza gatavību un pabeidza darbu ar kodu 0. Pēc ielādes pārbaude `wolf-live-world` ar darba pasaules datiem un izolētiem tēliem atkārtoja abus pilnos ceļus. Nebija jaunu servera brīdinājumu, kļūdu vai avāriju ziņojumu.
