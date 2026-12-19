# Vashj’ir — atgriešanās pie Erunak un Defending the Rift

## Konstatētais

L’ghorek piedāvāja 26181 un 26182 pirms Hallazeal atlīdzības. Erunak piedāvāja 26193 un 26194 pirms atgriešanās atlīdzības. Abi Erunak novietojumi ar kopīgo 41600 pieņēma otras alas nodošanu. Darba datos Horde uzdevumam bija Legionnaire Nazgrim 44540 nodošanas saite, bet viņš nebija novietots pasaulē. Alliance Captain Taylor 44490 bija pie Abyssal Breach malas un tur paliek.

Vietējā TDB 735.00 un jaunākajā TDB abām frakcijām ir 15 naga uzvaru uzdevums ar 42819 ieskaiti un abu oriģinālo atlīdzību burvestībām 93268 un 93302. TDB 735.00 ir arī 42819 kaujas rinda ar Chain Lightning 79086. Darba uzdevuma apraksts vēl norādīja uz zemūdens laivas notikumu. 2016. gada Horde ierakstā kadru izlasē visā garumā bez skaņas redzama pieņemšana pie Erunak un naga skaitītājs pie Abyssal Breach. 2015. gada ierakstā tādā pašā pārskatā redzamas abas kvestu pārejas, peldējums, cīņas un faktiskā Nazgrim atlīdzība uz klints pie ieejas. Klints rekonstrukcijas koordinātas salīdzinātas ar citas servera realizācijas novietojumu un pārbaudītas pret projekta kartes ģeometriju. [Legion laika video](https://www.youtube.com/watch?v=kwxIuNyFyRU) [Horde nodošanas video](https://www.youtube.com/watch?v=_S1W7NzZ8tA) [Novietojuma atsauce](https://www.emucoach.com/threads/minor-fixes-v14-abyssal-depths.7922/)

## Labojums

- 26181 un 26182 seko 26143 atlīdzībai. Erunak atver abu frakciju aizstāvēšanu pēc attiecīgās atgriešanās atlīdzības. Sākšanas un nodošanas attiecības izmanto sākotnējo Darkbreak Cove Erunak 162595 un Tenebrous Cavern Erunak 162857. Pārējās kopīgā 41600 attiecības saglabā savu parasto apstrādi.
- Atjaunots Legion uzdevuma apraksts un Chain Lightning kaujas rinda. Saglabāta abu sākotnējo Warrior 42818 un Depthseeker 42819 nāvju standarta ieskaite ar kopīgo mērķi 42819.
- Abyssal Breach atjaunots Nazgrim ar vēsturisko frakciju 1595 un spēlētāju uzbrukumu imunitāti. Tiešā pārbaudē šī frakcija mēģināja sākt cīņu ar Alliance uz kopīgās klints. Konkrētajam kvestu devējam pievienots esošais `CIVILIAN` karogs. `Deep Attraction` 25592 saglabā savus trīs Shimmering Expanse saņēmējus 40917, 41636 un 42410.

## Pārbaudes

- `rift-original-alliance-r2` un `rift-original-horde-r2` reproducēja pāragru pieņemšanu un atlīdzību pie nepareizā Erunak. Horde versijā vēl apstiprināja, ka 44540 pasaulē nav novietots. Abas pārbaudes izgāja kā paredzēti pretpiemēri.
- `rift-fixed-alliance-r5` un `rift-fixed-horde-r5` izspēlēja abus pareizos nākamos piedāvājumus pēc atlīdzības, atteikumu pirms atlīdzības un pretējā alā, 15 īstus vienas nāves notikumus ar spēlētāja un peta pēdējiem sitieniem, grupas ieskaiti tikai tuvumā, atteikumu pirms 15 un abas oriģinālās izvēles atlīdzības. Horde testā Nazgrim atrodas zem ūdens, `−1221.27` pie kartes grīdas `−1221.41`, un Horde spēlētājs pie viņa var nodot kvestu. Klāt esošs Alliance spēlētājs neizraisa uzbrukumu un nevar uzbrukt Nazgrim. Taylor vieta palika pie savas grīdas `−1214.64`.
- Kanoniskais `worldserver.exe` sasniedza gatavību un uzdevumam piederošais process korekti beidza darbu ar kodu 0. Pēc regresijām un kanoniskās pārbaudes nebija jaunu vai mainītu avāriju, `DBErrors.log` rindu vai neizskaidrotu servera brīdinājumu. Izolētajai MariaDB beigās statuss 0 un testa tēlu radīto datu atlikums 0. Vēsturiskais jauktais žurnāls saglabāts.
- Izvietotās izpilddatnes SHA256 `215BA8BF5B77484175B0F6299C11F05D6C18F90A98C1993FAED525E934AC55B4`, saites kartes SHA256 `F6B26EAA3B057AA723130A50636C0E170CC85FA5719673B77EA6E9D6B860504B`. Abas aktieru attiecību funkcijas saitē nāk no jaunā `Creature.obj`. SQL `2026_12_19_07_vashjir_abyssal_breach.sql` ir `RELEASED` ar SHA1 `B26F7477AA313285616A380B4443044B66F1EF83`. No darba datiem atkārtoti nolasīti četri priekšnoteikumi, abi mērķi, saņēmēji, trīs agrākā kvesta saites un Chain Lightning rinda.
- Pārbaudītas 250 arhīva datnes `build-extractors/bin/Release/fixed/2026-12-18-vashjir-abyssal-breach`, manifesta SHA256 `50D6426438AE90EDDC099E6847ADB16C7F0017916B2B77A3E1D02E5285D8C54B`. Noņemtas 17 aizstātas būves datnes ar 952 741 972 baitiem. Paturētas pēdējās divas atrites kopijas un pašreizējās saites objekti.

Klientā vēl jāpārbauda L’ghorek noslēguma paziņojums, peldējums līdz klintij, marķieri un 20,000 Leagues Under the Sea sasniegums. Regresija pārbaudīja atlīdzību, kas palaiž esošās 93268 un 93302, un atsevišķi nepiešķīra sasniegumu. Chain Lightning SmartAI rinda ir ielādēta, bet servera regresija nemēra tās atkārtojuma intervālu.
