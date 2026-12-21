# Waltz Right In 14123

Trīs priekšmeti no Slinky Sharpshiv kvesta palika somās pēc atteikšanās, jo uzdevuma datos tie ir mērķi bez atsevišķām `ItemDrop` rindām. Lokālajā datubāzē 48937, 48939 un 48941 ir unikāli šim uzdevumam. Esošais kvesta atmešanas ceļš tagad izņem vienu katra priekšmeta eksemplāru. Darba SQL un trīs objektu 195515, 195516 un 195518 izvietojumi paliek izmantotie servera dati.

Kontrolpārbaudē ar iepriekšējo būvi Slinky piedāvāja kvestu pēc 14120. Villā ieslēdzās maskēšanās 67435, un 6477 atvēra visus trīs objektus ar sākotnējo slēdzeni 93. Parastā laupījuma pakete piešķīra priekšmetus un pabeidza mērķus. Pēc atmešanas priekšmeti palika somā. Pirmais zondes mēģinājums lietoja nepareizo atvēršanas burvestību un pārāk šauri atlasīja nosacījumu tabulu. Otrā kontrolpārbaude lietoja 26972 datos esošo 6477 un beidzās pie atmešanas pārbaudes bez jaunām servera kļūdām.

Ar labojumu atmešana izņēma visus trīs priekšmetus un maskēšanos. Atkārtoti pieņemot kvestu un pēc objektu atjaunošanās savācot priekšmetus, Slinky pieņēma nodošanu un izņēma kvesta priekšmetus. Servera zonde izsauca paredzēto objektu atjaunošanos, lai pārbaudītu atkārtotu savākšanu. Ar darba izpildfailu izgāja 54 kataloga pārbaudes. Katalogs apstiprināja 14123 un iepriekš labotā 14121 atmešanas apstrādi.

Darba `worldserver.exe` sasniedza gatavību un pašu palaistais process noslēdzās ar kodu 0. Galīgajā pārbaudē un darba palaišanā nebija jaunu avāriju, brīdinājumu vai `DBErrors.log` ierakstu. Darba izpildfaila SHA-256 ir `613D14DEB1910A8818A7422793200DCA3A8A853A5D16CF6AE3AED39C6393187E`.

87 datņu diagnostika arhivēta `build-extractors/bin/Release/fixed/2026-12-21-kezan-waltz-right-in/`. Arhīva manifesta SHA-256 ir `35C9CFC5B72AFF5411EBCA9D0B975C818182A37E5AD9AD044DEB27DA89869800`. Tīrīšanā noņemtas 11 datnes jeb 499 899 459 baiti. Dzēsto datņu manifesta SHA-256 ir `6EF7BF9EDD6DEDD3BA1D7121E300A90D04611ACFBBA99994477F4E9372DD376A`. Saglabāti abi jaunākie atkāpšanās pāri un aktīvie saistīšanas ievadi.

Spēles klientā jāpārbauda maskēšanās attēlojums un faktiskā pārvietošanās starp villas objektiem, to rādīšana citiem spēlētājiem un nodošanas logs.
