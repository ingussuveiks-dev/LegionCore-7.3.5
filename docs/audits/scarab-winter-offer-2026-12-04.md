# Call of the Scarab un vecais ziemas kvesta piedāvājums

Pielāgotā Jaungada kvesta 90000 abi piedāvājumi bija piesaistīti notikumam 77, *Call of the Scarab (Alliance Flag)*. Abi izsniedzēji ir Greatfather Winter’s Helper, un kvesta teksts ved pie Albond. Pielāgotie ziemas bosi izmanto slēgtos 823 un 824 notikumus. Dzīvās rakstzīmju shēmas kopsavilkumā bija nulle aktīvu vai atalgotu 90000–90007 uzdevumu.

No 77 noņemti abi nepareizie 90000 piedāvājumi un abi saglabāti pasaules datubāzes tabulā `_backup_20261204_event77_custom_winter_offer`. Albond un viņa SmartAI dati dokumentē vēsturisko uzdevumu. Pielāgotās Jaungada ķēdes patstāvīgai atjaunošanai vajadzīga konfigurēta sezonas norise un pilna tās progresa pārbaude.

Izolētā MariaDB migrācija izpildīta divreiz. Abas reizes saglabājās divi arhivētie piedāvājumi un visu pārējo 340 notikumu piedāvājumu iepriekšējā kontrolsumma. Darba MySQL atkārtotā nolasīšana apstiprināja astoņus vēsturiskos kvestus un četrus 6983/7043 Winter Veil piedāvājumus. Migrācijas SHA-1 ir `96E98DA42D313177FB102610CCBDCD1BBBB0CB4B`, statuss `RELEASED`.

Darba serveris sasniedza gatavību un pabeidza darbu ar kodu 0. Pēc starta nebija jaunu `DBErrors.log` ierakstu, neizskaidrotu brīdinājumu vai avāriju. Mapē `build-extractors/bin/Release/fixed/2026-12-04-scarab-winter-offer/` saglabāti 14 pārbaudīti diagnostikas faili. Arhīva `sha256.json` SHA-256 ir `35940587632539B2E7380CE16F6A62ECD4E8FA6296453C1C7FE1840EEA812EB8`.
