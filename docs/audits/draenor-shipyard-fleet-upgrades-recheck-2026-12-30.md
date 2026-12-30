# Upgrading the Fleet un Naval Domination

| Frakcija | Blokādes kvests | *Upgrading the Fleet* | *Naval Domination* | Būvdarbu vadītājs |
| --- | --- | --- | --- | --- |
| Alliance | `39665` | `39067` | `39068` | Merreck Vonder `93822` |
| Horde | `39676` | `39245` | `39246` | Rolosh Wavechaser `94789` |

Darba servera datubāzē pārbaudītas piedāvājuma un nodošanas saites, priekšnoteikumi, mērķi, maksas un abu rasējumu atlīdzības. Migrācija `2026_12_20_25_shipyard_fleet_upgrades.sql` ir `RELEASED` ar SHA-1 `B718B32D9A5481F78990BED75957423E7D7F4E0B`.

Izolētie testi sāka ar 1. līmeņa kuģubūvētavu. Pēc sākotnējā atteikuma tests pievienoja iepriekšējā kvesta atlīdzības ierakstu, un būvdarbu vadītājs piedāvāja tikai pirmo uzlabojumu. Otrais piedāvājums parādījās pēc 2. līmeņa iegādes. Katrai frakcijai uzvaras tika nopelnītas ar parastajiem misijas starta, pabeigšanas un atlīdzības pieprasījumiem. Pārbaudīja priekšlaicīgas pabeigšanas noraidīšanu, pēc tam izolētajā testā pārbīdīja misijas sākuma laiku līdz termiņam. Sākuma nauda, resursi un kuģi bija testa dati.

Pie 14 jūras uzvarām un 24 *Treasure* misiju uzvarām attiecīgie kvesti palika nepabeigti. Sauszemes misijas paziņojums nepalielināja jūras skaitītāju, un parastās jūras uzvaras nepalielināja *Treasure* skaitītāju. Atkārtots pabeigšanas pieprasījums vai misijas atlīdzības izņemšana papildu uzvaru nepiešķīra. Pēc kvestu atmešanas un atkārtotas pieņemšanas abām frakcijām atjaunojās nopelnītās 15 un 25 uzvaras.

2. līmenis maksāja 1 000 zelta un 1 000 *Garrison Resources*, deva vienu *Submarine* rasējumu un palielināja floti no 6 līdz 8 kuģu vietām. 3. līmenis maksāja 2 500 zelta un 2 500 *Garrison Resources*, deva vienu *Carrier* rasējumu un palielināja floti līdz 10 vietām. Viena resursa iztrūkums apturēja 3. līmeņa iegādi. Atkārtoti prasot atlīdzību, maksa vairs netika atskaitīta. Abas kuģubūvētavas ar ēku `207`, skaitītājiem 15 un 25, saglabātajiem kuģiem un visām četrām kvesta atlīdzībām apstiprinātas izolētajā datubāzē.

Binārā pārbaude tagad seko `Player::RewardQuest` izsaukumam uz `Player::RewardQuestInternal`, kur atrodas paaugstināšana un saglabāšana. Sākotnējā pārbaude meklēja šos izsaukumus tieši ārējā funkcijā. Arhīvā saglabāts sākotnējais rezultāts un sekmīgā atkārtotā pārbaude. Pirms testa no izolētās datubāzes izņemtas vecās testa rindas, tostarp 14 kuģu ieraksti un 10 kvesta atlīdzības. Pēc testa iztīrītas jaunās rindas. Spēles klientā vēl jāpārbauda kvesta marķieri, flotes panelis un atkārtota pieslēgšanās ar vecākām flotēm.

Abi izolētie testi, to datubāze un esošais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Testos un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-fleet-upgrade-recheck` pārbaudītas 107 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `474776A857AC9998BE2777FB0EAF2BA73B58E705A79EDA68D7AD8CFB615F23B0`. Izdzēsti trīs testa būves faili, kopā 66 833 393 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `64AA35E82C54E140E9BAFCDA1F82A0EE896E7385E0E43A7CD74DAC7C83A790AB`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
