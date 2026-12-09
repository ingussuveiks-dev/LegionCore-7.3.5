# What We Got (34824)

Skaggit (80225) un Senior Peon II (86775) piedāvāja sarunas izvēli pirms kvesta pieņemšanas un atkal pēc sava mērķa ieskaites. Migrācija `2026_12_09_04_what_we_got_dialogue.sql` pārbauda aktīvo kvestu un attiecīgā mērķa stāvokli gan izvēlnē, gan sākotnējā SmartAI notikumā. Saglabātas abas sākotnējās burvestības 162714 un 173673 un to ieskaites darbība.

## Servera pārbaudes

- Izolētā datubāzē ar sākotnējiem datiem apstiprinātas abas priekšlaicīgās un atkārtotās izvēles. Pēc divām sekmīgām migrācijas izpildēm pārbaudīts, ka abas izvēles ir pieejamas aktīvam kvestam un pazūd pēc savas ieskaites.
- Pārbaudīti Gazlowe pieņemšanas un atlīdzības pieprasījumi, abu peonu faktiskās sarunu darbības un izvietotās Frostwall lādes 237191 atvēršana ar klienta darbības paketi. Lāde deva 50 resursus un kritēriju 41325. Atkārtots klikšķis nedublēja resursus vai ieskaiti. Lādes darbība bija pareiza arī ar sākotnējiem datiem.
- Atkārtota pārbaude ar `Test-QuestObjectLootNative.ps1 -FrostwallIntro` un darba būves bibliotēkām pabeigta bez izpildes kļūdām. Agrīnā testa trūkumus novērsa kritēriju kataloga ielāde, spēlētāja sasniegumu inicializācija un faktiskā līmeņa pieredzes sliekšņa iestatīšana. Pēc labojumiem abi agrīnie testa izņēmumi neatkārtojās.
- Darba MySQL reģistrēja visas astoņas rindas un migrāciju kā `RELEASED` ar SHA-1 `BB19FED3D8D52C0138D719334D920B5D98BF5A45`. Darba `worldserver.exe` SHA-256 ir `43B1DF749ABEBA49C539F746EA25948B42A3FB0AABA30DE9A43FF6FA4D2200AF`. Abi spēles serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Esošais jauktais žurnāls ir saglabāts.
- `build-extractors/bin/Release/fixed/2026-12-09-frostwall-intro-dialogue/` pārbaudītas 209 diagnostikas kopijas. `manifest.json` SHA-256 ir `A6EC2A19DA0117EB1CEF9384669BB571398FD121074E47ACD978289142B1EBD1`. Izņemti 35 pagaidu faili, atbrīvojot 1 475 717 268 baitus. Darba avāriju mape ir tukša.

Sarunu atskaņošana, izvēlnes attēlojums un faktiskā klienta izspēle paliek atsevišķa pārbaude.

Privātā MariaDB noslēdzās ar parastu `mariadb-admin shutdown`. Tās žurnālā saglabāti divi astoņu pārtrauktu savienojumu ierakstu kopumi tieši abu agrīno testa izņēmumu laikā. Atkārtotās pārbaudes pabeidza savienojumu aizvēršanu bez šiem brīdinājumiem. Neapstrādātie privātās pārbaudes žurnāli un kontrolsummas glabājas tā paša arhīva `fixture-lifetime-0129/` mapē. Tās manifesta SHA-256 ir `AFDD5EF8076B88078EABFF2DADB0960B8FCE5D6A78365CED5313946C35E8A733`. Darba MySQL turpināja darboties.
