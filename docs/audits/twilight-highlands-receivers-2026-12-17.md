# Twilight Highlands kvesta saņēmēju atjaunošana

*Warm Welcome* (27485, 27486), *In Defense of the Redoubt* (27564) un *Spirit of the Loch* (27660) bija sasaistīti ar Calen 45528 un Countess Verrall 46413, kuriem darba datos nebija novietojuma. Atjaunoti mūsdienu TrinityCore bāzē saglabātie koordinātu punkti kartē 0 ar GUID 14620003 un 14620004. 26972 kartes dati atrisināja Calen uz Vermillion Redoubt 5155 un Countess uz Loch Verrall 5563. Saglabāta šī projekta Twilight Highlands pamata fāze. [Migrācija](../../sql/updates/world/2026_12_17_03_twilight_highlands_receivers.sql) · [Loch Verrall vieta](https://warcraft.wiki.gg/wiki/Countess_Verrall)

Calen jau bija SmartAI sarunas darbība, kas ieskaita 45708. Veidnē SmartAI nebija ieslēgts. Vecajos Legion 2020 un Titans datos tai pašai darbībai arī norādīta nederīga saite uz neesošu 1. darbību. Migrācija atjauno sarunu un noņem tikai šo tukšo saiti, ja nav derīgas saistītās rindas. Tādējādi 7.3.5 ieskaite un turpmākās kvesta saites darbojas bez SmartScript kļūdas.

[Izolētā servera pārbaude](../../tools/tests/NativeTwilightHighlandsReceivers.cpp) sākotnēji atkārtoja abu saņēmēju neesamību. Pārbaudītas abas *Warm Welcome* frakcijas, faktiskā Calen saruna, viena ieskaite, nodošana un `27504` pieņemšana. *In Defense of the Redoubt* pārbaudīts priekšnosacījums, pieņemšana un nodošana abām frakcijām. *Spirit of the Loch* izmantota sākotnējā pieņemšana un nodošana Countess Verrall. Pirms piegādes pārbaudīts nepareizā saņēmēja liegums.

- Pirmais mēģinājums atklāja, ka jaunās bāzes apgabala ID 5473 pie Countess koordinātām 26972 kartē ir 5563. Salabota darba migrācija.
- Pirmā Calen saruna izraisīja nederīgās SmartAI saites kļūdu. Pēc labojuma atkārtotajās sarunās kļūdas nebija. Izolētajam ielādētājam pievienota faktiskās datubāzes ienākošo `NextQuestID` saišu ielāde, lai pārbaudītu abas 27504 priekškvestu alternatīvas.
- Migrācija divreiz izpildīta izolētajā datubāzē. Darba MySQL reģistrācija `RELEASED`, servera SHA-1 `067AAE9923F87E6D678BCCC0A8BA22B3778C2DD2`. Pārbaudīti abi GUID un Calen darbības saite dzīvajā datubāzē.
- Darba process ar PID 32348 sasniedza gatavību un pabeidza darbu ar kodu 0. Beigu pārbaudēs nebija jaunu kļūdu, brīdinājumu vai avāriju. Izpildfails palika ar SHA-256 `701200F744AD75E0C4B515A73A650E405083AF00FFA9F9102108DC77A8AD9F53`.

Testi izmanto servera kvesta un sarunas paketes pie oriģinālajiem novietojumiem. Klienta maršruts un vide nav izspēlēti.
