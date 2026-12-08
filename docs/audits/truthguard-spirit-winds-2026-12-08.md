# Truthguard vējš Veco karaļu kapenēs

Spēlētājs otrajā posmā redzēja vēja plakni virs tēla, tuvojoties koridoram pa kāpnēm. Salīdzināju 2016. gada ieraksta vēja posma kadrus no 3:42 līdz cīņai ar Windshaper un nākamā posma sākumu. Ierakstā joslas mala pienāk līdz kāpņu apakšai un tēls šķērso vēju virs grīdas. Pārskats balstās uz atlasītiem kadriem un posma aprakstu. [Legion izspēles ieraksts](https://www.youtube.com/watch?v=uxuX1VNonRY&t=222s)

Paladina scenārija 1082 abi oriģinālie vēja avoti (382199 un 382200) izmanto 210880 un AT 6837. Katrs sākotnēji zīmēja pilna koridora efektu. Legion vizuālā komplekta 58494 modeļa un izvietojumu aprēķins rāda, ka liekā kopija beidzas ap 37 jardiem aiz galvenās joslas malas. Kapenes 1495 reljefa mērījumā grīda pie kāpņu apakšas un uz koridora ass ir z −28,978.

Zemākais avots saglabā savu atgrūšanas laukumu, un redzama ir augšējā avota josla. Tās centra augstumu nosaka kapenes grīda. Abas atgrūšanas zonas izmanto sākotnējo vēja virzienu, stiprumu un izmērus. Paladina koridorā kopīgais AT apstrādātājs tagad patur atgrūšanu līdz iziešanai no zonas vai scenārija posma beigām. Hunter scenārija avoti saglabā savus nosacījumus. Pārbaudīta vietējā ģeometrija un gala saites ievades. Abi darba serveri sasniedza gatavību un tika korekti izslēgti. Vēja izskats, precīzā malas saskare ar pakāpienu un spēlētāja kustība vēl jāapstiprina spēlē.

Saglabātais Titanstrike vēja kodola tests izpildīts ar pārnēsājamo MSVC. Atjaunināta testa Hunter posma izvilkšana, kas iepriekš nejauši paņēma arī vēlāk pievienoto Warrior scenārija funkciju. Pārbaudē izpildījās Hunter un Paladin avotu izvēle, Paladin augstuma nodošana, atgrūšana un tās noņemšana, kā arī esošās viesuļvētru pārbaudes. Pēc pārbaudes žurnālos un avāriju mapē nebija jaunu ierakstu.

## Augstums pēc atkārtotās izspēles

Spēlētājs vēl redzēja vēju virs galvas un tā malu apmēram trīs pakāpienus par augstu. Otrajā pārbaudē izsekoti arī paša vizuālā komplekta vertikālie nobīdījumi. Klienta komplektā 58494 kāpņu puses plaknes piestiprinātas ar +1,75 jardu nobīdi. `FelArakkoa_Windwrap_State` plaknes augstums pēc komplekta mēroga tās paceļ vēl par aptuveni 0,09 jardiem. Iepriekšējā korekcija pielīdzināja avotu grīdai, tāpēc šī modeļa nobīde bija saglabājusies.

Koriģētas vienīgi Paladin avota 382200 klientam sūtītās stacionārās koordinātas. Josla nolaista par 1,75 jardiem, un modeļa mala pārbīdīta par 1,5 jardiem gar koridoru uz pirmā pakāpiena savienojumu ar grīdu. No 26972 modeļa un izvietojuma nominālā mala pāriet no y 261,45 uz y 259,97. Vietējā ģeometrijā pie y 260 sākas koridora līdzenā grīda. Abi servera atgrūšanas laukumi saglabā savas izvietojuma koordinātas. Precīzu redzamās malas un caurspīdīgā modeļa atveidi vēl jāpārbauda spēlē.

Pārbaudīts, ka darba izpildfails satur no `Object.cpp` pārkompilēto objektu no faktiskās `game.lib` gala saites ievades. Izvietotā `worldserver.exe` SHA-256 ir `506262FB8839C7A90A0BF8F575A79B4D4E204439516FEBA73FB135C5E39CD721`. Abi darba serveri sasniedza gatavību un tika korekti izslēgti ar kodu 0. Pēc palaišanas nebija jaunu servera brīdinājumu, kļūdu, avāriju vai `DBErrors.log` ierakstu. Aktīvajai klienta pārbaudei atsevišķu automatizētu vēja testu neatkārtoju.
