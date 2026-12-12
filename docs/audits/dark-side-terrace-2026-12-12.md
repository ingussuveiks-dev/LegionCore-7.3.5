# The Dark Side of the Moon 35093

Velen piedāvāja 35093, taču Yrel 76290 terases fāze 4994 un tās tuvuma darbība pārbaudīja tikai 34054. Tādēļ ar 35093 vien terases aina nesākās. Abiem kvestiem 26972 pasaules datos ir vienādi mērķi, 73313 un 74632. Vēsturiskajā 35093 aprakstā spēlētājs satiek Yrel pie takas, seko viņai un cīnās ar Arkeddon. [35093 apraksts un spēlētāju ziņojumi](https://www.wowhead.com/quest=35093/the-dark-side-of-the-moon)

Migrācija pievieno 35093 atzaru esošajai Yrel fāzei un SmartAI tuvuma nosacījumam. Pēc abu mērķu ieskaites tā atver esošo nodošanas Yrel 73395 (`357427`, fāze 4996). Atzars darbojas, kad 34054 nav kvestu žurnālā un nav atalgots. Atlasītais tālākais 33837 piedāvājums šajā pārbaudē netika izmantots.

Izolētā servera zondē sākotnēji Velen pieņēma 35093, bet tuvumā esošā Yrel bija citā fāzē. Ar migrāciju zonde noņēma 35093 no žurnāla un pārbaudīja abu Yrel fāžu slēgšanu. Pēc atkārtotas pieņemšanas tuvuma darbība palaida 7629000, gājiens deva 73313 un 7629001 izsauca Arkeddon. Pēdējo sitienu deva spēlētāja sargs. Ieskaiti saņēma spēlētājs, kas pēc tam pie Yrel saņēma atlīdzību vienu reizi. Tajā pašā pārbaudē 34054 turpināja darboties līdz atlīdzībai.

Kanoniskie `worldserver` un `bnetserver` ar migrāciju sasniedza gatavību un korekti izslēdzās ar kodu 0. `Test-DarkSideTerraceData.ps1` nolasīja faktiskās fāzes, mērķus un SmartAI nosacījumus. Pēc migrācijas atkārtoti izpildīts abu variantu maršruts līdz atlīdzībai. Nebija jaunu vai mainītu avāriju, jaunu `DBErrors` ierakstu vai neizskaidrotu servera brīdinājumu. Klienta gājiens, ainas un balsis paliek pārbaudāmas spēlē.
