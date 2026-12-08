# Valūtas nodošanas mērķu pārrēķins

Pēc valūtas atlikuma maiņas `Player::CurrencyChanged` apstrādāja tikai `HAVE_CURRENCY` mērķus. Tas atstāja *Loyalty Is Its Own Reward* un citus aktīvus `CURRENCY` tipa kvestus nepabeigtus, sasniedzot prasīto atlikumu. Tie tagad izmanto to pašu pabeigšanas un atkārtotas atvēršanas ceļu, ja valūta iztērēta pirms nodošanas. Nodošana joprojām pārbauda un atskaita prasīto summu. `HAVE_CURRENCY` turpina saglabāt savu skaitītāju.

Izolētā pārbaudē vecā bibliotēka atstāja *Secrets of the Timeless Isle* `33098` nepabeigtu pie 5000 Timeless Coins. Labotā bibliotēka pabeidza mērķi, no jauna to atvēra pēc vienas monētas iztērēšanas un atļāva nodošanu pēc atlikuma atjaunošanas. *My Very Own Fortress* `36614` saglabāja prasīto Garrison Resources skaitītāju un gaidīja neatkarīgo kritēriju. *Loyalty Is Its Own Reward* `47606` ar īsto Al’Abas arī pārbaudīti abi statusa virzieni un precīza 1000 monētu atskaitīšana. Pirmais izolētais Garrison mēģinājums avarēja, jo testa kopā nebija ielādēts sasniegumu kritēriju katalogs. Pēc kataloga ielādes abi varianti beidzās bez avārijām, un kanoniskajā `Crashes` nebija jaunu ierakstu.

Izvietotā `worldserver.exe` SHA-256 ir `2B3615A38B3C09D8964DA1CBCD0C773457A2AD260901735A1698898F6F09909A`. Pārbaudes ar kanoniskajām bibliotēkām un PE sasaisti sekmīgas. Pieejamais klienta tests ir kvesta žurnāla attēlojums, sasniedzot vai iztērējot prasīto atlikumu. Abi spēles serveri palika izslēgti.

`build-extractors/bin/Release/fixed/2026-12-08-quest-currency-change/` arhīvā saglabāti 66 diagnostikas faili. Manifesta SHA-256 ir `7221881E4EE707730678550B3960776DA8F3F59A9EBEC6C9845C98B877E22C71`. Iztīrīti 301 222 196 baiti pārģenerējamu failu. Esošais jauktais `DBErrors.log` saglabāts.
