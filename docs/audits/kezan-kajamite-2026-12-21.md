# Liberate the Kaja’mite 14124

Foreman Dampwick 34872 piešķir kvesta bumbu 48768. 26972 `ItemEffect` 11100 to saista ar 67682, kuras pirmais efekts piecu jardu rādiusā no mērķētā punkta aktivizē objektus. Otrs efekts un bumbas piecu sekunžu atdzišana ir daļa no sākotnējās burvestības. Projekta dati un vietējais TDB 735.00 apstiprina atradnes 195488, gabala 195492 un saistītā slazda 195493 identitāti. 195492 slēdzene 43 atveras ar 6478 un satur 14124 vajadzīgo priekšmetu 48766.

Iepriekšējā būvē vispārīgais 67682 efekts uzreiz izsauca atradnes lietošanu un pēc tam izpildīja otru aktivizāciju ar kartes skripta komandu. Vienā instrumentētā trāpījumā 63249 izmeta četrus un tad vēl trīs gabalus. Katram gabalam bija uzlikts 30 000 sekunžu mūžs, jo izsaukumā bija padota milisekunžu vērtība. Atsevišķa kontrolpārbaude sasniedza parasto gabala laupījumu un parādīja, ka pēc kvesta atmešanas 48766 paliek somā.

67682 skripts tagad vienreiz apstrādā gatavu sākotnējo atradni. Tas pārbauda īsto somā esošo bumbu, spēlētāja fāzi un konkrēto aktīvā kvesta pieņemšanu. Atradne izmet vienu līdz četrus gabalus ar 30 sekunžu mūžu. Gabalu atvēršana un priekšmetu savākšana izmanto parasto laupījumu ar kvesta nosacījumu. Pēc atmešanas tiek izņemta gan piešķirtā bumba, gan līdz 12 savāktajiem 48766. Termiņš 30 sekundes atbilst agrāk lietotajai 30 000 milisekunžu vērtībai.

Noslēdzošajā servera zondē parastais atradnes klikšķis neizmeta gabalus. Īstā bumba izmeta vienu komplektu, gabals tika savākts ar parasto laupījuma paketi, un atmešana izņēma bumbu un rūdu. Pēc atkārtotas pieņemšanas zonde savāca 12 gabalus un nodeva tos Dampwick. Zonde lietoja sākotnējās atradnes un servera parasto redzamības pārbaudi. Izvēlētie metieni nesasniedza 63253, 63254 un 63256, tāpēc zonde savāca gabalus no citām atradnēm. Kļūdainajos starpmēģinājumos zonde arī pārāk agri mēģināja atvērt vēl nesagatavotu gabalu un vienā iešanas punktā nonāca ārpus laupījuma attāluma. Privātās testa datubāzes ieraksti pēc pārbaudes izņemti.

Darba `worldserver.exe` sasniedza gatavību un pašu palaistais process noslēdzās ar kodu 0. Darba datubāze apstiprināja `2026_12_21_73_kezan_kajamite_bomb.sql` un 67682 skripta saiti. Izpildfaila SHA-256 ir `B87299E7BEA8D048C961D03F1E0C351C6F987863E8303483E19BE4E0189F2D4B`. Galīgajā servera pārbaudē un darba palaišanā nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu.

Izgāja visas 54 kataloga pārbaudes. Jaunais 1.–100. līmeņa katalogs atpazīst darba izpildfailā 14121, 14123 un 14124 atmešanas apstrādi.

261 datne arhivēta `build-extractors/bin/Release/fixed/2026-12-21-kezan-kajamite/`. Arhīva manifesta SHA-256 ir `3375E9E390FBA5889941E5F58F21ACB3A42A963BC2F7AB4E28BA8AC2AD5EF515`. Noņemtas 13 novecojušas būves datnes, kopā 502 207 617 baiti. Dzēsto datņu manifesta SHA-256 ir `10A4B76EFCA0B20B360CC3BA0BA15FD3F4A447136372408BF45A937241884B08`. Saglabāti abi jaunākie atkāpšanās pāri, aktīvie saistīšanas ievadi un iepriekšējais jauktais `DBErrors.log`.

Klientā vēl jāpārbauda faktiskā pieeja atradnēm, tostarp 63253, 63254 un 63256, bumbas mērķēšanas un sprādziena attēlojums, gabalu novietojums dažādos nogāzes stāvos un nodošanas logs.
