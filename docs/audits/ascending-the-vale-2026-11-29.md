# Ascending the Vale (25930) un Brood of Seldarria (25931)

Quest POI `266737` norāda uz vulkāna krāteri pie `655,2099`. Legion 26972 `AreaTrigger` 5940 centrā `581.453,2105.390,98.191` ir 80 jardu rādiuss, kas aptver lairu un kartes punktu. Tam darba datos trūka kvesta sasaistes. Sākotnējā ķēdē Gnomecorder krāterī ļauj nodot `25930` un pieņemt `25931`. [Stonetalon spēles ceļveža pieraksts](https://www.wow-pro.com/source-code-stonetalon-mountains-alliance/)

Atjaunota ierašanās ieskaite pie faktiskā 5940 apgabala, ja tajā ienāk dzīvs spēlētājs ar pieņemtu kvestu. Priekšmeta `56221` burvestība `77814` un vietas ierobežojums darbojas pa esošo klienta ceļu. Kvestu atver `25925`, un esošā Gnomecorder nodošana krāterī piedāvā nākamo kvestu. Pie pēdējās nodošanas Malyks paņem raķešu mugursomu.

Native pārbaudē izmantoti sākotnējie ierašanās un Gnomecorder pakešu apstrādātāji. Pārbaudīts priekšnoteikums, atkārtota ierašanās, atmešana, jauna pieņemšana, attālināta nodošana un pieņemšana, piecas oriģinālās `203384` olas ar slēdzeni `99` un `8386`, kā arī pēdējā atlīdzība. Raķetes faktiskā vadība, lidojums un Gnomecorder logu attēlojums jāpārbauda WoW klientā. Zonde novietoja tēlu pie sākotnējā ierašanās apgabala. [Native pārbaude](../../tools/tests/QuestArrivalNative.cpp)

Migrācija `541360721EF67F04F627344E7DD7BD865D3A14A1` ir `RELEASED`. Kanoniskais worldserver `15629334BF45E6DD2C7CCA1F67D5438B07A2C7A35ED587739452051FA0FBE141` sasniedza gatavību un korekti noslēdzās bez jaunām avārijām, `DBErrors` ierakstiem vai brīdinājumiem. Atkārtoti pārbaudīti arī `25621` un `28635` ierašanās ceļi.
