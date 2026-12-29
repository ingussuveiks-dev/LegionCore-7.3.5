# Improved Logistics pēc The Assault Base

Abas *The Assault Base* versijas pie faktiskās nodošanas saglabāja kvesta atlīdzību privātajā testa datubāzē. Alliance `38445` nodeva pie Yrel, Horde `37935` pie Draka. Jaunā servera testa sesijā parastais atlīdzību ielādētājs nolasīja attiecīgā tēla saglabāto ierakstu. Abiem kvestiem darba datubāzē ir atlīdzības burvestība `189189` (*Improved Logistics*).

Abās garnizona instancēs tika lietota oriģinālā krātuve, Alliance `236916` un Horde `237191`. Izmantota parastā objekta mijiedarbība un burvestību ceļš `178479` → `173847`. Testā iestatīts pēdējās izņemšanas laiks, lai pārbaudītu precīzus resursu uzkrājumus. Gan aprēķinātais uzkrājums, gan faktiskā izmaksa bija vienādi abām frakcijām.

| Uzkrājums bez limita | Faktiskā izmaksa |
| ---: | ---: |
| 749 | 749 |
| 750 | 750 |
| 751 | 750 |
| 900 | 750 |

Pēc izņemšanas krātuve atgriezās uz nulli un saglabāja izņemšanas laiku. Atkārtots klikšķis resursus vairs nepiešķīra. Parastajai krātuvei un pabeigtam, vēl nenodotam kvestam palika 500 limits. Saglabājušās arī pirmās 50 resursu izmaksas, 645 resursu daļējais uzkrājums un 1 000 limits pēc faktiskas *Trade Agreement* izmantošanas.

Darba servera labojums nebija vajadzīgs. Izolētajā datubāzē izņemtas četras testa atlīdzības un 12 testa garnizona rindas. Krātuves limita attēlojums vēl jāpārbauda spēles klientā.

Darba serveris ar `worldserver.exe` SHA-256 `21602AC5591A76F73CFA469EE80542FAC4D2AFC6B917B6976594466358F2A575` sasniedza gatavību un korekti apturējās ar izejas kodu `0`. Abos servera testos un palaišanā nebija jaunu servera brīdinājumu, kļūdu, avāriju vai ierakstu `DBErrors.log`.

Arhīvā `build-extractors/bin/Release/fixed/2026-12-29-logistics-recheck` pārbaudītas 78 datnes. Saraksta `diagnostics-manifest.csv` SHA-256 ir `7D8BD90CCA2F598A5744689AA086545F6561F850D26DC815BF6A42C840250BAF`. Izdzēsti seši lieki testa būves faili, kopā 132 631 968 baiti. Saraksta `deleted-build-files.csv` SHA-256 ir `93B746BDEF84C04A7C206D0C508ED66A313E0A49029B64FF06F0146B14A361F2`.
