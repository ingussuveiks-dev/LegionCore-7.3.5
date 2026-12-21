# Watch Your Step Arcane Pinnacle kāpiens

*Watch Your Step* (14296) darba datos seši Energy Conduit izmanto 68666, kas ar Legion 26972 dzimto burvestību pievieno līdz sešiem 68613 lādiņiem. Divpadsmit Latent Energy izvietojumi turpretī izmantoja citu burvestības ID 329607. Abās vietējās TrinityCore datu versijās šai veidnei ir 68584, kas izsauc dzimto lēcienu 68583. Servera sākotnējā pārbaudē pirmais laukums tēlu neuzsvieda, bet virsotnes piecu sekunžu SmartAI rinda izpildīja uzdevumu ar vienu lādiņu.

Atjaunota 68584/68583 ķēde divpadsmit esošajiem laukumiem. Vietējie portālu un lēcienu dati nesaturēja 68583 mērķu maršrutu. Drošie piezemēšanās punkti rekonstruēti pēc esošo paliktņu, vadītāju un vadu izvietojuma un 26972 reljefa. To novietojumā atstāta vieta pieiešanai pie vada un nākamā laukuma. Pie zemākā atgriešanās laukuma mērķis ir sākuma vadītāja platforma. Divi augšējie laukumi ved pie pēdējā vada no atšķirīgām pusēm. [Arcane Pinnacle maršruta apraksts](https://warcraft.wiki.gg/wiki/Arcane_Pinnacle)

Virsotnes Xylem 36361/146770234 ieskaita sākotnējo 35171 mērķi, kad attiecīgais dalībnieks ir tuvumā ar sešiem faktiskajiem lādiņiem. Saglabāta dzimtā 68613 atkārtota piemērošana un uzdevuma atlīdzības izvēle. [Watch Your Step apraksts un datētas izspēles piezīmes](https://www.wowhead.com/cata/quest=14296/watch-your-step)

## Servera pārbaudes

- `NativeAzsharaArcanePinnacle.cpp` pārbauda faktiskās pasaules rindas izolētā testa sesijā. Salīdzinājumā sākotnējais kvestu kods piešķīra 35171 ar vienu lādiņu. Kandidātā pārbaudīti visu divpadsmit novietoto laukumu reālie spēles dzinēja lēcieni, seguma sasniegšana, sešu vadu dzimtās burvestības un virsotnes uzdevuma ieskaite. Pāriešanu kājām starp platformas punktiem zonde sagatavo tieši servera pozīcijā.
- Agrīnajā pārbaudē testam trūka ar esošo Azshara fāzi saistītā 24467 uzdevuma ieraksta. Atgriešanās laukuma pārbaudē zonde sākumā novietoja tēlu zem aktivācijas zonas un objekta atjaunošanu izsauca par agru. Atlīdzība darba datos nāk no 1829 pakotnes. Zonde izvēlējās īsto piedāvāto priekšmetu, izmantojot pakotnes rezerves sarakstu, un pārbaudīja atlīdzību un 68613 noņemšanu.
- Pēc izvietošanas darba worldserver sasniedza gatavību un noslēdzās ar kodu 0. Zonde atkārtoja kāpienu ar izvietotajām pasaules rindām. Pēc abām pārbaudēm nebija jaunu servera brīdinājumu, kļūdu, avāriju vai DBErrors ierakstu. Darba EXE SHA-256 ir `D6E5905CCAB0B413D83B39677C4860A00F16E49EC8FA800FDA258532FC9DAAC2`. Migrācijas 99h `RELEASED` SHA-1 ir `EF31B90FA7A15E3C55405274EF02997DE010284C`.
- `build-extractors/bin/Release/fixed/2026-12-21-azshara-pinnacle/` glabā 218 pārbaudītas diagnostikas kopijas. Manifesta SHA-256 ir `02A82F56F807E0D3674581515352AFC9CB62AA079617AC2F20B63B18F4311113`. Izdzēsti septiņi lieki būvju faili ar kopējo apjomu 426 851 655 baiti. Pārbaudītas divas jaunākās atjaunošanas kopijas, Release faili un saglabātais jauktais DBErrors žurnāls.

## Spēles klients un atlikušās saites

Spēles klientā jāpārbauda rekonstruētā maršruta redzamība, pieeja starp platformām un atkārtota kāpšana pēc kritiena. Jāizseko arī Arcane Detonation draudi un atsevišķais *Xylem's Asylum* portāls. Darba datos *Xylem's Retreat* veidnei 201606 ir dzimtā 69953, bet nebija darba izvietojuma, galamērķa rindas vai 69952 atvēršanas piesaistes.
