# Morale Boost un Precious Cargo

Morale Boost `25122` divreiz ieskaitīja vienu Kezan Citizen, ja spēlētājs pēc 1,5 sekunžu atdzišanas vēlreiz iedeva Kaja’Cola, kamēr atbrīvotais goblins devās prom. Abi lietošanas pieprasījumi iztērēja porciju. Tagad dzēriens `52484` pieņem dzīvu, attiecīgajā fāzē esošu gūstekni ar nepabeigtu mērķi. Aizejošam goblinam atkārtota lietošana tiek noraidīta pirms porcijas patērēšanas.

Servera pārbaudē izlietota kvestā izsniegtā porcija un ar oriģinālo slēdzenes burvestību `61437` iegūtas nākamās no visu trīs veidu raktuvju kārbām. Kārbu izkrišanas iespēja pārbaudes datos palielināta līdz 100 procentiem. Pirmslabojuma salīdzinājums apstiprināja dubulto ieskaiti. Labotajā būvē nederīgs mērķis un atkārtota lietošana saglabāja dzērienu. Pēc kvesta atmešanas un atkārtotas pieņemšanas ar īstiem dzēriena lietošanas pieprasījumiem atbrīvoti Ace, Izzy, Gobber un seši citi goblini. Personīgā Assistant Greely pieņēma kvesta nodošanu. [Servera regresija](../../tools/tests/NativeLostIslesKeysAndCola.cpp)

Precious Cargo `14242` sākotnējais Gyrochoppa veica visu sešu punktu maršrutu līdz Vengeance Wake, izsēdināja spēlētāju un atdeva kustības vadību. Thrall zem klāja ieskaitīja kravas atrašanu pēc sarunas, pieņēma kvesta nodošanu un piedāvāja Meet Me Up Top. Otrā Thrall novietojuma fāze šim braucējam neļāva ieskaitīt kravas atrašanu. Serverī pārbaudītais maršruts darbojās jau pirms Morale Boost labojuma.

Klientā vēl jāpārbauda Gyrochoppa kamera un izkāpšanas attēlojums, atbrīvoto goblinu auras, balsis un izskats. Gyrochoppa atslēgas alternatīvās laupījuma iespējas, priekšmeta noņemšana, atmetot Get to the Gyrochoppa, un Kaja’Cola `52483` savākšanas atzari paliek atsevišķas pārbaudes.

Darba servera izpildfailā pārbaudīts Morale Boost izsaukumu ceļš un saglabātie Final Confrontation, Wild Mine Cart Ride, Escape Velocity un Greely izsaukumi. Izgāja 52 kataloga testi. Izolētais un darba serveris izslēdzās ar kodu `0`. Gala pārbaudēs nebija jaunu avāriju, SQL kļūdu vai brīdinājumu. Sākotnējām izolētajām palaišanām trūka dažu aktuālā datu ielādes ierakstu. Pēc to ielādes un oriģinālā kārbas atvēršanas procesa pārbaudes pilnā regresija izgāja.

Arhīvā `fixed/2026-12-21-lost-isles-cargo-morale` saglabātas 232 diagnostikas datnes ar manifesta SHA-256 `6FBB395EADAF5E3E5DC725B62F9111B4FE53F4E08B8BD40423374D42D6DB62AF`. Dzēstas deviņas liekas testa būvju un vecākās atrites datnes ar 492 100 335 baitiem. Dzēšanas manifesta SHA-256 ir `C5CD932A319A68C2561B053A2F19EFED5A20DE9309C7479E39F12F0608F59B84`.
