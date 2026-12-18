# Do a Barrel Roll! (30991)

## Servera izmaiņas

- Lao-Chin uz mūra patur savu iepriekšējo kvestu. Atsevišķs tā paša NPC ieraksts pie Suna esošās nolaišanās vietas pieņem **Lao-Chin’s Gambit**, piedāvā un pieņem **Do a Barrel Roll!**, un pēc atlīdzības atver **Finish This!**.
- Atjaunota interaktīvā muca ar esošo `116913` izsaukumu, 7.3.5 transportlīdzekli `60552` un vadītāja sēdekli `11031`. Braucējam vajag aktīvu kvestu un pieeju īstajai mucai. Braucošo mucu redz tās vadītājs. Izkāpšanas pieprasījums ievēro sākotnējo sēdekļa ierobežojumu.
- Aizdedzināšanas burvestība `120842` iedarbina trīs sekunžu degli. Pēc tā beigām `120843` trāpa dzīvajiem Osul Invader un Osul Treelauncher 20 jardu rādiusā. Ieskaite seko īstai nāvei. Vadītājs atgriežas pie Lao-Chin pēc sprādziena. Ja vadība zūd vai kvestu atmet agrāk, muca tiek novākta. Atliktā kvestu ieskaite pārbauda tās pašas pieņemšanas reizes statusu un saglabā grupas ieskaiti tuvumā.

## Avoti un robežas

- 7.3.5 datubāze apstiprina 50 mērķus `60455`, četrus `60483`, atlīdzību `88531` un Suna atgriešanās koordinātas. Klienta tabulas apstiprina mucas vadību, degli un sprādziena rādiusu. SkyFire 5.4.8 atsauce apstiprina NPC identitātes un aizdedzināšanas burvestību. Četru metēju izvietojumu atjaunoju pie esošajām Osul grupām, izmantojot vietējo reljefu un kvesta kartes norādes.
- Video pārskatīju atsevišķus kadrus no kvesta pieņemšanas līdz pēdējam braucienam. Kadros redzama mucas paņemšana, kustība, liesmas un atkārtota atgriešanās sākumpunktā. Nodošana un precīzās četru metēju sākotnējās koordinātas vēl jāpārbauda spēles klientā. [Spēles video](https://www.youtube.com/watch?v=CSlxdkXLpc8) · [Kun-Lai maršruts](https://www.wow-pro.com/source-code-kun-lai-summit-neutral/)

## Pārbaudes un uzlikšana

- Izolētā servera koda pārbaudes `barrel-roll-native-11`, `-12` un `-13` apstiprināja abu frakciju gaitu līdz 50 dzīvu Osul Invader un četru Treelauncher sakāvei, **Lao Chin’s Last Mug** saņemšanai un **Finish This!** pieņemšanai. Izpildītas faktiskās mijiedarbības, kustības, burvestību un kvesta atlīdzības paketes. Pārbaudīta atmešana un atkārtota pieņemšana, aizdegšanās bez priekšlaicīgas atlīdzības, īstais izlādēšanās brīdis, nepareizais nodošanas NPC, pet pēdējais sitiens, grupas dalībnieks tuvumā un apkārtējais spēlētājs. Vecas pieņemšanas ieskaite pēc atmešanas neparādījās jaunajā mēģinājumā.
- Agrākās pārbaudes atklāja izolēto datu ielādes kļūdas, nederīgu uguns auras pārbaudes piesaisti, transportlīdzekļa AI maiņu pēc iekāpšanas, privātā objekta mērķu ierobežojumu un metējiem nepiemērotu bruņu aprēķinu no pirmā līmeņa mucas. Pēdējās trīs pārbaudes beidzās bez jauniem servera brīdinājumiem, kļūdām vai avāriju ziņojumiem.
- Darba `worldserver.exe` SHA-256 ir `DB917C15635FB546419F5694D467ECB8B6A4CAA9D8EEA9803BE16CB94FF5C960`. Datubāzes atjauninājums `2026_12_18_05_do_a_barrel_roll.sql` reģistrēts kā `RELEASED` ar SHA-1 `ECA2923E6E30A34B5F552C38F9656B2DBF8918C1`. Darba servera pārbaudes process sasniedza gatavību un aizvērās ar statusu 0. `Crashes` bija tukša. Iepriekšējās 15 804 baitu jauktā `DBErrors.log` vēstures beigās jauni ieraksti nepievienojās.
- Vietējā `fixed/2026-12-18-barrel-roll/diagnostics` mapē arhivēti 295 pārbaudes faili. Manifesta SHA-256 ir `B917A14A77886723C6EBCB23F26E3E584B2469C43F203E2E84772E7D5234FFE3`. Desmit pagaidu būves faili atbrīvoja 569 090 634 baitus. Četru iepriekšējo pārbaudīto izlaidumu astoņi dublikāti atbrīvoja vēl 706 595 485 baitus. Paturētas divas jaunākās atjaunošanas kopijas, iepriekšējie SQL ieraksti un diagnostika. Dublikātu dzēšanas manifesta SHA-256 ir `095BF5F7FA671B94578230DF346E8A8D68C70D19F9FFFF276153548906EE286C`.
