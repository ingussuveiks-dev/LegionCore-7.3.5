# To Northrend — Orik Trueheart pie Shield Hill

Spēlētājs ieradās pie pareizā ugunskura ar izpildītu izvēles portāla mērķi, taču Orik un atrašanas ieskaite nebija pieejama. Oriģinālais Orik ir NPC 105724, izvietojums 366108 kartē 571 un apgabalā 4057. Tā koordinātas atbilst kvesta 42002 punktam `(-55, -4837)`. Fāze 6285 zonā 495 līdz šim ieslēdzās tikai tad, kad 42002 jau bija pabeigts vai nodots.

Migrācija `2026_12_08_36_truthguard_orik_arrival.sql` atver šo pašu fāzi arī aktīvam 42002. Pārbaudīti visi trīs nosacījumi darba datubāzē, saglabātais SmartAI 105726 atrašanas avots 30 jardu attālumā, sākotnējā nodošana pie 105724 un turpinājums *The End of the Saga* (42005) pie tā paša NPC. Izvēles portāla mērķis 105725 nemainās. `updates` ieraksts ir `RELEASED` ar SHA-1 `0A70937A0AC4F1AA98A4D6F13278D4771E522ED2`.

Pārbaudīti kvesta dati un saites. Aktīvās izspēles laikā atsevišķa automatizēta testa sesija šim kvestam netika palaista. Orik redzamību, atrašanas ieskaiti, nodošanu un nākamā kvesta piedāvājumu spēles klientā vēl pārbauda spēlētājs. Citām šīs sesijas Northrend skriptu un modeļu kļūdām ir atsevišķi cēloņi.
