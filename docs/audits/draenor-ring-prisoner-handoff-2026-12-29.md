# Prisoner of the Mind un pāreja uz Orb of Dominion

Darba datubāzē `Prisoner of the Mind` (`36017`) pie Khadgara prasa nodotus `Blackhand’s Secret` (`36014`) un `The Unbroken Circle` (`36016`). Abi nosacījumi ir vienā grupā. Dialoga `16796` izvēle `6` sāk ainu `858` ar pakotni `1013`. Objektīvs prasa vienu `85444` ieskaiti. `Orb of Dominion` (`37834`) ir tā paša Khadgara nākamais piedāvājums ar nodota `36017` nosacījumu.

Izolētās datubāzes momentuzņēmumā `Orb of Dominion` vēl norādīja uz `39023`. Pārbaudes laikā privātajā kopijā izmantota darba datubāzē nolasītā iepriekšējā kvesta saite un tās piedāvājuma nosacījums.

Abām frakcijām pārbaudītas visas četras priekšnoteikumu kombinācijas. Pārbaude izmantoja Khadgara īsto dialogu, servera kvesta pieņemšanas un atmešanas apstrādi, ainas pabeigšanas un atcelšanas apstrādi un kvesta atlīdzības pieprasījumu. Pēc atmešanas un atkārtotas pieņemšanas sākās jauna aina, un iepriekšējās ainas pabeigšana jauno mēģinājumu neietekmēja. Atkārtoti pārbaudīta arī atgriešanās pēc izrakstīšanās, priekšlaicīga pabeigšana un atrašanās tornī vai virs pagalma. Derīgā aina pēc pagalma apmeklējuma deva tieši vienu ieskaiti. Khadgars ļāva pieņemt `Orb of Dominion` tikai pēc faktiskās nodošanas, arī tad, kad `Prisoner of the Mind` jau bija pabeigts un gaidīja atlīdzību.

Pārbaudes beigās privātajā kopijā atjaunots sākotnējais `Orb of Dominion` piedāvājums, izņemtas sešas testa personāžu atlīdzības rindas un datubāze korekti apturēta. Paplašināta esošā servera regresijas pārbaude. Darba servera kodam un SQL nebija nepieciešamas izmaiņas. Klientā vēl jāpārbauda Garonas ainas tēlu redzamība, dialogs un pārvietošanās. Šis tests beidzas ar `Orb of Dominion` pieņemšanu.

Darba serveris ar `worldserver.exe` SHA-256 `D8B931B4F7D6D5465A27F11DEB35B0ADB2AFCB88F0642CFB2D82DCBAD36E8A5D` sasniedza gatavību un tika korekti apturēts ar izejas kodu `0`. Pārbaudēs un palaišanā nebija jaunu servera brīdinājumu vai kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-prisoner-handoff` pārbaudītas 69 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `29C1B5C148CF371D5CBEB807E92525190998278EBA059CF4F42CF1AB26E88837`. Izdzēsti trīs liekie testa būves faili, kopā 66 056 687 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `B7C0FB88136D4696E25B77043B8068BD06B0EEB8043733DB61F72BB1ABDFBF41`.
