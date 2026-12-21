# Lost Isles — Light at the End of the Tunnel (25125)

Darba datos Morale Boost (25122) un Throw It On the Ground! (25123) veido priekšnosacījumu grupu. Abu nodošana atver Light at the End of the Tunnel pie personīgās Assistant Greely. Vecais Brute Brutality (25124) saglabājas datos ar nodošanas saiti, un TDB 735.00 to atzīmē kā izņemtu kvestu.

## Servera pārbaudes

- Abos izmēģinājumos pārbaudes spēlētājs nodeva Kaja’Cola Gives You IDEAS! un pieņēma abus kvestus pie savas izsauktās Greely. Ar abiem kvestiem žurnālā un pēc tikai viena kvesta nodošanas Greely nepiedāvāja 25125. Arī tiešs pieņemšanas pieprasījums šajos stāvokļos tika noraidīts.
- Pirmajā secībā spēlētājs vispirms atbrīvoja deviņus gūstekņus un nodeva Morale Boost. Pēc tam viņš paņēma dvēseles akmeni no lādes un izlietoja to uz Blastshadow līķa. Otrajā secībā viņš vispirms ar parasto laupījuma darbību paņēma akmeni no paša Blastshadow līķa un nodeva 25123. Pārbaudes vidē dzēriena kārbām palielināta iegūšanas iespēja un izmantots laupījuma koeficients. Darba servera izkrišanas biežums netika mērīts.
- Abos gadījumos Greely piedāvāja 25125 pēc otrās nodošanas. Greely noraidīja 25125 nodošanu, un sākotnējais Mine Cart pieņēma kvestu. Ratiņi nepiedāvāja 25184 pirms šīs nodošanas. Pēc nodošanas tie piedāvāja Wild Mine Cart Ride un ar parasto kvesta pieņemšanu iesēdināja spēlētāju personīgajos ratiņos. [Servera pārbaude](../../tools/tests/NativeLostIslesSoulstone.cpp)
- Abu secību pārbaudēs, atkārtotajā Morale Boost un Precious Cargo pārbaudē un 53 kataloga testos nebija jaunu servera brīdinājumu vai avāriju. Sākotnējā atkārtotajā pārbaudē privātajā kopijā trūka dvēseles akmens skripta sasaistes. Pēc uzstādītās migrācijas ielādes šī pārbaude arī izgāja bez jauniem DBErrors ierakstiem.
- Arhīvā `build-extractors/bin/Release/fixed/2026-12-21-lost-isles-tunnel` saglabāti 145 diagnostikas faili ar pārbaudītām SHA-256 kontrolsummām. No sešiem pabeigto testbūvju failiem atbrīvoti 134 328 657 baiti.

## Klienta pārbaudes

7.3.5 klientā vēl jāpārbauda Greely dialogs, gājiens caur tuneli un nodošana pie ratiņiem. Pārbaude serverī novietoja tēlu pie attiecīgajiem aktieriem un beidzās pēc iekāpšanas. Delicia uzvedība pēc Blastshadow nāves paliek atsevišķa pārbaude. [Warcraft Wiki kvesta piezīmes](https://warcraft.wiki.gg/wiki/Throw_It_On_the_Ground!)
