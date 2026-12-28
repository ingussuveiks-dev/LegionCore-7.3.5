# Tarnished Bronze (35995) un Petrifying Breath

Legion 7.3.5 `SpellAuraOptions.db2` ieraksts `18160` un burvestības apraksts nosaka piecas `176473` devas. `176470` izsauc elpas impulsus, un `176473` otrajam efektam ir 500 ms periodiska pārbaude. Vecā būve ļāva elpai sakrāt visas piecas devas bez `Petrified`.

Periodiskā pārbaude tagad izmanto oriģinālo `Petrified` (`176475`) pēc piektās devas no spēlētāja privātā Kairozdormu pūķa. Burvestība lieto savu apdullināšanu un noņem elpas devas. Cīņas noslēgumā serveris noņem tieši šī pūķa elpas efektus. Dalību nosaka cīņas esošais privātais tvērums.

## Servera pārbaudes

- Iepriekšējā būve ar parastu `176470` burvestības izsaukumu izveidoja piecas devas bez apdullināšanas. Labotajā būvē pirmās četras devas neizraisīja pārakmeņošanos. Piektā uzlika pūķim piesaistīto `176475` un patērēja devas. Elpa nesasniedza cīņas dalībnieku aiz pūķa vai blakus stāvošu grupas biedru bez aktīva mēģinājuma. Pēc uzvaras elpas efekti bija noņemti.
- Izgāja visas trīs lomas līdz atlīdzībai un *Power Unleashed*. Pārbaudīti fāžu sliekšņi, peta pēdējais sitiens, privātie aktieri, laika bumbas, *Stinging Sands*, klinšu aizsegs pret *Ripples in Time*, kvesta atmešana, iziešana no laukuma, pavadoņa nāve un iziešana no spēles. Atkārtoti izturēta abu frakciju *The Dragon’s Tale* pārbaude. Cīņas vizuālie efekti, balsis un pilna spēlētāja cīņas gaita vēl jāpārbauda klientā.
- Pirmajam salīdzinājuma mēģinājumam PowerShell nodeva tukšu migrācijas ceļu. Otrajā pārbaude pieprasīja kanāla auru, pirms serveris bija pabeidzis burvestības izsaukumu. Gala salīdzinājumā migrācija bija izlaista apzināti, un pārbaude gaidīja burvestības īsto sākumu. Gala salīdzinājums, labotās cīņas pārbaude, iepriekšējā kvesta pārbaude un izolētā MariaDB beidza darbu ar kodu `0` bez jaunām avārijām, kļūdām, brīdinājumiem vai `DBErrors.log` ierakstiem.

## Izvietošana un tīrīšana

Gala binārajā failā no `zone_wod_nagrand.obj` pārbaudīta piecu devu pārbaude, `176475` izsaukums un abu efektu noņemšana. Kanoniskās `worldserver.exe` būves SHA-256 ir `31CF6644153965D207DFDB43EB0F8D3C9DBC4E30F373D9AF1EAF425B045F2CE5`.

Darba serveris sasniedza gatavību un noslēdzās ar kodu `0` bez jaunām avārijām, kļūdām vai brīdinājumiem. MySQL apstiprināja migrāciju `2026_12_28_07_nagrand_kairoz_petrifying_breath.sql` ar statusu `RELEASED`, SHA-1 `852F5936260B98659BBD23358CDCD98E95DDDD24` un vienu jauno `176473` skripta piesaisti. Vecā jauktā diagnostika ir saglabāta.

Vietējā arhīvā `build-extractors/bin/Release/fixed/2026-12-28-nagrand-bronze-breath/` saglabāts 121 diagnostikas fails ar pārbaudītām SHA-256 kontrolsummām un atsevišķs darba datubāzes nolasījums. Izdzēsti 12 liekie būves un novecojušie atjaunošanas faili, atbrīvojot 559 266 989 baitus. Paturēti divi jaunākie atjaunošanas eksemplāri un aktuālie saites ievades faili. Dzēsto failu manifesta SHA-256 ir `43E2CB976CE663F8FB9CBFCF80CFE286B989090AAE351C1A85392AA7C115C6A6`.
