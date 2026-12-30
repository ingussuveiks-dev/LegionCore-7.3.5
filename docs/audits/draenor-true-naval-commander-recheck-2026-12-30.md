# A True Naval Commander

| Frakcija | Kvests | Speciālists | Būvdarbu vadītājs | Dienvidjūras blokāde |
| --- | --- | --- | --- | --- |
| Alliance | `39665` | Salty Jorren `93812` | Merreck Vonder `93822` | `729` |
| Horde | `39676` | Kronk Rustspark `94801` | Rolosh Wavechaser `94789` | `733` |

Darba servera datubāzē pārbaudīti *Equipping Our Fleet* priekšnoteikumi, piedāvājuma un nodošanas saites, prototips `127882`, uzstādīšanas mērķis `96537`, misiju kritēriji `45333` un `45353`, un 1 000 Oil un piecu *Rush Orders* atlīdzība. Abiem speciālistiem datubāzē ir arī rezerves prototipa pārdošanas ieraksts. Migrācija `2026_12_20_23_a_true_naval_commander.sql` ir `RELEASED` ar SHA-1 `6F2B60772874B258AC8A01F841BB6BC2DFDF0DED`.

Darba būvējuma binārā pārbaude apstiprināja prototipa uzstādīšanas, priekšmeta patēriņa, blokādes ieskaites un atlīdzības ceļus. Izolētais tests izmantoja jau pārbaudītas kuģubūvētavas sākuma stāvokli un iepriekšējā kvesta atlīdzības ierakstu. Blokādes ilgums pārbaudīts ar parasto servera starta pieprasījumu. Lai pārbaudītu robežu vienu sekundi pirms beigām un tieši termiņā, mainīja tikai izolētās testa misijas sākuma laiku. Pilns 30 minūšu gaidīšanas tests abām frakcijām ir aprakstīts [iepriekšējā auditā](draenor-true-naval-commander-2026-12-20.md).

Abās speciālistu izvēlnēs kvests parādījās pēc rasējuma kvesta atlīdzības. Pieņemot kvestu, tēls saņēma vienu prototipu. Serveris atteica uzstādīšanu uz neatbilstošas kvalitātes kuģa, nepareizā slotā, uz nezināma kuģa un uz kuģa aktīvā misijā. Derīgā uzstādīšana patērēja prototipu, aizvietoja *Felsmoke Launcher* ar *Blast Furnace* spēju `269` un deva vienu mērķa ieskaiti. Tēla sākuma Oil bilanci nodrošināja testa vide.

Serveris atteica startu ar 49 Oil vai tikai transportkuģi. Derīgs starts atskaitīja 50 Oil un noteica 1 800 sekunžu ilgumu. Vienu sekundi pirms termiņa serveris atteica pabeigšanu. Termiņā katra uzvara deva vienu blokādes ieskaiti, un atlīdzības izņemšana atbrīvoja abus kuģus. Atsevišķie mēģinājumi ar 30% izredzēm beidzās ar neveiksmi abām frakcijām. Kuģi palika flotē un atkal kļuva pieejami, Oil maksa palika spēkā, un flotes galds atkal piedāvāja misiju. Kaujas mērķa ieskaite šajos mēģinājumos palika nulle.

Pēc kvesta atmešanas un atkārtotas pieņemšanas abām frakcijām atjaunojās pa vienai uzstādīšanas un uzvaras ieskaitei. Kvesta nodošanā pareizais būvdarbu vadītājs piešķīra 1 000 Oil un piecus *Rush Orders* vienreiz. Abas kvesta atlīdzības, pabeigtās misijas un aprīkotie kuģi saglabājās izolētajā datubāzē. Pirms pārbaudes tur iztīrītas vēsturiskās testa rindas, tostarp 26 kuģu ieraksti, 18 kvestu atlīdzības un trīs misijas. Pēc pārbaudes iztīrītas jaunās rindas. Spēles klientā vēl jāpārbauda aprīkojuma un flotes paneļi, kā arī atkārtota pieslēgšanās.

Visi četri izolētie testi, to datubāze un esošais spēles serveris beidza darbu ar izejas kodu `0`. Spēles serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās. Testos un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-30-commander-recheck` pārbaudītas 129 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `F1D0C924CAE65AF9AD2C926F64C4CC45B5B0CE6C529C4DDAAC1CF47955FE8354`. Izdzēsti trīs testa būves faili, kopā 66 834 522 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `DCAFD5D0A5042B1890302B1B46956585B3996E7F395A7E4637E3DF881564F6FC`. Saglabātas abas nesenās atjaunošanas kopijas un pārbaudīti darbības un būves faili.
