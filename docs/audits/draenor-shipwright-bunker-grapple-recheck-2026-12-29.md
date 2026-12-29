# Hook, Line, and... Sink Him! lēciens uz Knara bunkuru

Darba datubāzē Alliance `38256` un Horde `38572` izmanto vienu Blackrock Grapple objektu `241130` ar izvietojumu `25145620` Iron Docks. Objekts saglabā slēdzeni `1852` un virves palaišanas burvestību `182725`. Virves aktieris `92109` palaiž sākotnējo lēcienu `182745` uz kartes `1116` punktu `(8686.55, 918.945, 55.1945)`. Servera tests sākās pie katras frakcijas Roarka pēc atlīdzības atzīmes par *The Train Gang*. Izolētajai datubāzei lietoja to pašu āķa skripta piesaisti, kas nolasīta darba datubāzē.

Alliance pārbaudīta ar objekta lietošanas pieprasījumu, Horde ar lietošanas apstiprinājuma pieprasījumu. Abiem lēciens sākās ar ieskaiti `0` un pēc piezemēšanās mērķī `92112` bija tieši viena ieskaite. Lietošana ārpus darbības attāluma un apmeklētājam bez kvesta neizveidoja virvi. Blakus esošais apmeklētājs īpašnieka virvi neredzēja, un atkārtota nospiešana neveidoja otru virvi.

Abām frakcijām tika pārtraukts jau sācies servera lēciens. Ieskaites nebija, virves aktieris pazuda un kvestu varēja turpināt ar jaunu lēcienu. Alliance pārbaudē kvesta atmešana pirms lēciena atcēla veco virvi, un pēc atkārtotas pieņemšanas tā vairs nepārvietoja spēlētāju un nepiešķīra ieskaiti. Abas frakcijas ieguva Knara plānus `123867`, nodeva tos augšējā doka Roarkam `11039627` un pieņēma *Nothing Remains*. Alliance pēdējo sitienu izdarīja spēlētājs, Horde to izdarīja pets. Izolētajā datubāzē izņemtas četras testa atlīdzības rindas.

Darba servera kodam un datiem labojums nebija vajadzīgs. Virves attēlojums, kamera un tuvošanās āķim bez mijiedarbības pieprasījuma vēl jāpārbauda spēles klientā.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Pārbaudē un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-bunker-grapple` pārbaudītas 58 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `A7B0C92C6DFAB02BA04C7A5F93B404B49FA6224F66140CC74A5F731253F3F815`. Izdzēsti trīs lieki testa būves faili, kopā 66 362 752 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `4A8876AD30B05D7F3A12FC99D0F30456B4812254647B773E24D03DB3BE35C4AF`. Saglabātas abas jaunākās atkāpšanās versijas.
