# This Is the End (14220)

Šis Gilneas kvests bija pieejams Cataclysm beta versijā un tika izņemts pirms Legion. 7.3.5 klienta `QuestV2` tabulā vēl ir ieraksts `14220` ar bitu `7799`. Vietējā pasaules datubāzē bija palicis nosaukums un nodošanas saite uz Lord Darius Crowley `35619`. Šim aktierim nav izvietojuma un kvestam nav sākuma, mērķu, priekšmeta, burvestības vai pārejas no blakus kvestiem. Migrācija reģistrē `14220` kā izņemtu kvestu standarta `disables` tabulā. [Kvesta vēsture](https://www.wowhead.com/quest%3D14220/this-is-the-end)

## Servera pārbaudes

- Pirms un pēc migrācijas nolasīti `14218`, `14220`, `14221` un `14222`, piedāvāšanas un nodošanas saites, `14220` mērķu skaits un `35619` izvietojumu skaits. Vienīgā uzvedības izmaiņa ir `sourceType=1, entry=14220, flags=0`. Iepriekšējās saites `14218 → 14221 → 14222`, to sākuma un nodošanas aktieri un `14222` atlīdzības burvestība `93477` sakrīt abos nolasījumos. `Player::CanTakeQuest` izmanto standarta kvesta atspējošanas pārbaudi.
- Kanoniskais atjauninātājs reģistrēja `2026_12_21_79_gilneas_retired_this_is_the_end.sql` kā `RELEASED` ar SHA-1 `23EAF35154BF6D25A78B711154A56F7967D8B975`. Serveris ielādēja kvestu atspējošanas tabulu, sasniedza gatavību un pabeidza darbu ar kodu `0`. Pēc palaišanas nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Izpildfails palika ar SHA-256 `8F4BDBEEDE0C61F62BA72F508AAEE210717642319BE23796DF32167218607510`.
- Atjaunotajā 1.–100. līmeņa katalogā joprojām ir 23 748 kvesti pārbaudes tvērumā, no kuriem 22 106 ir iespējojami. Visas 54 kataloga pārbaudes izgāja. Lokālais servera nolasījums, palaišanas diagnostika un to SHA-256 manifests glabājas `build-extractors/bin/Release/fixed/2026-12-21-gilneas-retired-14220/`.

## Klienta pārbaudes

Spēles klientā nav pārbaudīta apkārtējo `14218`, `14221` un `14222` kvestu izspēle. Šīs migrācijas pārbaude aptver servera datus un to ielādi.
