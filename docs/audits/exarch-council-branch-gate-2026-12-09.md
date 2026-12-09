# The Exarch Council

*The Exarch Council* 34782 pēc Maraad piedāvājuma var nodot Exarch Othaar. Pēc atlīdzības Othaar piedāvā gan Naielle, gan Hataaru atzaru. Vecajos datos *Fun with Fungus* atlīdzība pietika, lai Akama sāktu *Exarch Maladaar* 34787. Labojums patur sākotnējo Naielle priekšnosacījumu un papildus prasa *Shut ’er Down* atlīdzību. Abu atzaru pabeigšanas secību var izvēlēties. [Naielle atzara noslēgums](https://warcraft.wiki.gg/wiki/Fun_with_Fungus) · [Hataaru atzara noslēgums](https://warcraft.wiki.gg/wiki/Shut_%27er_Down)

## Servera pārbaudes

`Test-QuestObjectLootNative.ps1 -ExarchCouncilBranches` ar darba bibliotēkām pārbaudīja Maraad piedāvājumu, Othaar atlīdzību, abus ievadkvestus pie to sākotnējiem aktieriem, 12 sporas, īstās *Override Lever* sviras ieskaiti un abu uzdevumu atlīdzības. Ja spēlētājam bija tikai Naielle atlīdzība, pie Akama piedāvājuma vēl nebija. Pēc Hataaru atlīdzības īstais Akama 353238 piedāvāja *Exarch Maladaar*. To varēja nodot pie īstā Maladaar 353241 un pieņemt *Trust No One*.

Pretējā secība pārbaudīta ar sagatavotu jau nopelnītās Hataaru atlīdzības stāvokli. Kamēr trūka Naielle atlīdzības, piedāvājums bija nepieejams. Pēc abu atlīdzību reģistrēšanas Akama pieņēma kvestu parastajā servera ieejas punktā. Vēsturiskajos norādījumos Akama var parādīties arī pie Elodor Dig. Pārbaudītais darba aktieris ir 353238 pie Naielle. Otra Akama novietojuma un sarunu atskaņošanai vēl vajadzīgs precīzs izvietojuma avots un klienta pārbaude.

## Izvietošana un diagnostika

Darba MySQL reģistrēja `2026_12_09_17_exarch_council_branch_gate.sql` kā `RELEASED` ar SHA-1 `086D1A229C9116321FA9F507A0E7F69EA964B5BA`. Darba `worldserver.exe` SHA-256 ir `B0060A10AF27BCE9E3E74EE9C0972D46A5427C7E506FC1FA9DB7B33D761A830A`. Abi darba serveri sasniedza gatavību un korekti izslēdzās ar kodu 0. Nebija jaunu avāriju, kļūdu, brīdinājumu vai jaunu `DBErrors.log` ierakstu.

`fixed/2026-12-09-exarch-council-branch-gate/` saglabāti 32 diagnostikas faili ar manifesta SHA-256 `0CDD0B44C228A924DE48E207C94890FABAC780160806317FBABABE1FBE59E32E`. Noņemti 13 pagaidu būves faili ar 734 747 881 baitu. Dzēšanas manifesta SHA-256 ir `2FB9CC07DE961F3B0C1FB3A9FD96CDBE7879E4F1E793B4590FC31387B583AD93`.
