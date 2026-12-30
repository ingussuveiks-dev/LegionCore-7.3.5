# Aizstāto būvju tīrīšana

No četrām 17. decembra Twilight Highlands atkāpšanās mapēm izņemti astoņi aizstāti `worldserver.exe` un `worldserver.map` faili ar 703 637 768 baitiem. Pirms dzēšanas pārbaudīta labojumu esamība `origin/main` komitos `c935d1dc4`, `8f6dbfa3d`, `ceed8fa17` un `0f160a8f8`. [Kirthaven Caravan](kirthaven-caravan-2026-12-17.md) · [Firebeard’s Patrol](firebeards-patrol-2026-12-17.md) · [Following the Young Home](following-the-young-home-2026-12-17.md) · [Skullcrusher the Mountain](skullcrusher-the-mountain-2026-12-17.md)

No divām oktobra pārbaudes mapēm izņemti divi dublēti simbolu faili ar 24 682 496 baitiem. Katram failam saglabāta pēc SHA-256 identiska kopija attiecīgajā diagnostikas arhīvā. Kopā izņemti desmit faili ar 728 320 264 baitiem. C diska izmērītā brīvā vieta pieauga par 728 334 336 baitiem jeb 694,6 MiB. [Artifact Scene Start](artifact-scene-start-2026-10-30.json) · [Fire Boss Health](fire-boss-health-2026-10-30.json)

Pārbaudīti 768 arhīvu faili un manifesti. Pēc tīrīšanas sakrita visu 38 paturēto datņu kontrolsummas, tostarp darba bināriem, konfigurācijai, saitē izmantotajām bibliotēkām, jauktajam `DBErrors.log` un abām jaunākajām atjaunošanas kopijām pirms Wrathion pārlidojuma un Tanaan padomes izvēles. Tīrīšanas laikā serveri un kompilācija nedarbojās. Kanoniskajā `Crashes` mapē bija 0 datņu.

Lokālais dzēšanas saraksts ir `build-extractors/bin/Release/fixed/2026-12-30-retired-twilight-builds/deleted-build-files.csv` ar SHA-256 `D1DE19237785A7848EE578A4558FEF2732AC309B1C9B335C897E456B85626C53`. Tajā pašā mapē glabājas `deleted-duplicate-symbols.csv` ar SHA-256 `322EEA4D0F15755B9BE78F59991D5651434BE1F82E4C917339DB80CBEAFE69AB`.
