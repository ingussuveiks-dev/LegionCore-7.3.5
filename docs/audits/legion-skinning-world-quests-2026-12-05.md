# Legion ādu ieguves pasaules uzdevumi

Kvestiem 41333 un 41343 bija sākotnējās rotācijas un priekšmetu ieguves avoti, bet trūka zonas, kurā serveris uzdevumu pievieno spēlētāja žurnālam. Dati sasaista 41333 ar Val’sharah (7558) un 41343 ar Stormheim (7541). Esošie ādu avoti ir izkaisīti pa vairākiem katras zonas apgabaliem. 134810 dod radījums 100409, savukārt 134817 dod radījumi 107667 un 111387. Pārbaudītās rotācijas saglabā 12 stundu ilgumu, ādu noņemšanas prasmi 75 un piekļuves kvestus 41694 vai 45727.

## Servera un izvietošanas pārbaudes

- Izolētajā datubāzē migrācija piemērota divreiz. `Test-QuestObjectLootNative.ps1 -LegionSkinningWorldQuests` pārbaudīja abu frakciju spēlētājus sākotnējo radījumu izvietojumos. Pēc atbilstošas piekļuves un prasmes uzdevumi sākās un katrs no trim radījumu veidiem deva īsto laupījumu pēc Legion burvestības 8613. Serveris patērēja astoņas savāktās ādas un izsniedza atlīdzību vienreiz. Kontrolmēģinājums ar sākotnējo tukšo apgabalu abiem uzdevumiem atkārtoja trūkstošo sākumu. Abos gala mēģinājumos stderr bija tukšs un nebija jaunu servera kļūdu vai avāriju.
- Darba MySQL reģistrēja `2026_12_05_05_legion_skinning_world_quest_areas.sql` kā `RELEASED` ar SHA-1 `E9327012DF1044125A3D58663B1D93A28EA8F4CE`. Pēc ielādes pārbaudītas abas zonas. Darba `worldserver` ar PID 3336 sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Testa MariaDB ar PID 21972 korekti aizvērās ar kodu 0.

Arhīvā `fixed/2026-12-05-profession-skinning/` saglabāti 143 diagnostikas faili. Arhīva manifesta SHA-256 ir `AAAE84E8A660F3836E7A283E680610A7C270A27E2E6554DF3494CDD04C73F0E8`. Izdzēsti četri būves faili ar 150 656 961 baitu. Dzēšanas manifesta SHA-256 ir `9D02E816FA5BE6227B823FAEB72174E41F8AD4BDB99AE97540F3A483CB27018E`. Darba izpildfailu un konfigurācijas kontrolsummas sakrita un avāriju mape bija tukša.

Spēles klientā vēl jāpārbauda kartes marķieri un parastā gaita no kaujas līdz laupījuma paņemšanai. Izolētā pārbaude sāka no radījuma līķa ar īsto laupījuma tiesību īpašnieku un izpildīja ādu noņemšanu ar servera burvestību.
