# Halls of Reflection 24802 un 24500

## Labojums

- 24802 un 24500 izmanto vienu instances bēgšanas skriptu. Sarunā ar Sylvanas vai Jaina skripts izsauca vietējās ieskaites burvestības 71536, 71538 un 71352 ar nulles mērķi. Šis kodols šādu izsaukumu noraidīja ar `SPELL_FAILED_ERROR`. Izsaukums uz pašu skripta aktieri saglabā 7.3.5 apgabala mērķēšanu, native grupas ieskaiti un parasto kvesta žurnāla un atlīdzības pārbaudi.
- Vecais skripts samazināja vadītāja veselību līdz 252 000 un bēgšanas laikā uzturēja Lich King parasto tuvcīņu. Parastā režīma pārbaudē katrs novērotais Lich King sitiens atņēma ap 1,3 miljoniem veselības. Pat tūlītēji uzvarot visus tajā brīdī pieejamos pretiniekus, vadītājs gāja bojā ceļā uz pēdējo sienu. Tagad vadītājam paliek instances sagatavotā veselība un Lich King turpina skriptēto pakaļdzīšanos, Remorseless Winter un pretinieku izsaukšanu. Pretinieki joprojām var nogalināt vadītāju un pārtraukt bēgšanu.
- Vecais skaitītājs pavirzīja maršrutu, tiklīdz nomira pēdējais tobrīd reģistrētais pretinieks. `Raise Dead` vēl varēja turpināt izsaukt pretiniekus, un sāka jaukties sienu viļņi. Katrai sienai pārbauda vadītāja ierašanos pie aizvērtās sienas, skriptēto izsaukumu beigas un konkrētā Lich King izsaukto pretinieku nāvi. Pretinieks aiz grupas tagad sāk vajāt īsto vadītāju arī tad, ja pirms tam vēl nav izveidojies spēlētāju draudu saraksts.
- Sākotnējais instances apgabala trigeris joprojām prasa Frostworn General uzvaru. Pēc neveiksmīgas bēgšanas šī trigera atkārtota aktivizēšana izveido jaunu mēģinājumu. No saglabātas pabeigtas instances atjauno attiecīgās frakcijas kvesta saņēmēju, saglabājot atsevišķu spēlētāja objektīvu un atlīdzības pārbaudi.

## Servera pārbaude

`Test-QuestObjectLootNative.ps1 -HallsOfReflectionQuest` ar izolētu datubāzi pārbaudīja abus kvestus Normal un Heroic režīmā. Visi četri varianti izmantoja oriģinālo Pit of Saron kvesta devēju, Frostworn General nāvi, apgabala trigera un sarunas paketes, četru sienu secību un 34 skripta izsauktu pretinieku nāves katrā mēģinājumā. Pēdējos sitienus pārmaiņus veica spēlētājs un viņa pets. Abi grupas dalībnieki saņēma katru objektīvu vienu reizi. Viens nodeva kvestu uzreiz, otrs pēc instances saglabātā stāvokļa ielādes.

Regresijā pārbaudīta arī ieeja pirms General nāves, iziešanas trigera pakete, atkārtota sarunas pakete, kvesta pamešana un atkārtota pieņemšana. Horde Normal pārbaudē nāvējošs trāpījums vadītājam iedarbināja parasto instances neveiksmi, un nākamajā ieejā bija iespējams izpildīt bēgšanu ar jauniem aktieriem.

Sākotnējie pretpiemēri ir saglabāti. Divi starppārbaudes izņēmumi bija testa infrastruktūrā. Vienā spēlētājs atsaucās uz jau iznīcinātu testa instanci, otrā nepareizais pamata kartes tips ielādēja instances NPC. Izolētās MariaDB brīdinājumi par pārtrauktiem savienojumiem precīzi sakrita ar šiem diviem izņēmumiem. Pēdējā visu četru variantu pārbaude beidzās ar izejas kodu 0, tukšu stderr un bez jaunām avārijām, DB kļūdām vai servera brīdinājumiem.

Sākotnējais tests sāka Halls of Reflection daļu pie Frostworn General. Turpinājuma pārbaude aptvēra arī ievadu, Falric un Marwyn viļņus un pāreju uz General. [Halls of Reflection pilnās servera ķēdes audits](halls-of-reflection-gauntlet-2026-12-03.md)

## Release un diagnostika

Release saistīšanas komanda izmantoja `build-extractors/src/server/scripts/Release/scripts.lib`. Saistīšanas karte un binārā koda pārbaude apstiprināja abu Halls skriptu objektus, kvesta burvestību ID un sienu taimautu izvietotajā `worldserver.exe`. Izvietotā faila SHA-256 ir `FCDDBBE88ED24DA0AE905DD8A0394185D9C5BA0AA014BD3F9436DB47D6F79896`.

Kanoniskais serveris palaidās līdz `ready` un beidza darbu pēc parastās apturēšanas komandas ar izejas kodu 0. Pēc palaišanas pārbaudes `Crashes` bija tukša un žurnālos nebija jaunu servera brīdinājumu vai DB kļūdu. Vēsturiskais jauktais `DBErrors.log` saglabāts ar tā sākotnējo SHA-256.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-03-halls-of-reflection-quest` saglabāti abu pārbaužu rezultāti, sākotnējo kļūdu un testa izņēmumu žurnāli, 235 pārbaudītas SHA-256 kontrolsummas un tīrīšanas saraksts. Pagaidu testa izvades un būvējumi atbrīvoja 6 150 874 231 baitu. Iepriekšējā kanoniskā izpildfaila un saistīšanas kartes atkopšanas kopija palika darba mapē.
