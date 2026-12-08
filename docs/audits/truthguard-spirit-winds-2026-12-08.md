# Truthguard vējš Veco karaļu kapenēs

Spēlētājs otrajā posmā redzēja vēja plakni virs tēla, tuvojoties koridoram pa kāpnēm. Salīdzināju 2016. gada ieraksta vēja posma kadrus no 3:42 līdz cīņai ar Windshaper un nākamā posma sākumu. Ierakstā joslas mala pienāk līdz kāpņu apakšai un tēls šķērso vēju virs grīdas. Pārskats balstās uz atlasītiem kadriem un posma aprakstu. [Legion izspēles ieraksts](https://www.youtube.com/watch?v=uxuX1VNonRY&t=222s)

Paladina scenārija 1082 abi oriģinālie vēja avoti (382199 un 382200) izmanto 210880 un AT 6837. Katrs sākotnēji zīmēja pilna koridora efektu. Legion vizuālā komplekta 58494 modeļa un izvietojumu aprēķins rāda, ka liekā kopija beidzas ap 37 jardiem aiz galvenās joslas malas. Kapenes 1495 reljefa mērījumā grīda pie kāpņu apakšas un uz koridora ass ir z −28,978.

Zemākais avots saglabā savu atgrūšanas laukumu, un redzama ir augšējā avota josla. Tās centra augstumu nosaka kapenes grīda. Abas atgrūšanas zonas izmanto sākotnējo vēja virzienu, stiprumu un izmērus. Paladina koridorā kopīgais AT apstrādātājs tagad patur atgrūšanu līdz iziešanai no zonas vai scenārija posma beigām. Hunter scenārija avoti saglabā savus nosacījumus. Pārbaudīta vietējā ģeometrija un gala saites ievades. Abi darba serveri sasniedza gatavību un tika korekti izslēgti. Vēja izskats, precīzā malas saskare ar pakāpienu un spēlētāja kustība vēl jāapstiprina spēlē.

Saglabātais Titanstrike vēja kodola tests izpildīts ar pārnēsājamo MSVC. Atjaunināta testa Hunter posma izvilkšana, kas iepriekš nejauši paņēma arī vēlāk pievienoto Warrior scenārija funkciju. Pārbaudē izpildījās Hunter un Paladin avotu izvēle, Paladin augstuma nodošana, atgrūšana un tās noņemšana, kā arī esošās viesuļvētru pārbaudes. Pēc pārbaudes žurnālos un avāriju mapē nebija jaunu ierakstu.

## Augstums pēc atkārtotās izspēles

Spēlētājs vēl redzēja vēju virs galvas un tā malu apmēram trīs pakāpienus par augstu. Otrajā pārbaudē izsekoti arī paša vizuālā komplekta vertikālie nobīdījumi. Klienta komplektā 58494 kāpņu puses plaknes piestiprinātas ar +1,75 jardu nobīdi. `FelArakkoa_Windwrap_State` plaknes augstums pēc komplekta mēroga tās paceļ vēl par aptuveni 0,09 jardiem. Iepriekšējā korekcija pielīdzināja avotu grīdai, tāpēc šī modeļa nobīde bija saglabājusies.

Koriģētas vienīgi Paladin avota 382200 klientam sūtītās stacionārās koordinātas. Josla nolaista par 1,75 jardiem, un modeļa mala pārbīdīta par 1,5 jardiem gar koridoru uz pirmā pakāpiena savienojumu ar grīdu. No 26972 modeļa un izvietojuma nominālā mala pāriet no y 261,45 uz y 259,97. Vietējā ģeometrijā pie y 260 sākas koridora līdzenā grīda. Abi servera atgrūšanas laukumi saglabā savas izvietojuma koordinātas. Precīzu redzamās malas un caurspīdīgā modeļa atveidi vēl jāpārbauda spēlē.

Pārbaudīts, ka darba izpildfails satur no `Object.cpp` pārkompilēto objektu no faktiskās `game.lib` gala saites ievades. Izvietotā `worldserver.exe` SHA-256 ir `506262FB8839C7A90A0BF8F575A79B4D4E204439516FEBA73FB135C5E39CD721`. Abi darba serveri sasniedza gatavību un tika korekti izslēgti ar kodu 0. Pēc palaišanas nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Aktīvajai klienta pārbaudei atsevišķu automatizētu vēja testu neatkārtoju.

## Kopīga joslas un viesuļu robeža

Atkārtotajā izspēlē spēlētājs vēl redzēja vēju virs tēla, bet viesuļu attēlojumu un pavadoņus redzēja augstāk uz kāpnēm. Paladina instances sākuma izsaukums līdz šim iedarbināja vēju abiem 6383 fāzes avotiem. Iepriekšējais labojums pazemināja vienas joslas klienta koordinātas, kamēr faktiskā atgrūšana vēl izmantoja divas atsevišķas zonas. Kopīgais zonas pārbaudītājs ar 19 jardu noklusējuma rādiusu neaptvēra tās pašas robežas, kuras zīmēja pilna garuma vizuālais komplekts.

Paladina scenārijā pēc Innas un Shae uzvaras tiek iedarbināts viens sākotnējais avots 382200. Tā faktiskā atrašanās vieta un redzamās joslas izcelsme tagad sakrīt. Joslas nominālā mala ir 51,64 jardi no avota un novietota pie trīs sākotnējo viesuļu trajektoriju galapunktiem. Oriģinālo priekšējo plakņu augstumu kompensē visā objekta novietojumā, ieskaitot reālo servera objektu. Atgrūšana izmanto tās pašas joslas koordinātas un kapenes grīdas augstuma robežu. Saglabāts sākotnējais atgrūšanas virziens un stiprums. Hunter un Warrior izmanto savus vēja avotus.

Viesuļa centrs apstājas 3,5 jardus pirms joslas malas, lai tā nominālais uztveršanas rādiuss sasniegtu joslas malu. Scenārijā viesuļa uztveršanas zona pārbauda to pašu koridoru un uzņem tikai spēlētājus. Ja pavadoņa iekāpšana tomēr notiek, tā nākamajā viesuļa atjaunināšanā tiek atcelta. Saglabāta priekšlaicīgas iziešanas un parastā pasažiera atbrīvošana maršruta beigās, kā arī 30 sekunžu robeža nenoslēgtam maršrutam. Pēc visu trīs Windshaper nāves avots izslēdzas. Spēlētāja redzētā ilgstošā pavadoņu griešanās servera datos netika atkārtota, un precīzā zemes vizuālā mala un pavadoņu reakcija vēl jāpārbauda klientā.

Pārkompilēti visi pieci skartie C++ faili. Gala saite izmantoja atjauninātās `game.lib` un `scripts.lib` bibliotēkas, un saites kartē ir jaunās zonas, avota un pasažieru apstrādes funkcijas. Izvietotā `worldserver.exe` SHA-256 ir `3CD57DAD6852FE4799A991999A3D378F61E5BD8806DAC977178689980DF8629D`. Abi darba serveri sasniedza gatavību un tika korekti izslēgti ar kodu 0. Pēc starta nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Saglabātais Titanstrike tests pielāgots pašreizējam kodam. Aktīvās izspēles labojumam to atsevišķi nepalaidu.

Labojuma `daff01f01` pārbaudes saglabātas vietējā `build-extractors/bin/Release/fixed/2026-12-08-truthguard-edge-and-storehouse/` arhīvā kopā ar Storehouse diagnostiku. Salīdzinātas 163 arhivēto failu oriģinālu un kopiju kontrolsummas. Arhīva manifesta SHA-256 ir `D938C647884984D19A3817838DC6BB874327680BB77D64BA76F15A27C3C0899F`. Izdzēsti 15 atjaunojami būves un pārbaudes faili, atbrīvojot 1 511 185 484 baitus. Dzēšanas manifesta SHA-256 ir `95CF81D519D3D87691E8A97E5612198C43C85891E51317567B28A34B91F6F21B`. Darba failu kontrolsummas pēc tīrīšanas sakrita, un pēdējā izvietojuma atkāpšanās kopija ir saglabāta.

## Pazudusī grīdas josla

Spēlētājs apstiprināja atgrūšanu un parādīja, ka viesuļi ir redzami, bet grīdas vēja josla bija pazudusi. Iepriekšējo augstumu noteica pēc trim priekšējo modeļu novietojumu grupām ar +1,75 jardu nobīdi. Komplekta 58494 platās centra un koridora aizmugures plaknes ir piestiprinātas ar +0,50 jardu nobīdi un pie iepriekšējās avota koordinātas atradās ap 1,21 jardu zem grīdas.

Avota augstums tagad ir 0,40 jardu zem izmērītās grīdas. Pēc 26972 modeļa nominālajiem izmēriem platās plaknes atrodas aptuveni 0,18–0,19 jardus virs grīdas. Priekšējo plakņu stiprinājumi saglabā savu lielāko augstuma nobīdi. Joslas novietojums kartes plaknē, atgrūšanas robeža un viesuļu apstāšanās punkts paliek vienādi. Klienta renderējums un redzamās malas augstums vēl jāpārbauda spēlē.

Pārbaudītas abas Release gala saites bibliotēkas un izvietoto failu identitāte. Darba `worldserver.exe` SHA-256 ir `225AC64B9F6B30B45475E1863141189264DA76B251C4B362978A5ECF43EABFCD`. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, diagnostikas brīdinājumiem, kļūdām vai `DBErrors.log` ierakstiem.

Labojuma `dcd2cc6e6` pārbaudes saglabātas vietējā `build-extractors/bin/Release/fixed/2026-12-08-truthguard-floor-visual-and-aethril/` arhīvā. Pārbaudītas 99 arhīva kopiju kontrolsummas. Arhīva manifesta SHA-256 ir `7B796D1E11D5C6AB339848D9367363688C3F65182D55449A14052112E489A5C9`. Izdzēsti 15 atjaunojami būves un pārbaudes faili, atbrīvojot 1 511 203 840 baitus. Dzēšanas manifesta SHA-256 ir `33DFC3DA4EAC4EB3ED810C0BE12E1BEB5B137BB6573E9B0A0C0F27A79803FAD7`. Pārbaudīta darba failu identitāte, un saglabāta iepriekšējās būves atkāpšanās kopija.

## Pirmā pakāpiena mala un grīdas paaugstinājums

Pēc augstuma korekcijas spēlētājs redzēja joslu, viesuļus aiz joslas malas un tumšu ovālu grīdā. Kapenes 1495 sadursmju ģeometrijā pie koridora centra ir pacelta grīdas daļa. Pārbaudītajos punktos šīs daļas augstums sasniedz z −28,737, kamēr platās vēja plaknes iepriekš atradās ap z −28,789. Flīžu šuves spēlētāja attēlā sakrīt ar grīdas daļu, kas visdrīzāk aizsedza vēju.

Pirmā pakāpiena un līdzenās grīdas robeža mērīta desmit šķērsgriezuma punktos ar 0,125 jardu soli. Tā šķērso koridora vidu pie x 4828,64 un y 259,65. Atgrūšana beidzas pie šīs slīpās līnijas. 7.3.5 `Turtle_Zone_Wind` modeļa puse gar katru asi ir 18,78 jardi, un sākotnējam vizuālajam stiprinājumam ir mērogs 0,5. Viesuļa centrs apstājas ap 9,4 jardus no pakāpiena līnijas, izmantojot modeļa nominālo redzamo platumu. Viesuļa tuvuma noteikšana saglabā dabīgo 3,5 jardu rādiusu.

Vēja plakņu centrā uzlikta ap 0,10 jardu atstarpe līdz izmērītajai paaugstinātajai grīdai. Caurspīdīgās tekstūras beigu daļai pielikta 4,5 jardu novietojuma korekcija pēc atkārtotās izspēles attēla. Šī ir aptuvena vizuālā korekcija. Kartes šķērsgriezums nosaka atgrūšanas malu, un faktiskā spēles klienta joslas malas, viesuļu un grīdas atveide vēl jāapstiprina izspēlē.

Izvietotā `worldserver.exe` SHA-256 ir `5CED9421B63CC17FD6B693FE037D2AED18A9169C7B52A5F8F1A1DD86AD9A8015`. Pārbaudītas faktiskās `game.lib` un `scripts.lib` gala saites ievades un izvietoto failu identitāte. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, servera brīdinājumiem, kļūdām vai `DBErrors.log` ierakstiem. Aktīvajai spēlētāja pārbaudei atsevišķu automatizētu vēja testu nepalaidu.

Labojuma `bcbd23722`, kāpņu mērījumu un Aethril izvietojuma pierādījumi saglabāti vietējā `build-extractors/bin/Release/fixed/2026-12-08-truthguard-step-and-aethril-release/` arhīvā. Salīdzinātas 51 arhīva kopiju kontrolsummas. Arhīva manifesta SHA-256 ir `7A57CB193DCF6A206546050ED4149EF4C149EE069C276ED607C419B68D64A025`. Pēc pārbaudes izdzēsti 15 atjaunojami būves un mērījumu faili, atbrīvojot 1 509 276 972 baitus. Dzēšanas manifesta SHA-256 ir `79219623130BF11CC71FA4F6A7E3A22502439F2819BE2D7B0434993780568539`. Darba failu identitāte pēc tīrīšanas sakrita.

## Tumšais laukums paceltās akmens grīdas malā

Pēc spēlētāja pārbaudes vēja mala izskatījās pareizi, bet tālāk koridorā palika mazāks tumšs laukums. Pilnāks 0,25 jardu solī veikts grīdas mērījums atklāja, ka paceltā akmens daļa sasniedz z −28,502. Iepriekšējā zemākā vēja plakne atradās ap z −28,650. Palielināta tikai avota augstuma vērtība par 0,25 jardiem, līdz z −28,978. Zemākā plakne pēc modeļa augstuma un mēroga atrodas aptuveni 0,10 jardus virs augstākā izmērītā akmens punkta. Pirmā pakāpiena robeža un viesuļu maršruts saglabāti. Spēlētājam vēl jāapstiprina, ka paceltā grīda vairs neveido tumšu kontūru.

Izvietotā `worldserver.exe` SHA-256 ir `B403D503A050C435918E55A8AFF1EA8CCA2BA84EAA2DF910B130A8B77C19BBEE`. Pirms veiksmīgā starta tika izlabots kontrolsummas parametrs un atkārtotās pārbaudes izvades ceļš. Abi darba serveri sasniedza gatavību un noslēdzās ar kodu 0 bez jaunām avārijām, servera brīdinājumiem, kļūdām vai `DBErrors.log` ierakstiem.

Labojuma `5d1e9664e` mērījumi un palaišanas diagnostika saglabāti vietējā `build-extractors/bin/Release/fixed/2026-12-08-truthguard-raised-floor/` arhīvā. Salīdzinātas 53 kopiju kontrolsummas, un arhīva manifesta SHA-256 ir `58A5EDB1D6B7FB828E4927BB8D716BA8123E771394A1DB16930CEB66179C26EA`. Pārbaudīti un izdzēsti 15 atjaunojami būves un mērījumu faili, kopā 1 509 276 671 baits. Dzēsto failu manifesta SHA-256 ir `D9E13CA58A7CBA23367680B7B4F2A21216174CDB767408B27631FED2779F4C43`. Darba failu kontrolsummas sakrita pirms un pēc tīrīšanas. Iepriekšējās būves atkāpšanās kopija ir saglabāta.
