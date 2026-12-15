# The Kingslayers dunču attēlojums

Lietotāja ekrānattēlā pēc Garona dialoga *The Kingslayers* vietā redzams Beholder. Atklāšanas notikums Stormwind Keep izsauc divus atsevišķus objektus vienā vietā. Radījums 108325 nodrošina attēlojumu, un klikšķināmais objekts 251107 dod priekšmetu.

Darba `creature_template_wdb` 108325 glabā divus modeļus. Klienta 26972 `CreatureDisplayInfo` 39409 izmanto modeļa rindu 4155 un `creature/beholder/beholder.m2`. 70504 izmanto neredzamu pamatmodeli 2206 un `StateSpellVisualKitID` 69403 ar dunču modeļu piesaistēm 325691 un 325692. Servera `ChooseDisplayId` šim parastajam izsaukumam izmanto nejaušu izvēli no abiem modeļiem.

Migrācija 40 attiecas uz vienu precīzi pārbaudītu 108325 rindu un kā vienīgo atstāj jau esošo 70504. Darba datos pārbaudīts viens atbilstošs prezentācijas ieraksts. Objektam 251107 joprojām ir sākotnējā slēdzene 43, `go_the_kingslayers` skripts un viens garantēts 128870 priekšmets. Modeļa labojumam vajadzīga worldserver palaišana, un tas iedarbojas uz jaunizveidoto 108325. Lietotāja aktīvajā izspēlē izmantoti vietējo failu, koda un darba datubāzes lasījumi. Dunču izskats pēc migrācijas vēl jāpārbauda klientā.

Darba worldserver ielādēja 40. migrāciju `C4A8C9A`, sasniedza gatavību un beidza pārbaudi ar kodu 0. Nebija jaunu avāriju, servera brīdinājumu vai ierakstu `DBErrors.log`.

15. decembra atkārtotajā izspēlē spēlētāja ekrānattēlā pirms paņemšanas redzami abi dunči ar izcelto mijiedarbības kontūru. Spēlētājs pēc tam apstiprināja paņemšanas animāciju, mērķa ieskaiti un nokļūšanu Dalaran caur scenārija portālu. [Laupījuma un portāla pārbaude](kingslayers-native-storage-2026-12-14.md#pārbaude-spēles-klientā)
