# Orgrimmar klases ieroču piedāvājumi

Terga Earthbreaker `72939` un Kranosh `88705` darba datos pieņēma ievadkvestus `27280` un `27282`. Turpinājumi `27397` un `27402` bija piesaistīti tikai Kardris `3344` un Zevrist `3326`, kuriem pasaulē vairs nav novietojumu. Vietējā 26124 angļu lokalizācija ievadkvestos jau nosauc Tergu un Kranosh. Tās pašas izmaiņas apraksta spēlētāji. [Terga’s Task](https://www.wowhead.com/mop-classic/quest=27397/dreamseekers-task) · [Token of Power](https://www.wowhead.com/quest=27402/token-of-power)

Migrācija pievieno abu turpinājumu piedāvājumus pie faktiskajiem ievada saņēmējiem. Spēkā ir Horde rases, Shaman un Warlock klases ierobežojumi un attiecīgā ievadkvesta saņemtā atlīdzība. Abi turpinājumi prasa to pašu Shadowfang Keep laupījumu. `27397` nodod Saru Steelfury, un `27402` nodod Godan.

`Test-QuestObjectLootNative.ps1 -ClassWeaponOffers` sākotnējā datu kopā nodeva abus ievadus un atkārtoja pazudušos piedāvājumus. Ar salabotajiem datiem parādījās dzimtais nākamā kvesta logs, un faktiskie spēlētāji varēja pieņemt savas klases kvestu no attiecīgā trenera. Pirms atlīdzības par ievadu, citas klases spēlētājam un citas frakcijas spēlētājam turpinājums palika nepieejams. Pagaidu datubāzē migrāciju izpildīja divreiz, un katra saite saglabājās vienā eksemplārā.

Darba datubāzē migrācija ir `RELEASED`, SHA-1 `E73138ADA967CBFCF16E8D27E4955985B52412A6`. Pēc migrācijas nolasītas abas jaunās saites, abas vecās saites un abu kvestu klases un priekšnosacījumi. Kanoniskais worldserver sasniedza gatavību un beidza darbu ar kodu 0, bez jauniem brīdinājumiem, kļūdām, avārijām vai papildinājumiem `DBErrors.log`.

Šī pārbaude aptvēra ceļu no ievada līdz Shadowfang Keep uzdevuma saņemšanai. Turpinājumu ar visu priekšmetu paņemšanu un abu klases ieroču saņemšanu pārbaudīja nākamajā auditā. Piedāvājumu diagnostikas kopijas glabājas `build-extractors/bin/Release/fixed/2026-11-30-orgrimmar-class-weapon-offers`. [Shadowfang Keep klases uzdevumi](shadowfang-class-quest-loot-2026-11-30.md)
