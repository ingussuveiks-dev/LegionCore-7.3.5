# To the Deeps ceļa norāde

Kvesta 43644 Dalaranas ceļa punkts kartē 1220 (kartes apgabals 1014, stāvs 10) bija pie `-831, 4259` ar piesaisti 1137877. Darba datos `Portal to the Maelstrom` 251311 (izvietojums 110610) atrodas pie `-847.587, 4321.37` Krasus’ Landing. Tā burvestība 215792 ved uz Maelstrom karti 1469. Citu klases zāles kvestu datos šim punktam jau izmantota piesaiste 1194536, piemēram, kvestiem 44545 un 44547.

Pārvietots tikai esošais Dalaranas punkts uz `-848, 4321`, izmantojot piesaisti 1194536. Kvesta angļu norādē pievienots portāla nosaukums un atrašanās vieta. Pirmajā darba MySQL izpildē mainījās četri ieraksti, atkārtotā izpildē nulle. Pēc izpildes pārbaudīts punkts, abi angļu teksta avoti, pārējie kvesta kartes punkti un esošais ceļojuma mērķis 285594.

Spēlētāja worldserver uzdevuma norādi un kartes datus ielādēs nākamajā palaišanas reizē. Klientā vēl jāapstiprina, ka norāde, izvēloties kvestu, rāda pareizo portālu. Atsevišķs serveris netika palaists. SQL izpildes laikā `Crashes` palika tukša un `DBErrors.log` saglabāja 15 944 baitus. Darba `Server.log` ir saglabāts, ieskaitot citu kvesta devēju statusa pieprasījumus.
