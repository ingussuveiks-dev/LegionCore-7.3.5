# Desmit Draenor kvestu ieskaites avoti

No 121 kandidāta ar novietotu izsniedzēju un saņēmēju atlasīti tie desmit, kas parādījās arī 86 publicēto maršrutu audita sarakstā ar trūkstošu statisko ieskaites avotu. Darba MySQL atkārtoti nolasīti visi desmit mērķu ieraksti un abas kvesta puses. Astoņu sasaistīto migrāciju `RELEASED` ierakstu kontrolsummas sakrita ar repozitorija failiem. Iepriekšējo servera pārbaužu protokoli aptver piedāvājumu un atlīdzību. Šajā kārtā desmit gadījumiem pārbaudīti dati, saistītais kods un saglabātie protokoli.

| Kvesti | Izsekotā darbība |
| --- | --- |
| 32791 *Let the Hunt Begin!* | Ga’nar eskorta kontrolieris dod 71846 un 71765 pēc abām reālajām pastiprinājumu tikšanās reizēm. [Pārbaude](frostfire-ganar-hunt-2026-12-14.md) |
| 33112 *Ominous Portents* | Starfall gūstekņa vadības secība un piecas lasīšanas noved pie ainas apstiprinājuma un 72907. [Pārbaude](shadowmoon-ominous-portents-2026-12-04.md) |
| 33256 *The Defense of Karabor* | 73772 dod pabeigta ostas aizsardzība, Vorka cīņa un noslēguma ainas apstiprinājums. [Pārbaude](shadowmoon-karabor-scenarios-2026-12-14.md) |
| 33662 *Beatface vs. Boulder* | Beatface ierodas pie privātā akmens un dod 82368 pēc sasitšanas. [Pārbaude](gorgrond-beatface-boulder-2026-12-14.md) |
| 33882 *Just Peachicky* | Sekmīga dzimtā 155123 mijiedarbība izsauc izglābto putnēnu un dod 76922. [Pārbaude](talador-just-peachicky-2026-12-13.md) |
| 34216 *Safe Passage* | Cordana eskorts un spēlētājs ierodas pie Urquan. Saruna dod 72835. [Pārbaude](frostfire-safe-passage-2026-12-14.md) |
| 34447 un 34448 *Kaelynara Sunchaser* | Abām frakcijām 78703 seko īstajam pārvietošanas apstiprinājumam. Pārbaudīta arī kauja, atgriešanās un Doruu atlīdzība. [Pārbaude](talador-jorune-kaelynara-2026-12-14.md) |
| 34879 un 34913 *Dropping In* | Katras īstās katapultas atzīmēšana palielina 80399 skaitītāju vienreiz. Pārbaudīta abu frakciju maģa ierašanās, portāls un atlīdzība. [Pārbaude](talador-gordal-dropping-in-2026-12-14.md) |

Šie desmit statiskās atlases signāli ir izsekoti līdz konkrētai darbībai. Atlasītājs joprojām var tos rādīt, jo avots ir C++ scenārija vai kvesta loģikā. Spēles klienta atkārtotas izspēles paliek norādītas atsevišķajos auditos.

Pēc *Bug Off!* labojuma darba izpildfailā pārbaudītas 17 sasaistīto skriptu virknes un aktuālā `Spell::EffectSummonType` saite putnēna izsaukumam. Šīs desmit gaitas šajā kārtā neizspēlēja no jauna. Atlīdzību pierāda saglabātie servera protokoli, kurus papildina jaunā datu un binārā pārbaude. [Bug Off! izlaidums](krasarang-bug-off-2026-12-16.md)
