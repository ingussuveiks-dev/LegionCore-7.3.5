# Command of the Seas

| Frakcija | Doki | Khadgara izvietojums | 2. līmeņa uzlabojuma kvests |
| --- | --- | --- | --- |
| Alliance | Lunarfall `1473` | `25394107` | `39067` |
| Horde | Frostwall `1474` | `25394108` | `39245` |

Darba servera datubāzē pārbaudīts, ka Khadgars `92213` piedāvā un pieņem *Command of the Seas* `39057`, tā priekšnoteikums ir *The Final Assault* `37841`, un rezultātam vajadzīga viena `96725` ieskaite. Abu frakciju 2. līmeņa uzlabojuma kvesti izmanto `187787`. Pārbaudīta arī saite uz *Master vs. Commander* `39697`. Migrācija `2026_12_20_27_command_of_the_seas.sql` ir `RELEASED` ar SHA-1 `8FAB34778FD436351AE9DE979F988DCB46A37684`.

Izolētais tests sāka ar 1. līmeņa kuģubūvētavu. Pēc piedāvājuma atteikuma tests pievienoja iepriekšējo kvestu atlīdzības ierakstus. Uzlabojuma uzvaras iegūtas ar parastajiem flotes misiju pieprasījumiem. Izolētajām misijām sākuma laiku pārbīdīja līdz termiņam. Naudu, resursus un sākuma floti nodrošināja testa vide.

Binārā pārbaude tagad seko `Player::RewardQuest` izsaukumam uz `Player::RewardQuestInternal` un tur pārbauda atlīdzības nosacījumus. Sākotnējā pārbaude meklēja nosacījumu izsaukumu tieši ārējā funkcijā. Sākotnējā kartes maiņas pārbaudē ieskaiti nolasīja pirms ieplānotā kartes ieejas atjauninājuma. Pārbaude tagad izpilda servera atjauninājumu pēc ierašanās dokos.

Abos dokos Khadgara izvēlnē kvests parādījās pēc *The Final Assault* atlīdzības. Nepamatots ieskaites pieprasījums un mākslīgi atzīmēts pabeigts kvests 1. līmenī atlīdzību nedeva. Kad uzlabojumam pietrūka viena garnizona resursa, kuģubūvētava palika 1. līmenī un ieskaite palika nulle. Pēc apmaksāta 2. līmeņa uzlabojuma kvests uzreiz ieguva vienu ieskaiti.

Atmetot un atkārtoti pieņemot kvestu, serveris atjaunoja nopelnīto ieskaiti. Atsevišķā pārbaudē tests nodzēsa mērķa skaitītāju un pārveda tēlu atpakaļ dokos. Kartes ieejas atjauninājums atjaunoja ieskaiti no jau apmaksātā uzlabojuma. Kvesta nodošana abām frakcijām izdevās pie Khadgara vienreiz, un būvdarbu vadītājs atlīdzību nedeva. Abas kvesta atlīdzības apstiprinātas izolētajā datubāzē. Pirms pārbaudes tur iztīrītas vēsturiskās testa rindas, tostarp astoņi kuģu ieraksti un 16 kvesta atlīdzības. Pēc pārbaudes iztīrītas jaunās rindas. Spēles klientā vēl jāpārbauda kvesta marķieri un pilna atkārtota pieslēgšanās.

Abi atkārtotie izolētie testi, to datubāze un esošais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Sekmīgajās pārbaudēs nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-seas-recheck` pārbaudītas 136 datnes, ieskaitot sākotnējo pārbaudes kļūmju diagnostiku. Saraksta `diagnostics-manifest.csv` SHA-256 ir `3D1685E6133C0F43427FBDC8C1590A85A6EC0347579C2445F9595F65B202ED8A`. Izdzēsti trīs testa būves faili, kopā 66 827 720 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `D3FB995355B887214A904C4C934441749CF87698B28694232D1C0C9F07CA4288`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
