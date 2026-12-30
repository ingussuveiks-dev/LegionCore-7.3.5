# If At First You Fail, Try Again!

| Frakcija | Kvests | Būvdarbu vadītājs | Kuģa pasūtījums | *The Second Time is the Charm* |
| --- | --- | --- | --- | --- |
| Alliance | `39655` | Merreck Vonder `93822` | `232` | `523` |
| Horde | `39674` | Rolosh Wavechaser `94789` | `234` | `522` |

Darba servera datubāzē pārbaudītas abas piedāvājuma un nodošanas saites, *Destroying the Competition* priekšnoteikumi `39404` un `39401`, abi kvesta mērķi, 50 Oil atlīdzība un angļu un krievu atlīdzības teksti. Savākšanas burvestībai `191191` ir sagaidītais skripts. Pārbaudītas arī nākamā kvesta *Equipping Our Fleet* saites uz `39666` un `39675`. Migrācijas `2026_12_20_21_replacement_destroyer_quests.sql` un `2026_12_20_22_equipping_our_fleet.sql` datubāzē ir `RELEASED`.

Darba būvējuma binārā pārbaude apstiprināja, ka pabeigtais privātais pasūtījums izmanto kuģa savākšanas un reģistrēšanas ceļu. Flotes galds izmanto saglabāto būves stāvokli un misijas rezultātu, lai atjaunotu progresa ieskaiti.

Izolētais tests saņēma jau pārbaudīto kuģubūvētavas stāvokli un transportkuģi. Tests izmantoja iepriekšējā kvesta atlīdzības ierakstu, lai pārbaudītu piedāvājumu pirms un pēc priekšnoteikuma. Kuģa pasūtījumam pārbaudīja atteikumu ar Oil vien, precīzu 75 Oil un 25 *Garrison Resources* maksu, 60 sekunžu termiņu un aizvietotājkuģa `491` saņemšanu ar *Rare* kvalitāti un *Felsmoke Launcher*. Mēģinājums saņemt kuģi pirms būves beigām vai tikai ar savākšanas burvestību kvesta ieskaiti nedeva.

Flotes galds noraidīja startu ar transportkuģi vien. Abām frakcijām pirmajā mēģinājumā pazemināja aizvietotājkuģa līmeni un atslēdza tā spējas, lai servera aprēķins dotu 0% izredzes. Startā serveris atskaitīja 5 Oil. Pēc 60 sekundēm neveiksme atbrīvoja kuģi bez kaujas mērķa ieskaites. Ar atjaunotu līmeni un spējām tas pats aizvietotājkuģis kopā ar transportkuģi uzvarēja atkārtotajā 60 sekunžu mēģinājumā par vēl 5 Oil. Abu sekmīgo mēģinājumu servera izredžu laukā bija `249`.

Pēc kvesta atmešanas un atkārtotas pieņemšanas serveris atjaunoja tikai vienu būves un vienu kaujas ieskaiti. Brigadieris rādīja pabeigto kvestu un izmaksāja 50 Oil vienreiz. Izolētajā datubāzē apstiprinātas abu kvestu atlīdzības, pabeigtās misijas un četri atbrīvoti kuģi. Abiem aizvietotājkuģiem saglabājās *Rare* kvalitāte un spēja `272`. Pirms testa no izolētās datubāzes izņēma vēsturiskās sintētisko tēlu rindas, tostarp 20 kuģu ierakstus, 15 kvestu atlīdzības un divas misijas. Pēc pārbaudes iztīrīja jaunās rindas. Izolētais tests un MariaDB beidza darbu ar izejas kodu `0`. Spēles klientā vēl jāpārbauda būves un flotes paneļi, misijas rezultāta attēlojums un atkārtota pieslēgšanās.

Esošais spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Izolētajā testā un darba servera palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-replacement-recheck` pārbaudītas 83 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `EF2DD9A96BE3DE837BBC872DBECB30B06198BE7CEB11596E5B1F3596E5E035E9`. Izdzēsti trīs testa būves faili, kopā 66 840 589 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `1062D5B09F7F7F98743241F632B53E4F383ED60A62A80C0739AC7AEB978B8C3D`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
