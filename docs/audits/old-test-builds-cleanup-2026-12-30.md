# Aizstāto būvju tīrīšana

No četrām 17. decembra Twilight Highlands atkāpšanās mapēm izņemti astoņi aizstāti `worldserver.exe` un `worldserver.map` faili ar 703 637 768 baitiem. Pirms dzēšanas pārbaudīta labojumu esamība `origin/main` komitos `c935d1dc4`, `8f6dbfa3d`, `ceed8fa17` un `0f160a8f8`. [Kirthaven Caravan](kirthaven-caravan-2026-12-17.md) · [Firebeard’s Patrol](firebeards-patrol-2026-12-17.md) · [Following the Young Home](following-the-young-home-2026-12-17.md) · [Skullcrusher the Mountain](skullcrusher-the-mountain-2026-12-17.md)

No divām oktobra pārbaudes mapēm izņemti divi dublēti simbolu faili ar 24 682 496 baitiem. Katram failam saglabāta pēc SHA-256 identiska kopija attiecīgajā diagnostikas arhīvā. Kopā izņemti desmit faili ar 728 320 264 baitiem. C diska izmērītā brīvā vieta pieauga par 728 334 336 baitiem jeb 694,6 MiB. [Artifact Scene Start](artifact-scene-start-2026-10-30.json) · [Fire Boss Health](fire-boss-health-2026-10-30.json)

Pārbaudīti 768 arhīvu faili un manifesti. Pēc tīrīšanas sakrita visu 38 paturēto datņu kontrolsummas, tostarp darba bināriem, konfigurācijai, saitē izmantotajām bibliotēkām, jauktajam `DBErrors.log` un abām jaunākajām atjaunošanas kopijām pirms Wrathion pārlidojuma un Tanaan padomes izvēles. Tīrīšanas laikā serveri un kompilācija nedarbojās. Kanoniskajā `Crashes` mapē bija 0 datņu.

Lokālais dzēšanas saraksts ir `build-extractors/bin/Release/fixed/2026-12-30-retired-twilight-builds/deleted-build-files.csv` ar SHA-256 `D1DE19237785A7848EE578A4558FEF2732AC309B1C9B335C897E456B85626C53`. Tajā pašā mapē glabājas `deleted-duplicate-symbols.csv` ar SHA-256 `322EEA4D0F15755B9BE78F59991D5651434BE1F82E4C917339DB80CBEAFE69AB`.

## Twilight Shores priekšgājēju izvietošana

No sešām aizstātām 17. un 18. decembra atkāpšanās mapēm izņemti 12 izpildfaili un saišu kartes ar 1 059 666 169 baitiem. Pārbaudīta iepriekšējo labojumu esamība `origin/main` un 1 133 arhīva failu un manifestu kontrolsummas. Ieskaitot piecus pabeigtās Twilight Shores pārbaudes failus, pirmajā tīrīšanā noņemti 17 faili ar 1 306 837 159 baitiem. Izmērītā brīvā vieta pieauga par 1 306 349 568 baitiem jeb 1,22 GiB.

Pēc paplašinātās noslēguma pārbaudes atsevišķi izņemti tās trīs atkārtoti uzbūvētie pagaidu faili ar 65 948 732 baitiem. Saglabāti testu avoti, abu jaunāko atkāpšanās būvju kopijas pirms Twilight Shores un Wrathion izmaiņām, faktiskie gala saites ievadi un iepriekšējais jauktais `DBErrors.log`. Tīrīšanas laikā serveri un kompilācija nedarbojās. Kanoniskajā `Crashes` mapē bija 0 datņu. [Twilight Shores audits](twilight-shore-predecessors-2026-12-30.md)

Lokālajā `fixed/2026-12-30-twilight-shore-predecessors` arhīvā `deleted-build-files.csv` SHA-256 ir `817263B400F048DAD2D26A2107D2FEE7C83C658B5453022036F28E5FFCE7B545`. Atkārtotās pārbaudes failu saraksta `deleted-final-probe-files.csv` SHA-256 ir `36CAB77FD19D940EA28B75D1B1462655EA19D5D21D5D5B8E60315A5461690B5C`.
