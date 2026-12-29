# Strange Tools un pirmais transportkuģis Ship Shape

Alliance pēc *Shipbuilding* (`39054`) jānodod *Strange Tools* (`39276`). Servera tests pārbaudīja atteikumu pirms iepriekšējās atlīdzības, pēc tam pieņēma kvestu pie Lunarfall Solog Roark (`94429`) un nodeva to Yanas Seastrike (`95002`). Yanas piedāvāja *Ship Shape* (`39055`) pēc apmeklējuma nodošanas. Horde Solog Roark piedāvāja *Ship Shape* (`39242`) pēc *Shipbuilding* (`39241`). Abi maršruti sākās ar iepriekš pārbaudītu apmaksātu kuģubūvētavu un attiecīgā *Shipbuilding* atlīdzības atzīmi.

Testā izmantota kuģubūvētāja dialoga izvēle un parastais pasūtījuma pieprasījums. Pasūtījums `222` izmanto rindu `109` un 60 sekunžu būves laiku. Tests aptvēra pieprasījumu pirms kvesta atvēršanas, nulles daudzumu, atkārtotu pasūtījumu, priekšlaicīgu paņemšanu un otra spēlētāja mēģinājumu paņemt privāto kuģi `243699`. Pēc kvesta atmešanas un atkārtotas pieņemšanas iesāktais pasūtījums saglabājās, un serveris izveidoja jaunajam mēģinājumam piesaistītu kuģa objektu.

Izolētajā datubāzē būves laikā bija pa vienam pasūtījumam ar 60 sekunžu termiņu. Pēc laika beigām katrs īpašnieks saņēma vienu *The Hungry Riverbeast* (`529`), un pabeigtie pasūtījumi no rindas pazuda. Testā pēc paņemšanas vēlreiz atmeta un pieņēma kvestu, atjaunoja ieskaiti no saglabātā kuģa un nodeva kvestu. Datubāzē apstiprināti divi kuģi, divi saņemšanas ieraksti un abu *Ship Shape* variantu atlīdzības. Abi apmeklētāji palika bez kuģa. Privātās datubāzes testa dati izņemti.

Sākotnējā testa ielādē trūka divu vēlāk lietotu kvestu veidņu jau ielasītajām nodošanas saitēm. Pēc to pievienošanas avārijas adrese norādīja uz `SpellMgr::GetSpellProcEvent`, kura tabula šajā testa režīmā vēl nebija inicializēta. Tests tagad ielādē burvestību aktivizēšanās datus arī pirmā transporta pārbaudē. Agrāko testa procesu pārtraukumi radīja savienojuma brīdinājumus tikai izolētajā MariaDB instancē.

Darba servera kodam un datiem labojums nebija vajadzīgs. Spēles klientā vēl jāpārbauda pasūtījuma logs, kuģa attēlojums un saņemšanas aina. Nākamā *The Invasion of Tanaan* secība ir atsevišķs audita gadījums.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Noslēdzošajā testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-ship-shape-recheck` pārbaudītas 136 datnes, ieskaitot divu agrāko mēģinājumu diagnostiku. Saraksta `diagnostics-manifest.csv` SHA-256 ir `02CD875E3C43F0DCDE47ECF70CA74E8D6F446220E64459D83B5687F2AD704739`. Izdzēsti trīs lieki testa būves faili, kopā 66 865 068 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `56AB2EFBF3612F58F2EA1E77E506B7020CBDC8736E5099AE25FBB8CDB5E0DC54`.
