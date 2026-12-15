# Šamaņa Hex apmācība uz kuģa

Horde šamanis pēc ielogošanās bez avārijas sasniedza *Ribbit, Ribbit*. Spēlētāja attēlā uz klāja redzams *Target Dummy* un mērķis *Cast Hex on the soldier* paliek 0/1.

26972 datos abām šamaņa apmācībām ir darbība 51514 *Hex*. Elemental scenārijā 1091 tās posms ir 2436 un kritēriju koks 47791. Enhancement scenārijā 1182 posms ir 2858 un koks 52603. Abos lieto kritēriju 29963. Burvestības mērķu tipa maska 8385 pieļauj humanoīdus. Iepriekšējais posma atlasītājs atstāja 107104 manekenu, kura tips 9 ir mehānisks. Darba kuģu veidnes 109010 *Alliance Infantry* un 111995 *Horde Grunt* ir humanoīdi un jau kalpo tai pašai apmācībai kā vēlākie sparinga dalībnieki.

*Hex* posmā tiek publicēts savas frakcijas pasīvs karavīrs pārbaudītajā treniņu mērķa vietā uz kuģa klāja. Tas paliek sasniedzams un līdz ieskaitei iztur nejaušus trāpījumus. Pēc īsta metiena ieskaitei vajag šī tēla uzlikto *Hex* auru uz tieši šī karavīra. Parastā izsaukuma paziņojums pirms trāpījuma ieskaiti nedod. Pēc posma karavīrs vēl īslaicīgi paliek redzams, lai klients paspēj parādīt pārvēršanos. Nākamajā posmā turpinās sākotnējā mērķu atlase. Papildu kritēriju datu rinda attiecas uz 29963 abos šamaņa variantos.

Pārbaudīta saderība ar 26972 kritēriju un mērķu tipu datiem, izpildīta kompilācija un gala saitē pārbaudīts viens jaunais `boost_experience.obj`. Saišu kartē ir karavīra ieskaites apstrāde un piesaistītais kritērija skripts. Darba `worldserver.exe` SHA-256 ir `46D21F161FE3E569F62C5C2D26839A5B8D450E7B051677A410AB12A8E08957A1`. Abu serveru apturēšanas laikā pārbaudīta kopijas identitāte un pēc tās ievietota migrācija `2026_12_15_05_boost_shaman_hex_target.sql` ar SHA-1 `B54C1CA1884C574787B38C7DCF04AE1BB8F56087`. Pirms lietotāja starta avāriju mapē nebija ziņojumu. Lietotāja aktīvās spēles laikā atsevišķa automātiska servera palaišana vai zonde netika veikta. Vēl jāpārbauda karavīra parādīšanās, pārvēršanās un pāreja uz nākamo posmu klientā.

Pēc lietotāja starta migrācija reģistrēta kā `RELEASED` ar paredzēto SHA-1. Darba datos 29963 tagad atsaucas uz `achievement_boost_lesson_hex`. Palaišanā nebija jaunu `DBErrors.log` ierakstu vai avāriju ziņojumu.
