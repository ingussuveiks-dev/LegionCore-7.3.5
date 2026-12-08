# Dark Memento 45392

Atjaunota ķēde pie Death Hunter Moorgoth (100633) un Dark Ranger Velonara (100452) Trueshot Lodge. Mednieks vispirms izrunājas ar Moorgoth, iegūst 13 Black Roses un piedāvā tās Velonara. Pēc atbildes nodošanas Moorgoth Velonara piedāvā oriģinālo kvestu. Nodošana pie Moorgoth atbloķē Dark Ranger's Hood (143663) iegādi. Saglabātas abas sākotnējās preces, cenas, NPC atrašanās vietas un oriģinālie 26972 dialoga teksti. [Kvesta norise](https://warcraft.wiki.gg/wiki/Dark_Memento) · [Moorgoth dialogi](https://warcraft.wiki.gg/wiki/Death_Hunter_Moorgoth) · [Velonara dialogi](https://warcraft.wiki.gg/wiki/Dark_Ranger_Velonara)

Sarunu posmi izmanto trīs jaunus slēptus servera kvesta ierakstus. Pārbaudītās 26972 ainas un burvestības rāda, ka blakus esošie 45393–45396 ieraksti pieder Jewelcrafting un Guardian artefakta ainām. To nozīme saglabāta. Iepriekš kvestu pabeiguši mednieki var atvērt veikalu bez sarunu atkārtošanas.

`Test-QuestObjectLootNative.ps1 -DarkMementoOriginal` apstiprināja, ka trūkst ievada sarunu un sākšanas saites. `-DarkMemento` piemēroja migrāciju divreiz un ar īstajām sarunas, pirkuma, pieņemšanas un nodošanas paketēm pārbaudīja rūķi un asins elfu. Pārbaudīta aizsardzība pret nepiedāvātu sarunas soli, 12 rožu atteikums, divu rožu zaudēšana pirms apstiprinājuma, atkārtots mēģinājums, 13 rožu patēriņš tieši vienreiz, kapuces iegāde tikai pēc kvesta atlīdzības un iepriekš pabeigta kvesta veikala pieejamība. Testa pasaulē abi sākotnējie NPC bija redzami bez papildu fāzes.

Pirmais izolētais tests reģistrēja Walking in Shadows skriptus bez to datu ierakstiem. Dark Memento tagad ir savs reģistrācijas izsaukums. Atkārtotajās pārbaudēs nebija jaunu servera kļūdu, brīdinājumu vai avāriju. Linkotajā būvē un kanoniskajā PE pārbaudīta Dark Memento reģistrācija un rožu nodošanas izsaukumi, kā arī atkārtoti pārbaudītas tirgotāju, Walking in Shadows un Wisp sasaistes.

Darba MySQL reģistrēja `2026_12_08_22_dark_memento.sql` kā `RELEASED` ar SHA-1 `EE1C5818D988D952E3B7139C9EB433D4E242C982`. Kanoniskās `worldserver.exe` SHA-256 ir `297D367C1324AD066B5DF5D34382D41CEDAB0DE0C98665065CF4F9B0B51AD822`. Abi spēles serveri palika izslēgti saskaņā ar lietotāja norādījumu. Sarunu attēlojums un faktiskā spēle klientā paliek atsevišķa pārbaude.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-08-dark-memento/` ir 195 pārbaudīti diagnostikas faili. Manifesta SHA-256 ir `350A11F6B06B97CEEDC917AB654CC8BC8FD9E03CB106BB794FEA1D2665EE08B2`. Iztīrītas trīs testa rozes, deviņi izolēti kvesta atlīdzību ieraksti un pārģenerējami faili 1 815 664 368 baitu apjomā. Iepriekšējās būves atrites kopija saglabāta.

## Pilnā starta pārbaude

Slēptajiem soļiem 60093, 60094 un 60095 sākotnēji bija nulles rasu maska. `LoadQuests` to uzskatīja par nederīgu un ielādes laikā pārlika uz visu rasu vērtību. Migrācija 33 ieraksta šo pašu vērtību pašos datos. Moorgoth un Velonara sarunu un klases nosacījumi saglabā līdzšinējo pieeju. Izolētā pārbaude apstiprināja atkārtotu migrācijas piemērošanu un jau derīgas ierobežotas maskas saglabāšanu. Pilnā darba servera startā visi trīs ieraksti ielādējās bez kļūdām.
