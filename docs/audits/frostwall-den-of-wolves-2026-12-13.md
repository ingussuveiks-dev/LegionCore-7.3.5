# Den of Wolves 34379

Frostwall sākuma kartē 1152 Drek’Thar `344935` piedāvā kvestu un Rylak `78320/344877` sāk pāreju uz Draenor 1116. Saglabāta īstā `CMSG_SPELL_CLICK` mijiedarbība. Pēc kartes ielādes spēlētājam piesaistīts `158077/78322` ar 26972 `SummonProperties` 64 un transportlīdzekļa 3137 nulles sēdvietu. Uz lidojuma laiku pastāvīgā garnizona zonas pāreja gaida, kamēr konkrētais brauciens beidzas vai tiek atcelts.

Transportlīdzeklis izmanto visus 14 klienta ceļa `4018` punktus līdz Wor’gol `(5988.4473, 6186.5981, 71.5461)`. Lidojuma laikā palaista `158513` aina `607/793`. Nosēšanās pārbauda īsto pasažieri un lidojuma galapunktu pirms 78320 ieskaites un Wor’gol lidojuma punkta 1432 atklāšanas. Lidojuma ātrums 30 atbilst pavadoņu ceļiem pakotnē. [WoD brauciena apraksts](https://warcraft.wiki.gg/wiki/Den_of_Wolves)

Izolētajā servera zondē, izmantojot darba pasaules un hotfix datus, pārbaudīta Horde kvesta pieņemšana, īstais klikšķis, kartes pārejas paketes apstiprinājums, viena braucēja vieta un personīgais aktieris. Pēc klikšķa un iekāpšanas ieskaite palika 0. Sasniedzot nosēšanās koordinātes, tā kļuva 1, un parastā atlīdzības pakete pie Durotan `70860` nodeva kvestu. Zondes pirmajā mēģinājumā pārvietošanas rinda palika neapstrādāta. Atkārtotā zonde apstrādāja rindu starp atjauninājumiem, kā to dara darba karte.

Kanoniskajā palaišanā `worldserver` ielādēja migrāciju `2026_12_13_00_frostwall_den_of_wolves_ride.sql`. Datubāzē nolasīts stāvoklis `RELEASED`, un atkārtota zonde līdz atlīdzībai izdevās ar publicētajām darba datu rindām. Abi spēles serveri sasniedza gatavību un korekti beidza darbu ar kodu 0. Zondē un palaišanā netika konstatēti jauni avāriju faili, `DBErrors.log` ieraksti vai servera brīdinājumi. `worldserver.exe` SHA‑256 `6EED062B3094EDE57E1CD53E044562438BAC49163B7EA10F90F9BECF45061775`.

Klientā vēl jāapstiprina pārejas attēlojums, pavadoņu redzamība, sākotnējais kameras režīms un `PlayGanarScene` noslēguma ainas laiks. Līmeņu 2 un 3 Frostwall aktieru GUID paņemti no darba datiem, bet šajos līmeņos brauciens līdz atlīdzībai zondē netika izpildīts.
