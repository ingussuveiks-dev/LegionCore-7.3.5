# The Dragon’s Tale (36206) saglabātais progress

Iepriekšējā būve ļāva pie Glade Khadgara nodot `COMPLETE` kvestu ar piecām norādēm un tukšu Kairozdormu atrašanas mērķi `84605`. Šis pats statuss apturēja ķermeņa atrašanas scenāriju, kam vajadzīgs aktīvs `INCOMPLETE` kvests.

Serveris pēc mērķu ielādes un atlīdzības pieprasījumā pārbauda visas piecas norādes un atrašanas mērķi. Ja vecajā ierakstā kāda no ieskaitēm trūkst, kvesta statuss atgriežas uz `INCOMPLETE` un jau iegūtās ieskaites paliek spēkā. Piecām iegūtām norādēm pietiek, lai turpinātu no sākotnējā ķermeņa atrašanas posma. Atlīdzību atver visi seši mērķi.

## Servera pārbaudes

- Izolētā būve ar iepriekšējo `Player.obj` atkārtoja atlīdzības izsniegšanu bez ķermeņa atrašanas. Labotajā būvē pārbaudīts atlīdzības pieprasījums aktīvā sesijā un mērķu ielādes beigu posms ar testa žurnāla ierakstu. Abos gadījumos saglabājās piecas ieskaites un kvesta statuss atgriezās uz `INCOMPLETE`. Ielādes pārbaude izsauca servera mērķu ielādētāju ar jau nopelnītajām ieskaitēm atmiņā.
- Abas frakcijas izsekoja visas piecas norādes. Pārbaudīts tilta augstums, personīgā ogra cīņa ar spēlētāja un peta pēdējo sitienu, ķermeņa atrašana, atsevišķa grupas biedra ieskaite un *Tarnished Bronze* pieņemšana. Atkārtoti izturēta *Fugitive Dragon* nodošana, atmešana un atgriešanās pie personīgā Khadgara. Ainas, kustība, balsis un klienta maršruts vēl jāpārbauda spēlē.
- Abi pārbaudes izpildfaili, salīdzinājums ar iepriekšējo būvi un izolētā MariaDB beidza darbu ar kodu `0`. Pēc pārbaudēm nebija jaunu avāriju, brīdinājumu, kļūdu vai `DBErrors.log` ierakstu.

## Izvietošana un tīrīšana

Saites karte un binārā pārbaude apstiprina mērķu ielādes un atlīdzības pārbaudes ceļus no `Player.obj`, kā arī īsto ķermeņa atrašanas burvestību no `zone_wod_nagrand.obj`. Izvietotā `worldserver.exe` SHA-256 ir `0F5007A1B982A3AEB2F65B98028873CE49A9345A5993F300ADC1CD2BBA968F71`.

Darba serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem. Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-28-nagrand-trail-recovery/` saglabāts 91 diagnostikas fails ar pārbaudītām SHA-256 kontrolsummām. Noņemti 12 pagaidu būves un novecojušie atjaunošanas faili, atbrīvojot 558 492 686 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie saites ievades faili. Dzēsto failu manifesta SHA-256 ir `E76069CF91D456FF16391AEE2E8D1915FCAFD7A814CCAD7061A18B48048D4EFF`.
